#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#define THRESHOLD 512

uint16_t adc_read(void)
{
    ADCSRA |= (1 << ADSC); // starts conversion
    while (ADCSRA & (1 << ADSC));     // wait: the hardware clears ADSC when done (~0.1 ms)
    return ADC;                       // 16-bit result, 0..1023
}

int main(void) {
  sei(); // enable global interrupts
  DDRB |= (1 << PB1); // Pin D9 PB1 is and output
  DDRC &= ~(1 << PC0); // Pin A0 is input
  DDRB |= (1 << PB5); //Test output

  ADMUX |= (1 << REFS0); //setting ADC to 0–5 V range
  ADCSRA = (1 << ADEN) | (1 << ADPS0) | (1 << ADPS1) | (1 << ADPS2); // setting predcaler to 128

  while(1) {
    if (adc_read() > THRESHOLD) {
      PORTB |= (1 << PB5);
      PORTB |= (1 << PB1);
      _delay_us(1500);
      PORTB &= ~(1 << PB1);
      _delay_us(18500);
    } else {
      PORTB &= ~(1 << PB5);
      PORTB |= (1 << PB1);
      _delay_us(1300);
      PORTB &= ~(1 << PB1);
      _delay_us(18700);
    }
  }

  return 0;
}


