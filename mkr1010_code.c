
#include <WiFiNINA.h>

const char* ssid = "LAPTOP-7PI3DBLQ4279";
const char* password = "23k?577V"; //yea dont worry ill change this later

const char* server = "192.168.137.1";  //laptop HOTSPOT
const int port = 5000;

WiFiClient client;

String receivedValue = "";

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);

  // Connect to Wi-Fi
  Serial.println("Connecting to Wi-Fi...");

  while (!Serial);

  Serial.println("Wi-Fi connected!");
  Serial.print("MKR IP address: ");
  Serial.println(WiFi.localIP());
  Serial.println("MKR ready");
}

void loop() {
  while (Serial1.available()) {

    char c = Serial1.read();

    // Continue displaying UART data on the PC
    Serial.write(c);

    if (c == '\n') {
      // A complete value has arrived
      receivedValue.trim();

      if (receivedValue.length() > 0) {
        sendData(receivedValue);
      }

      receivedValue = "";
    }
    else if (c != '\r') {
      receivedValue += c;
    }
  }
}

void sendData(String value) {

  if (client.connect(server, port)) {

    client.println("POST /data HTTP/1.1");

    client.print("Host: ");
    client.print(server);
    client.print(":");
    client.println(port);

    client.println("Content-Type: text/plain");

    client.print("Content-Length: ");
    client.println(value.length());

    client.println("Connection: close");
    client.println();

    // Actual data
    client.print(value);

    // Wait for the server response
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
