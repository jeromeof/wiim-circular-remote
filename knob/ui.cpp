#include "ui.h"
#include <lvgl.h>
#include <time.h>
#include "art.h"
#include "config.h"
#include "fonts.h"
#include "gesture.h"
#include "hw.h"
#include "state.h"
#include "wiimlogic.h"

// A wheel is a list the knob scrolls: WiiMs, presets or inputs.
enum Wheel { W_NONE, W_DEVICES, W_PRESETS, W_INPUTS };

static lv_obj_t *art, *ring, *volumeArc, *top, *title, *artist, *big, *date, *albumLine, *shade, *sourcePill, *sourceText, *homeDate, *pausedMark;
static lv_obj_t *clockText, *sky, *range, *previous, *play, *next, *favourites, *playSymbol;
static lv_obj_t *wheelBox, *wheelHead, *wheelPrev, *wheelName, *wheelNext, *wheelHint;
static lv_obj_t *setupBox, *qr, *setupText;
static lv_image_dsc_t artImage;
static ButtonLogic button;
static Wheel wheel = W_NONE;
static int selection = 0;
static uint32_t expandedUntil = 0, lastPlaying = 0;
static bool everPlayed = false;
static uint32_t volumeUntil = 0, wheelUntil = 0, artSeen = 0;

struct Item { String name, id; int value; bool mark; };
static std::vector<Item> items;

static void loadItems(Wheel which) {
  items.clear();
  std::lock_guard<std::mutex> g(state.lock);
  selection = 0;
  if (which == W_DEVICES) {
    for (auto &d : state.devices) {
      if (d.uuid == state.device.uuid) selection = items.size();
      items.push_back({d.name, d.uuid, 0, d.playing});
    }
    items.push_back({"Search again", "", -1, false});
    items.push_back({"Wi-Fi setup", "", -2, false});
  } else if (which == W_PRESETS) {
    for (auto &p : state.presets) items.push_back({p.name, "", p.number, false});
  } else {
    for (auto &i : inputsFor(state.device.model.c_str())) {
      if (state.input == i.id) selection = items.size();
      items.push_back({i.name, i.id, 0, false});
    }
  }
}

static void show(lv_obj_t *o, bool on) {
  if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void text(lv_obj_t *label, const String &value) {
  if (value != lv_label_get_text(label)) lv_label_set_text(label, value.c_str());
}

static void drawWheel() {
  int n = items.size();
  text(wheelHead, wheel == W_DEVICES ? "Choose a WiiM" : wheel == W_PRESETS ? "Favourites" : "Input");
  text(wheelName, n ? items[selection].name : String("None saved"));
  text(wheelPrev, n > 1 ? items[(selection + n - 1) % n].name : String(""));
  text(wheelNext, n > 2 ? items[(selection + 1) % n].name : String(""));
  text(wheelHint, wheel == W_DEVICES && n && items[selection].mark ? "Playing  -  close" : "Close");
}

static void expand() { expandedUntil = millis() + IDLE_MS; }

static void openWheel(Wheel which) {
  expand();
  wheel = which;
  loadItems(which);
  wheelUntil = millis() + 12000;
  drawWheel();
  show(wheelBox, true);
}

static void closeWheel() {
  wheel = W_NONE;
  show(wheelBox, false);
}

static void choose() {
  if (items.empty()) return closeWheel();
  Item item = items[selection];
  if (wheel == W_PRESETS || wheel == W_INPUTS) expandedUntil = 0;
  if (wheel == W_PRESETS) send(CMD_PRESET, item.value);
  else if (wheel == W_INPUTS) send(CMD_INPUT, 0, item.id.c_str());
  else if (item.value == -1) send(CMD_SCAN);
  else if (item.value == -2) send(CMD_PORTAL);
  else send(CMD_SELECT, 0, item.id.c_str());
  closeWheel();
}

static void changeVolume(int steps) {
  int volume;
  {
    std::lock_guard<std::mutex> g(state.lock);
    if (!state.online) return;
    volume = constrain(state.volume + steps * VOLUME_STEP, 0, 100);
    state.volume = volume;
    state.volumeSetAt = millis();
    state.version++;
  }
  volumeUntil = millis() + 1500;
  send(CMD_VOLUME, volume);
}

static void togglePlay() {
  {
    std::lock_guard<std::mutex> g(state.lock);
    if (!state.online) return;
    state.playing = !state.playing;  // show it at once; the next poll confirms
    state.version++;
  }
  send(CMD_TOGGLE);
}

// The WiiM only changes from the list opened by tapping its name.
static void gesture(Gesture g, int steps) {
  if (wheel != W_NONE) {
    wheelUntil = millis() + 12000;
    if (g != G_NONE) expand();
    if ((g == G_TURN || g == G_HOLD_TURN) && items.size()) {
      int n = items.size();
      selection = ((selection + (steps > 0 ? 1 : -1)) % n + n) % n;
      drawWheel();
    } else if (g == G_PRESS || g == G_DOUBLE) choose();
    return;
  }
  if (g == G_TURN || g == G_HOLD_TURN) changeVolume(steps);
  else if (g == G_PRESS) togglePlay();
  else if (g == G_DOUBLE) send(CMD_NEXT);
}

void uiTurn(int steps) { gesture(button.turn(millis()), steps); }
void uiButton(bool pressed) { gesture(button.sample(pressed, millis()), 0); }

// Artwork and home screens: a tap shows the controls. With controls up: tap the name for the WiiM list,
// the source for inputs, or a button. Swipe left/right = next/previous; up = favourites; down = inputs.
void uiTouch(bool down, int x, int y) {
  static bool touching = false;
  static int x0, y0, x1, y1;
  if (down) {
    if (!touching) touching = true, x0 = x, y0 = y;
    x1 = x, y1 = y;
    return;
  }
  if (!touching) return;
  touching = false;
  int dx = x1 - x0, dy = y1 - y0;
  if (abs(dx) < 40 && abs(dy) < 40) {
    if (wheel != W_NONE) {
      expand();
      if (y0 >= 360) closeWheel();
      else if (y0 < 190 && items.size()) uiTurn(-1);
      else if (y0 > 280 && items.size()) uiTurn(1);
      else choose();
      return;
    }
    bool expanded = (int32_t)(expandedUntil - millis()) > 0;
    expand();
    if (!expanded) return;
    if (y0 < 95) openWheel(W_DEVICES);
    else if (y0 < 165) openWheel(W_INPUTS);
    else if (y0 > 405) openWheel(W_PRESETS);
    else if (y0 > 305) {
      if (x0 < 185) send(CMD_PREV);
      else if (x0 < 295) togglePlay();
      else send(CMD_NEXT);
    }
  } else if (wheel != W_NONE) closeWheel();
  else if (abs(dx) > abs(dy)) send(dx < 0 ? CMD_NEXT : CMD_PREV);
  else openWheel(dy < 0 ? W_PRESETS : W_INPUTS);
}

static lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, int y, int width, uint32_t colour) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(colour), 0);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(l, width);
  lv_obj_set_height(l, lv_font_get_line_height(font));
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
  lv_label_set_text(l, "");
  return l;
}

static lv_obj_t *arc(int size, int width, uint32_t colour, int start, int end) {
  lv_obj_t *a = lv_arc_create(lv_screen_active());
  lv_obj_set_size(a, size, size);
  lv_obj_center(a);
  lv_arc_set_bg_angles(a, start, end);
  lv_arc_set_range(a, 0, 1000);
  lv_arc_set_value(a, 0);
  lv_obj_remove_style(a, nullptr, LV_PART_KNOB);
  lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
  lv_obj_set_style_arc_width(a, width, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(a, lv_color_hex(0x303038), LV_PART_MAIN);
  lv_obj_set_style_arc_color(a, lv_color_hex(colour), LV_PART_INDICATOR);
  return a;
}

static lv_obj_t *roundButton(const char *symbol, int x, int y, int width, int height, const lv_font_t *font,
                             lv_obj_t **inside = nullptr) {
  lv_obj_t *b = lv_obj_create(lv_screen_active());
  lv_obj_set_size(b, width, height);
  lv_obj_set_pos(b, x - width / 2, y - height / 2);
  lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(0x2a2a34), 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_80, 0);
  lv_obj_set_style_border_width(b, 0, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *l = lv_label_create(b);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_white(), 0);
  lv_label_set_text(l, symbol);
  lv_obj_center(l);
  if (inside) *inside = l;
  return b;
}

static lv_obj_t *panel() {
  lv_obj_t *p = lv_obj_create(lv_screen_active());
  lv_obj_set_size(p, SCREEN_SIZE, SCREEN_SIZE);
  lv_obj_set_style_radius(p, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(p, lv_color_hex(0x0b0b10), 0);
  lv_obj_set_style_border_width(p, 0, 0);
  lv_obj_set_style_pad_all(p, 0, 0);
  lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_center(p);
  show(p, false);
  return p;
}

void uiBegin() {
  lv_obj_t *screen = lv_screen_active();
  lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
  lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

  art = lv_image_create(screen);
  lv_obj_set_pos(art, 0, 0);
  artImage.header.magic = LV_IMAGE_HEADER_MAGIC;
  artImage.header.cf = LV_COLOR_FORMAT_RGB565;
  artImage.header.w = artImage.header.h = SCREEN_SIZE;
  artImage.header.stride = SCREEN_SIZE * 2;
  artImage.data_size = SCREEN_SIZE * SCREEN_SIZE * 2;
  show(art, false);

  shade = lv_obj_create(screen);  // dims the artwork behind the controls
  lv_obj_set_size(shade, SCREEN_SIZE, SCREEN_SIZE);
  lv_obj_set_pos(shade, 0, 0);
  lv_obj_set_style_radius(shade, 0, 0);
  lv_obj_set_style_border_width(shade, 0, 0);
  lv_obj_set_style_bg_color(shade, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(shade, LV_OPA_60, 0);
  lv_obj_remove_flag(shade, LV_OBJ_FLAG_SCROLLABLE);
  show(shade, false);

  ring = arc(478, 10, 0xffb300, 0, 360);  // track progress
  lv_arc_set_rotation(ring, 270);

  top = label(screen, &font_26, 46, 320, 0xffffff);
  lv_obj_set_style_max_width(top, 320, 0);
  static lv_font_t withSymbols = font_26;
  withSymbols.fallback = &lv_font_montserrat_26;
  sourcePill = roundButton("", 240, 126, 200, 46, &withSymbols, &sourceText);
  big = label(screen, &font_clock, 165, 440, 0xffffff);  // the volume number
  date = label(screen, &font_26, 285, 380, 0xa0a0b0);
  // home: date, time, weather
  homeDate = label(screen, &font_26, 80, 380, 0xa0a0b0);
  clockText = label(screen, &font_clock, 145, 440, 0xffffff);
  sky = label(screen, &font_34, 284, 440, 0xffffff);
  range = label(screen, &font_26, 336, 420, 0xa0a0b0);
  // the track
  title = label(screen, &font_34, 312, 400, 0xffffff);
  artist = label(screen, &font_26, 355, 370, 0xd8d8e0);
  albumLine = label(screen, &font_26, 390, 300, 0x9c9cac);
  previous = roundButton(LV_SYMBOL_PREV, 130, 355, 76, 76, &lv_font_montserrat_28);
  play = roundButton(LV_SYMBOL_PLAY, 240, 355, 88, 88, &lv_font_montserrat_34, &playSymbol);
  next = roundButton(LV_SYMBOL_NEXT, 350, 355, 76, 76, &lv_font_montserrat_28);
  favourites = roundButton("Favourites", 240, 433, 180, 48, &font_26);
  pausedMark = roundButton(LV_SYMBOL_PAUSE, 240, 200, 100, 100, &lv_font_montserrat_48);
  volumeArc = arc(440, 24, 0x4fc3f7, 135, 45);

  wheelBox = panel();
  wheelHead = label(wheelBox, &font_26, 62, 300, 0x4fc3f7);
  wheelPrev = label(wheelBox, &font_26, 140, 360, 0x707080);
  wheelName = label(wheelBox, &font_34, 218, 440, 0xffffff);
  wheelNext = label(wheelBox, &font_26, 300, 360, 0x707080);
  wheelHint = label(wheelBox, &font_26, 396, 260, 0x9090a0);

  setupBox = panel();
  setupText = label(setupBox, &font_26, 52, 390, 0xffffff);
  lv_obj_set_height(setupText, 102);
  lv_label_set_long_mode(setupText, LV_LABEL_LONG_WRAP);
  qr = lv_qrcode_create(setupBox);
  lv_qrcode_set_size(qr, 220);
  lv_qrcode_set_dark_color(qr, lv_color_black());
  lv_qrcode_set_light_color(qr, lv_color_white());
  lv_obj_set_style_border_color(qr, lv_color_white(), 0);
  lv_obj_set_style_border_width(qr, 8, 0);
  lv_obj_align(qr, LV_ALIGN_TOP_MID, 0, 165);
}

static void refresh() {
  static uint32_t seen = 0, lastClock = 0, seenArt = 0;
  uint32_t now = millis(), generation;
  const uint16_t *pixels = artPixels(generation);
  if (generation != seenArt) {
    seenArt = generation;
    artImage.data = (const uint8_t *)pixels;
    if (pixels) {
      lv_image_cache_drop(&artImage);
      lv_image_set_src(art, &artImage);
      lv_obj_invalidate(art);
    }
    seen = 0;
  }

  static bool volumeShown = false, expandedShown = false, wheelSearching = false;
  if (wheel != W_NONE && (int32_t)(now - wheelUntil) > 0) closeWheel();
  bool showVolume = (int32_t)(volumeUntil - now) > 0;
  bool expanded = (int32_t)(expandedUntil - now) > 0;

  State &s = state;
  std::unique_lock<std::mutex> g(s.lock);
  if (s.version == seen && now - lastClock < 500 && showVolume == volumeShown && expanded == expandedShown) return;
  seen = s.version;
  lastClock = now;
  volumeShown = showVolume;
  expandedShown = expanded;

  // setup screen
  static bool portalShown = false;
  if (s.portal) {
    if (!portalShown) {
      portalShown = true;
      lv_label_set_text_fmt(setupText, "Scan to set up Wi-Fi,\nor join %s\npassword %s",
                            s.portalName.c_str(), s.portalPass.c_str());
      String join = "WIFI:T:WPA;S:" + s.portalName + ";P:" + s.portalPass + ";;";
      lv_qrcode_update(qr, join.c_str(), join.length());
      closeWheel();
      show(setupBox, true);
    }
    return;
  }

  bool searchingNow = s.searching, devicesWheel = wheel == W_DEVICES;
  struct tm t;
  bool timed = getLocalTime(&t, 0);
  char clock[8] = "--:--", day[32] = "";
  if (timed) {
    strftime(clock, sizeof(clock), "%H:%M", &t);
    strftime(day, sizeof(day), "%A %e %B", &t);
  }
  if (s.playing) lastPlaying = now, everPlayed = true;
  // inputs such as HDMI have no track to show, so they get the home screen too
  bool loaded = s.online && s.title.length();
  // the track stays up while playing and for a moment after; otherwise the home screen
  bool recent = s.playing || (everPlayed && now - lastPlaying < IDLE_MS);
  bool controls = expanded && !showVolume;
  bool track = loaded && recent && !expanded && !showVolume;
  bool home = !expanded && !showVolume && !track;
  bool picture = loaded && pixels && s.artUrl.length() && (track || controls);

  show(art, picture);
  show(shade, picture && controls);
  show(homeDate, home);
  show(clockText, home);
  show(sky, home);
  show(range, home);
  show(title, track || controls);
  show(artist, track || controls);
  show(albumLine, track);
  show(pausedMark, track && !s.playing);
  show(volumeArc, showVolume);
  show(big, showVolume);
  show(date, showVolume);
  for (lv_obj_t *b : {top, sourcePill, previous, play, next, favourites}) show(b, controls);
  show(ring, loaded && !home && !showVolume && s.length > 0 && (s.input == "wifi" || s.input == "bluetooth"));

  String degrees = s.hasWeather ? String(s.temp) + "\xC2\xB0" : String();
  String source = s.source;
  if (source.isEmpty())
    for (auto &i : inputsFor(s.device.model.c_str()))
      if (s.input == i.id) source = i.name;
  if (showVolume) {
    text(big, String(s.volume));
    text(date, s.device.name);
    lv_arc_set_value(volumeArc, s.volume * 10);
  }
  if (home) {
    text(clockText, clock);
    text(homeDate, String(day));
    text(sky, s.hasWeather ? degrees + "  " + s.sky : String(""));
    String detail = s.hasWeather ? "High " + String(s.high) + "\xC2\xB0  Low " + String(s.low) + "\xC2\xB0  Rain " + String(s.rain) + "%" : String("");
    text(range, s.online ? detail : s.message);
  }
  if (track || controls) {
    // with the controls up the two lines move above the buttons; with nothing loaded they show time and weather
    lv_obj_set_y(title, controls ? 196 : 312);
    lv_obj_set_y(artist, controls ? 244 : 355);
    String heading = s.title.length() ? s.title : String(clock) + (s.hasWeather ? "   " + degrees + " " + s.sky : String(""));
    String second = s.title.length() ? s.artist : !s.online ? s.message : String(day);
    text(title, heading);
    text(artist, second);
    text(albumLine, s.album);
    text(top, s.device.name.length() ? s.device.name : String("WiiM"));
    text(sourceText, source + "  " + LV_SYMBOL_DOWN);
    text(playSymbol, s.playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
  }
  if (s.length) {
    uint32_t at = s.position + (s.playing ? now - s.positionAt : 0);
    lv_arc_set_value(ring, min<uint64_t>(1000, (uint64_t)at * 1000 / s.length));
  }
  g.unlock();

  // the device list fills in while a search runs
  if (devicesWheel && wheelSearching && !searchingNow) {
    loadItems(W_DEVICES);
    drawWheel();
  }
  wheelSearching = searchingNow;
}

void uiLoop() {
  static int32_t lastSteps = 0;
  static uint32_t lastButton = 0;
  int32_t steps = knobSteps;
  if (steps != lastSteps) {
    int d = steps - lastSteps;
    lastSteps = steps;
    uiTurn(d);
  }
  if (millis() - lastButton >= 10) {
    lastButton = millis();
    extern bool simulating();
    if (!simulating()) {
      uiButton(buttonPressed());
      int x = 0, y = 0;
      bool down = touchRead(x, y);
      uiTouch(down, x, y);
    }
  }
  refresh();
}
