
#include <WiFiNINA.h>

// Wi-Fi configuration
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

const char* server = "192.168.137.1";
const int port = 5000;

WiFiClient client;

// Solar panel measurement constants
const float VREF = 3.3;
const float GAIN = 48.0;
const float R_SHUNT = 1.0;
const float VOLTAGE_RATIO = 2.0;

// ATmega UART data
String receivedValue = "";
int latestLight = -1;

// Solar panel measurements
float currentmA = 0;
float panelVolts = 0;
float powermW = 0;

// Timing
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 1000;

void setup() {
	Serial.begin(115200);
	Serial1.begin(9600);

	analogReadResolution(10);

	// Connect to Wi-Fi
	Serial.println("Connecting to Wi-Fi...");

	while (WiFi.begin(ssid, password) != WL_CONNECTED) {
		delay(2000);
	}

	Serial.println("Wi-Fi connected!");
	Serial.print("MKR IP address: ");
	Serial.println(WiFi.localIP());
	Serial.println("MKR ready");
}

void loop() {

	// 1. Receive light readings from ATmega
	readATmega();

	// 2. Measure and send data once per second
	if (millis() - lastSend >= SEND_INTERVAL) {

		lastSend = millis();

		// Wait until we have received a valid light reading
		if (latestLight >= 0) {

			readSolarPanel();

			String payload = createJSON();

			Serial.println(payload);

			sendData(payload);
		}
	}
}

// Receive light data via UART
void readATmega() {

	while (Serial1.available()) {

		char c = Serial1.read();
		Serial.write(c);
		if (c == '\n') {

			receivedValue.trim();

			// Ignore empty strings and non-numeric messages
			bool valid = receivedValue.length() > 0;

			for (unsigned int i = 0; i < receivedValue.length(); i++) {
				if (!isDigit(receivedValue[i])) {
					valid = false;
				}
			}

			if (valid) {
				long value = receivedValue.toInt();

				if (value >= 0 && value <= 1023) {
					latestLight = value;
				}
			}

			receivedValue = "";
		}
		else if (c != '\r') {
			receivedValue += c;
		}
	}
}

// Measure solar panel voltage and current
void readSolarPanel() {

    int rawA0 = analogRead(A0);
    int rawA1 = analogRead(A1);

    float ampVolts = rawA0 * VREF / 1023.0;

    currentmA = ampVolts / GAIN / R_SHUNT * 1000.0;

    panelVolts = rawA1 * VREF / 1023.0
                 * VOLTAGE_RATIO;

    powermW = panelVolts * currentmA;

    Serial.print("Raw A0: ");
    Serial.print(rawA0);

    Serial.print(" | Raw A1: ");
    Serial.print(rawA1);

    Serial.print(" | Current: ");
    Serial.print(currentmA);

    Serial.print(" | Voltage: ");
    Serial.print(panelVolts);

    Serial.print(" | Power: ");
    Serial.println(powermW);
}

// Combine all measurements into JSON
String createJSON() {

	String payload = "{";

	payload += "\"light\":";
	payload += String(latestLight);

	payload += ",\"voltage\":";
	payload += String(panelVolts, 3);

	payload += ",\"current\":";
	payload += String(currentmA, 3);

	payload += ",\"power\":";
	payload += String(powermW, 3);

	payload += "}";

	return payload;
}

// Send HTTP POST request to Flask
void sendData(String value) {

	if (client.connect(server, port)) {

		client.println("POST /data HTTP/1.1");

		client.print("Host: ");
		client.print(server);
		client.print(":");
		client.println(port);

		client.println("Content-Type: application/json");

		client.print("Content-Length: ");
		client.println(value.length());

		client.println("Connection: close");
		client.println();

		// Send JSON payload
		client.print(value);

		// Wait for server response
		unsigned long start = millis();

		while (!client.available() &&
					client.connected() &&
					millis() - start < 2000) {
			delay(1);
		}

		if (client.available()) {
			Serial.println(client.readStringUntil('\n'));
		} else {
			Serial.println("No HTTP response");
		}

		client.stop();

	} else {
		Serial.println("Server connection failed");
	}
}
