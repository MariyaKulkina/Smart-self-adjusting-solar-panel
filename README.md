# Light-Sensing Self-Adjusting Solar Panel
 
<p align="center">
  <img src="logo.svg" alt="Solar tracker logo" width="160">
</p> 

A cyber-physical system that turns a small solar panel towards the light.
An ATmega328PB reads a light sensor, filters the readings and drives a servo motor that rotates the panel. The new position changes the light on the sensor, which closes the control loop.
An Arduino MKR WiFi 1010 receives the data over UART, measures the panel's voltage and current, and sends everything over Wi-Fi to a Flask server with a web dashboard.
  
**Team:** Svetlana Khodos, Selvi Kesuma, Rui Wang, Mariya Kulkina

## System overview

The system has three parts that work together.

**ATmega328PB (control).** A phototransistor mounted on the solar panel measures the light level. The ATmega328PB samples it with its ADC 50 times per second, smooths the readings with an exponential filter, and decides with a state machine whether the panel should move. It drives a continuous-rotation servo (SM-S4303R) with a 50 Hz PWM signal from Timer1: the servo turns the panel while the system is searching for light and stops once the light is strong enough. Turning the panel changes the light on the sensor, which closes the control loop. Between samples the ATmega sleeps to save energy.

**Arduino MKR WiFi 1010 (communication and measurement).** Once per second the ATmega sends the filtered light value over UART (9600 baud) to the MKR. A voltage divider lowers the ATmega's 5 V signal to the MKR's 3.3 V level. The MKR also measures the solar panel's output voltage and current and calculates the power.

**Flask server (monitoring).** The MKR sends all values as JSON over Wi-Fi (HTTP POST) to a Flask server on a computer in the same network. The server shows the data on a web dashboard.
 
| Subsystem | Hardware | Role |
|---|---|---|
| Sensing | Phototransistor + 10 kΩ on ADC0 | Light level, 0–1023 |
| Control | ATmega328PB (bare-metal C) | Filtering, state machine, servo control, sleep |
| Actuation | SM-S4303R continuous-rotation servo | Rotates the panel |
| Communication | UART → MKR WiFi 1010 → Wi-Fi/HTTP | Telemetry to the server |
| Monitoring | Flask + web dashboard | Live data |
| Power measurement | MKR ADC: shunt + LM358 (current), divider (voltage) | Panel output in mV, mA, mW |
 
## ATmega firmware
 
All peripherals are configured at register level (no Arduino library calls).
 
| Feature | Registers | Details |
|---|---|---|
| Servo PWM | `TCCR1A/B`, `ICR1`, `OCR1A` | Timer1 Fast PWM mode 14, 50 Hz (20 ms), 1.3 ms = spin, 1.5 ms = stop |
| Sampling | `TIMSK1` (`TOIE1`) | Timer1 overflow interrupt starts one ADC conversion every 20 ms (50 Hz) |
| ADC | `ADMUX`, `ADCSRA`, `DIDR0` | AVcc reference, prescaler 128, conversion-complete interrupt |
| UART | `UBRR0`, `UCSR0A/B/C`, `UDR0` | 9600 baud, 8N1, transmit only |
| Sleep | `SMCR` | Idle mode between samples (Timer1 and ADC keep running) |
| Power reduction | `PRR`, `ACSR` | TWI, SPI, Timer0, Timer2 and the analog comparator switched off |
 
**Signal processing**
- Exponential filter: `y[n] = y[n-1] + (x[n] - y[n-1]) / 8` (a = 1/8, about 160 ms time constant at 50 Hz)
- Hysteresis: stop above `TH_HIGH`, spin again below `TH_LOW`

**State machine**
 
| State | Servo | LED (PB5) | Leaves when |
|---|---|---|---|
| SEARCHING | spins (1.3 ms) | off | filtered > `TH_HIGH` → TRACKING; searching ≥ `SEARCH_TIMEOUT` → FAULT |
| TRACKING | stopped (1.5 ms) | on | filtered < `TH_LOW` → SEARCHING |
| FAULT (safe state) | stopped (1.5 ms) | blinking | filtered > `TH_HIGH` → TRACKING; after `RETRY_TICKS` → SEARCHING |
 
**Configuration** (`#define`s at the top of `main.c`)
 
| Name | Default | Meaning |
|---|---|---|
| `TH_HIGH` / `TH_LOW` | 700 / 650 | Hysteresis thresholds (ADC counts, filtered value) |
| `SEARCH_TIMEOUT` | 6000 | Samples before FAULT (6000 × 20 ms = 120 s) |
| `RETRY_TICKS` | 3000 | Samples in FAULT before searching again (60 s) |
| `SEND_EVERY` | 50 | Send every Nth sample over UART (1 line per second) |
| `LOG_RAW` | 0 | 1 = send `raw,filtered` for every sample (for filter plots) |
| `USE_SLEEP` | 1 | 0 = disable sleep (for the energy A/B measurement) |
 
---
 
## Pinout
 
**ATmega328PB (Arduino Uno pin names used during development)**
 
| Pin | Arduino | Function |
|---|---|---|
| PC0 / ADC0 | A0 | Light sensor (phototransistor emitter + 10 kΩ to GND) |
| PB1 / OC1A | D9 | Servo signal (Timer1 PWM) |
| PD1 / TXD0 | D1 | UART TX → voltage divider (1 kΩ / 2 kΩ) → MKR pin 13 |
| PB5 | D13 | Status LED (on-board) |
| PD7 | D7 | Debug output: high = CPU awake (for energy measurement) |
 
**Arduino MKR WiFi 1010 (3.3 V logic)**
 
| Pin | Function |
|---|---|
| 13 (RX, Serial1) | UART from the ATmega |
| A0 | Panel current (shunt 1 Ω, LM358 gain 48) |
| A1 | Panel voltage (divider 1:2) |
 
## Data formats
 
**ATmega → MKR (UART, 9600 baud, 8N1):** one ASCII line per second containing the filtered light value.
```
612\r\n
```
The MKR accepts only lines that contain digits and are in the range 0–1023.
 
**MKR → Flask (HTTP POST `/data`, port 5000, once per second):**
```json
{"light":612,"voltage":4.512,"current":21.300,"power":96.106}
```
Units: light in ADC counts (0–1023), voltage in V, current in mA, power in mW.
 
## Build and run
 
### 1. ATmega firmware
- **Arduino IDE (Uno during development):** open `main.c` as a sketch, select *Arduino Uno*, and upload. The file defines its own `main()`, so the Arduino core's timer setup is not used.
- Check: the Serial Monitor at **9600 baud** shows `hello`, then one value per second.

### 2. MKR WiFi 1010
1. In the Arduino IDE, install the board package *Arduino SAMD Boards* and the library **WiFiNINA**.
2. At the top of the sketch, set:
   - `ssid` and `password`: the Wi-Fi network the MKR should join
   - `server`: the IP address of the computer running the Flask server (`port` is 5000)
3. Select *Arduino MKR WiFi 1010* and upload.
4. Check: the Serial Monitor at **115200 baud** shows the MKR's IP address and one JSON line per second.

### 3. Flask server
```bash
pip install flask
python app.py
```
The server listens on port 5000 on all interfaces. Run it on a computer in the same Wi-Fi network as the MKR and open `http://localhost:5000` for the dashboard.
 
