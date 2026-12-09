#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <stdlib.h>   // utoa()
#include <util/atomic.h>

// hysteresis
#define TH_HIGH 700   // filtered value above this -> stop (bright enough)
#define TH_LOW  650   // filtered value below this -> spin (dark)

#define SEARCH_TIMEOUT 6000  // 6000  x 20 ms = 120 s of searching without light -> FAULT
#define RETRY_TICKS    3000  // 3000 x 20 ms = 60 s in FAULT before searching again

#define LOG_RAW 0     // 1 = send "raw,filtered" for every sample (for plots); 0 = send filtered only (for MKR)
#if LOG_RAW
#define SEND_EVERY 1  // every sample: 50 lines per second
#else
#define SEND_EVERY 50 // every 50th sample: 1 line per second, matches the MKR's 1 s send interval
#endif

#define USE_SLEEP 1   // 1 = Idle sleep between samples; 0 = never sleep (for the A/B current measurement)

typedef enum { SEARCHING, TRACKING, FAULT } state_t;  // control states

volatile uint16_t light = 0;      // last ADC reading, 0..1023
volatile uint8_t  adc_ready = 0;  // 1 = new reading waiting for main()

char buf[6];                 // up to "1023" + '\0'
uint16_t send_count = 0;     // counts readings between UART sends

uint16_t filt_x8 = 0;         // filter state = 8 x filtered value (keeps 3 extra bits of precision)
uint8_t  filter_started = 0;  // 0 until the first reading initialises the filter
state_t  state = SEARCHING;   // current control state
uint16_t state_ticks = 0;     // samples (20 ms each) since entering the current state

void uart_init(void) {
  UCSR0A = 0;
  UBRR0 = 103; // Formula for baud rate UBRR0 = F_CPU / (16 × baud) − 1 => 16MHz / (16 * 9600) - 1 = 103.1666, so we use 103
  UCSR0B |= (1 << TXEN0);                  // enable transmitter (takes over pin D1)
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);  // 8 data bits, no parity, 1 stop bit (8N1)
}

void uart_putc(char c) {
  while (!(UCSR0A & (1 << UDRE0)));  // wait until the data register is empty
  UDR0 = c;                          // send the byte
}

void uart_puts(const char *s) {
  while (*s) {          // until the '\0' at the end of the string
    uart_putc(*s++);    // send this character, move to the next
  }
}

int main(void) {
  sei(); // enable global interrupts
  DDRB |= (1 << PB1); // Pin D9 PB1 is and output
  DDRC &= ~(1 << PC0); // Pin A0 is input
  DDRB |= (1 << PB5); //Test output
  DDRD |= (1 << PD7);   // D7: debug output, high = CPU awake, low = asleep
  PORTD |= (1 << PD7);  // awake now

  PRR = (1 << PRTWI) | (1 << PRTIM2) | (1 << PRTIM0) | (1 << PRSPI);  // turn off clocks of unused peripherals: TWI, Timer2, Timer0, SPI
  DIDR0 = (1 << ADC0D);  // disable digital input buffer on A0 (analog voltage would make it draw current)
  ACSR |= (1 << ACD);    // turn off the analog comparator (not used)

  uart_init();
  uart_puts("hello\r\n");

  ADMUX |= (1 << REFS0); //setting ADC to 0–5 V range
  ADCSRA = (1 << ADEN) | (1 << ADPS0) | (1 << ADPS1) | (1 << ADPS2) | (1 << ADIE); // setting predcaler to 128

  // Timer1: 1 tick = 0.5 us (16 MHz / 8)
  ICR1   = 39999;                                     // TOP: 20 ms frame
  OCR1A  = 3000;                                      // 1.5 ms pulse: stop
  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);
  TIMSK1 = (1 << TOIE1);  // Timer1 overflow interrupt every 20 ms -> starts one ADC conversion
  SMCR &= ~((1 << SM2) | (1 << SM1) | (1 << SM0));   // mode bits = 000 → Idle 

  ADCSRA |= (1 << ADSC); // starts conversion

  while(1) {
    if (adc_ready == 1) {
      adc_ready = 0;
      uint16_t reading;
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { reading = light; }  // copy 16-bit value with interrupts off

      if (!filter_started) {                          // first sample: start the filter at this value
        filt_x8 = reading * 8;                        // (avoids a slow ramp-up from 0)
        filter_started = 1;
      }
      filt_x8 = filt_x8 - (filt_x8 >> 3) + reading;   // exponential filter, a = 1/8
      uint16_t filtered = filt_x8 >> 3;               // y[n] = y[n-1] + (x[n] - y[n-1]) / 8

      // state machine: transitions
      state_ticks++;
      switch (state) {
        case SEARCHING:                                // servo spins, looking for light
          if (filtered > TH_HIGH) {                    // found enough light
            state = TRACKING; state_ticks = 0;
          } else if (state_ticks >= SEARCH_TIMEOUT) {  // searched too long -> safe stop
            state = FAULT; state_ticks = 0;
          }
          break;
        case TRACKING:                                 // servo stopped, enough light
          if (filtered < TH_LOW) {                     // light lost (hysteresis)
            state = SEARCHING; state_ticks = 0;
          }
          break;
        case FAULT:                                    // safe state: servo stopped
          if (filtered > TH_HIGH) {                    // light came back by itself
            state = TRACKING; state_ticks = 0;
          } else if (state_ticks >= RETRY_TICKS) {     // waited long enough -> try again
            state = SEARCHING; state_ticks = 0;
          }
          break;
      }

      // state machine: outputs
      switch (state) {
        case SEARCHING:
          PORTB &= ~(1 << PB5);                        // LED off
          OCR1A = 2600;                                // 1.3 ms: spin
          break;
        case TRACKING:
          PORTB |= (1 << PB5);                         // LED on
          OCR1A = 3000;                                // 1.5 ms: stop
          break;
        case FAULT:
          OCR1A = 3000;                                // 1.5 ms: stop (safe state)
          if (state_ticks % 25 == 0) {                 // every 25 x 20 ms = 0.5 s
            PORTB ^= (1 << PB5);                       // toggle LED -> blinking = fault
          }
          break;
      }

      send_count++;
      if (send_count >= SEND_EVERY) {   // see SEND_EVERY at the top
        send_count = 0;
#if LOG_RAW
        utoa(reading, buf, 10);         // raw value
        uart_puts(buf);
        uart_puts(",");
#endif
        utoa(filtered, buf, 10);        // number -> text, base 10
        uart_puts(buf);
        uart_puts("\r\n");
      }
    }
#if USE_SLEEP
    cli();                       // disable interrupts while checking the flag
    if (adc_ready == 0) {        // nothing to do -> sleep
      SMCR |= (1 << SE);         // allow sleep
      PORTD &= ~(1 << PD7);      // debug pin low: going to sleep
      sei();                     // enable interrupts
      sleep_cpu();               // sleep
      PORTD |= (1 << PD7);       // debug pin high: awake again
      SMCR &= ~(1 << SE);        // woke up: disallow sleep again
    }
    sei(); 
#endif
  }

  return 0;
}

ISR(ADC_vect)
{
    light = ADC; // 16-bit result, 0..1023
    adc_ready = 1;
}

ISR(TIMER1_OVF_vect)
{
    ADCSRA |= (1 << ADSC);    // every 20 ms: start one ADC conversion
}
