// Simple current + voltage reader - Arduino Micro
// LM358 output -> A0
// Voltage divider middle point -> A1

const float VREF = 5.0;      // Arduino 5V
const float GAIN = 48.0;     // 1 + 47k/1k
const float R_SHUNT = 1.0;   // ohms

void setup() {
  Serial.begin(9600);
}

void loop() {
  // Current
  float ampVolts = analogRead(A0) * VREF / 1023.0;
  float currentmA = ampVolts / GAIN / R_SHUNT * 1000.0;

  // Voltage
  float panelVolts = analogRead(A1) * VREF / 1023.0 * 2.0;  // x2 undoes the divider

  // Power (P = V x I)
  float powermW = panelVolts * currentmA;

  Serial.print("Current: ");
  Serial.print(currentmA);
  Serial.print(" mA   Voltage: ");
  Serial.print(panelVolts);
  Serial.print(" V   Power: ");
  Serial.print(powermW);
  Serial.println(" mW");

  delay(500);
}
