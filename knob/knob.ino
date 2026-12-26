// WiiM knob remote for the Elecrow CrowPanel 2.1" rotary display.
#include <Preferences.h>
#include <lvgl.h>
#include "art.h"
#include "config.h"
#include "gesture.h"
#include "hw.h"
#include "net.h"
#include "state.h"
#include "ui.h"

static uint32_t simulateUntil = 0;
bool simulating() { return (int32_t)(simulateUntil - millis()) > 0; }

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels) {
  // This panel is wired with red and blue the other way round (as in Elecrow's example)
  uint16_t *p = (uint16_t *)pixels;
  for (uint32_t i = lv_area_get_size(area), n = 0; n < i; n++)
    p[n] = (p[n] & 0x07E0) | (p[n] << 11) | (p[n] >> 11);
  gfx->draw16bitRGBBitmap(area->x1, area->y1, p, lv_area_get_width(area), lv_area_get_height(area));
  lv_display_flush_ready(display);
}

static void run(uint32_t ms) {
  for (uint32_t end = millis() + ms; (int32_t)(end - millis()) > 0; delay(5)) {
    uiLoop();
    lv_timer_handler();
  }
}

// Serial commands, so the app can be tested without touching it:
//   turn N | press | double | hold | holdturn N | tap X Y | swipe left|right|up|down | shot | info
//   art URL (shows a stand-in track with that picture; "art" alone ends it)
//   city NAME (for the weather, e.g. "city Cork, IE"; restarts)
//   wifi<TAB>name<TAB>password
static void command(String line) {
  if (line.startsWith("wifi\t")) {
    int tab = line.indexOf('\t', 5);
    if (tab > 0) netSetWifi(line.substring(5, tab).c_str(), line.substring(tab + 1).c_str());
    return;
  }
  line.trim();
  if (line.startsWith("city ")) {
    Preferences prefs;
    prefs.begin("knob");
    prefs.putString("city", line.substring(5));
    ESP.restart();
  }
  simulateUntil = millis() + 3000;
  auto press = [](uint32_t down, uint32_t up) {
    for (uint32_t end = millis() + down; millis() < end; delay(5)) { uiButton(true); lv_timer_handler(); }
    for (uint32_t end = millis() + up; millis() < end; delay(5)) { uiButton(false); lv_timer_handler(); }
  };
  if (line == "art" || line.startsWith("art ")) {
    std::lock_guard<std::mutex> g(state.lock);
    state.testArt = line.substring(min(4, (int)line.length()));
  } else if (line.startsWith("turn ")) uiTurn(line.substring(5).toInt());
  else if (line == "press") press(80, 400);
  else if (line == "double") { press(80, 100); press(80, 400); }
  else if (line == "hold") press(800, 100);
  else if (line.startsWith("holdturn ")) {
    int n = line.substring(9).toInt();
    for (int i = 0; i < 20; i++) { uiButton(true); delay(5); }
    for (int i = 0; i < abs(n); i++) { uiTurn(n > 0 ? 1 : -1); run(250); }
    run(400);
    press(1, 100);
  } else if (line.startsWith("tap ") || line.startsWith("swipe ")) {
    int x = 240, y = 240, x2, y2;
    if (line.startsWith("tap ")) sscanf(line.c_str() + 4, "%d %d", &x, &y);
    x2 = x, y2 = y;
    if (line.endsWith("left")) x2 -= 150;
    if (line.endsWith("right")) x2 += 150;
    if (line.endsWith("up")) y2 -= 150;
    if (line.endsWith("down")) y2 += 150;
    uiTouch(true, x, y);
    uiTouch(true, x2, y2);
    uiTouch(false, 0, 0);
  } else if (line == "shot") {
    run(100);
    Serial.setTxTimeoutMs(1000);
    Serial.printf("SHOT %d\n", SCREEN_SIZE * SCREEN_SIZE * 2);
    const uint8_t *p = (const uint8_t *)gfx->getFramebuffer();
    for (int left = SCREEN_SIZE * SCREEN_SIZE * 2; left > 0; left -= 4096, p += 4096) Serial.write(p, min(left, 4096));
    Serial.println();
    Serial.setTxTimeoutMs(50);
  } else if (line == "info") {
    std::lock_guard<std::mutex> g(state.lock);
    Serial.printf("INFO wifi=%d portal=%d online=%d device='%s' playing=%d vol=%d title='%s' wiims=%u presets=%u heap=%u psram=%u up=%lu reset=%d\n",
                  state.wifi, state.portal, state.online, state.device.name.c_str(), state.playing, state.volume,
                  state.title.c_str(), (unsigned)state.devices.size(), (unsigned)state.presets.size(),
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(), millis() / 1000, (int)esp_reset_reason());
    Serial.printf("INFO ip=%s input=%s art='%s'\n", state.device.ip.c_str(), state.input.c_str(), state.artUrl.c_str());
  }
  simulateUntil = millis() + 100;
}

void setup() {
  Serial.setTxTimeoutMs(50);  // never stall the screen when nothing is reading
  Serial.begin(115200);
  hwBegin();

  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });
  lv_display_t *display = lv_display_create(SCREEN_SIZE, SCREEN_SIZE);
  const size_t bytes = SCREEN_SIZE * 80 * 2;
  lv_display_set_buffers(display, ps_malloc(bytes), nullptr, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, flush);

  netBegin();
  artBegin();
  uiBegin();
  enableLoopWDT();  // restart if the screen loop ever stops
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { command(line); line = ""; }
    else if (line.length() < 200) line += c;
  }
  uiLoop();
  lv_timer_handler();
  delay(5);
}
