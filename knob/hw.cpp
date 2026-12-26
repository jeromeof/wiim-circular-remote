#include "hw.h"
#include <Wire.h>
#include "config.h"

static Arduino_DataBus *initBus = new Arduino_SWSPI(GFX_NOT_DEFINED, 16, 2, 1, GFX_NOT_DEFINED);
static Arduino_ESP32RGBPanel *panel = new Arduino_ESP32RGBPanel(
    40, 7, 15, 41,                 // DE, VSYNC, HSYNC, PCLK
    46, 3, 8, 18, 17,              // red
    14, 13, 12, 11, 10, 9,         // green
    5, 45, 48, 47, 21,             // blue
    1, 10, 4, 20, 1, 10, 4, 20,    // sync timings
    0, 12000000, false, 0, 0, SCREEN_SIZE * 20);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
    SCREEN_SIZE, SCREEN_SIZE, panel, 0, true, initBus, GFX_NOT_DEFINED,
    st7701_type5_init_operations, sizeof(st7701_type5_init_operations));

volatile int32_t knobSteps = 0;
static uint8_t expander = 0xFF;  // the button bit stays high so it can be read

static void expanderWrite(int bit, bool high) {
  expander = high ? expander | (1 << bit) : expander & ~(1 << bit);
  Wire.beginTransmission(ADDR_EXPANDER);
  Wire.write(expander);
  Wire.endTransmission();
}

bool buttonPressed() {
  if (Wire.requestFrom(ADDR_EXPANDER, 1) != 1) return false;
  return !(Wire.read() & (1 << EXP_BUTTON));
}

static void encoderTask(void *) {
  int last = digitalRead(PIN_ENC_A);
  for (;;) {
    int a = digitalRead(PIN_ENC_A);
    if (a != last && a == HIGH) knobSteps += digitalRead(PIN_ENC_B) != a ? -1 : 1;
    last = a;
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void backlight(uint8_t level) { ledcWrite(PIN_BACKLIGHT, level); }

void hwBegin() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  // Power and reset sequence for the panel and touch controller
  expanderWrite(EXP_LCD_POWER, true);
  delay(100);
  expanderWrite(EXP_LCD_RST, true);
  delay(100);
  expanderWrite(EXP_LCD_RST, false);
  delay(120);
  expanderWrite(EXP_LCD_RST, true);
  delay(120);
  expanderWrite(EXP_TOUCH_RST, true);
  delay(100);
  expanderWrite(EXP_TOUCH_RST, false);
  delay(120);
  expanderWrite(EXP_TOUCH_RST, true);
  delay(120);
  expanderWrite(EXP_TOUCH_INT, true);
  delay(120);

  gfx->begin();
  initBus->beginWrite();  // MADCTL: this panel is BGR
  initBus->writeCommand(0x36);
  initBus->write(0x08);
  initBus->endWrite();
  gfx->fillScreen(0);

  ledcAttach(PIN_BACKLIGHT, 5000, 8);
  backlight(BRIGHTNESS);
  expanderWrite(EXP_LCD_POWER, false);  // as in Elecrow's example, after the backlight is on

  pinMode(PIN_ENC_A, INPUT);
  pinMode(PIN_ENC_B, INPUT);
  xTaskCreatePinnedToCore(encoderTask, "knob", 2048, nullptr, 2, nullptr, 0);
}

bool touchRead(int &x, int &y) {
  Wire.beginTransmission(ADDR_TOUCH);
  Wire.write(0x02);  // finger count, then X high/low, Y high/low
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDR_TOUCH, 5) != 5) return false;
  uint8_t d[5];
  for (auto &b : d) b = Wire.read();
  if ((d[0] & 0x0F) == 0 || (d[0] & 0x0F) > 2) return false;
  x = constrain(((d[1] & 0x0F) << 8) | d[2], 0, SCREEN_SIZE - 1);
  y = constrain((((d[3] & 0x0F) << 8) | d[4]) - TOUCH_Y_OFFSET, 0, SCREEN_SIZE - 1);
  return true;
}
