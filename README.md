### System Description

The light sensor measures light → the ATmega328PB filters the readings and decides → the servo turns the panel → the light level changes → the sensor measures again (closed loop). 
The ATmega328PB sends data over UART to the Raspberry Pi, which drives the ePaper display.

*Hardware:* ATmega328PB, light sensor, servo motor, Raspberry Pi, ePaper display, solar panel.
