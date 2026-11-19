#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <stdlib.h>   // utoa()

#define THRESHOLD 512

volatile uint16_t light = 0;      // last ADC reading, 0..1023
volatile uint8_t  adc_ready = 0;  // 1 = new reading waiting for main()

char buf[6];                 // up to "1023" + '\0'
uint16_t send_count = 0;     // counts readings between UART sends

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

  uart_init();
  uart_puts("hello\r\n");

  ADMUX |= (1 << REFS0); //setting ADC to 0–5 V range
  ADCSRA = (1 << ADEN) | (1 << ADPS0) | (1 << ADPS1) | (1 << ADPS2) | (1 << ADIE); // setting predcaler to 128

  // Timer1: 1 tick = 0.5 us (16 MHz / 8)
  ICR1   = 39999;                                     // TOP: 20 ms frame
  OCR1A  = 3000;                                      // 1.5 ms pulse: stop
  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);
  SMCR &= ~((1 << SM2) | (1 << SM1) | (1 << SM0));   // mode bits = 000 → Idle 

  ADCSRA |= (1 << ADSC); // starts conversion

  while(1) {
    if (adc_ready == 1) {
      adc_ready = 0;
      if (light > THRESHOLD) {
        PORTB |= (1 << PB5);
        OCR1A = 3000;   // 1.5 ms: stop
      } else {
        PORTB &= ~(1 << PB5);
        OCR1A = 2600;   // 1.3 ms: spin
      }
      send_count++;
      if (send_count >= 1000) {      // ~10 lines per second
        send_count = 0;
        utoa(light, buf, 10);        // number -> text, base 10
        uart_puts(buf);
        uart_puts("\r\n");
      }
      ADCSRA |= (1 << ADSC); // starts conversion
    }
    cli();                       // disable interrupts while checking the flag
    if (adc_ready == 0) {        // nothing to do -> sleep
      SMCR |= (1 << SE);         // allow sleep
      sei();                     // enable interrupts
      sleep_cpu();               // sleep
      SMCR &= ~(1 << SE);        // woke up: disallow sleep again
    }
    sei(); 
  }

  return 0;
}

ISR(ADC_vect)
{
    light = ADC; // 16-bit result, 0..1023
    adc_ready = 1;
}
