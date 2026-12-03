#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold12pt7b.h>

// V2 panel (SSD1683). For V1 use GxEPD2_420 instead, in both places.
GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> display(
  GxEPD2_420_GDEY042T81(/*CS=*/ 7, /*DC=*/ 6, /*RST=*/ 5, /*BUSY=*/ 4));

void showReading(int light, const char* state) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(20, 60);
    display.print("Light: ");
    display.print(light);
    display.setCursor(20, 110);
    display.print("State: ");
    display.print(state);
  } while (display.nextPage());
}

void setup() {
  Serial.begin(115200);
  display.init(115200, true, 2, false);   // 2 ms reset pulse: needed for Waveshare boards
  display.setFont(&FreeMonoBold12pt7b);
  display.setTextColor(GxEPD_BLACK);
  showReading(0, "STARTING");
}

void loop() {}
