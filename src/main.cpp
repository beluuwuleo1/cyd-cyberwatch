#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>

TFT_eSPI tft = TFT_eSPI();
Preferences prefs;

static const uint16_t BLACK = TFT_BLACK;
static const uint16_t WHITE = TFT_WHITE;
static const uint16_t MUTED = 0x7BEF;
static const uint16_t PANEL = 0x1082;
static const uint16_t ACCENT = 0x07FF;
static const uint16_t GREEN = 0x07E0;
static const int FACE_X = 40;
static const int FACE_Y = 0;
static const int FACE_SIZE = 240;
static const int CELL = 80;
static const int APP_COUNT = 9;

const char *appNames[APP_COUNT] = {
  "Clock", "Wi-Fi", "Bluetooth", "Weather", "Notes",
  "Timer", "Music", "Settings", "System"
};
const char *appGlyphs[APP_COUNT] = {
  "CLK", "W", "BT", "WX", "N", "T", "M", "SET", "SYS"
};
const uint16_t appColors[APP_COUNT] = {
  0x07FF, 0x001F, 0x7BEF, 0xFD20, 0xFFE0,
  0xF800, 0xF81F, 0x39E7, 0x07E0
};

enum Screen { HOME, LAUNCHER, APP_VIEW, CONTROL };
Screen screen = HOME;
int appOrder[APP_COUNT];
bool dragging = false;
int dragApp = -1;
int dragFrom = -1;
int dragX = 0, dragY = 0;
int touchStartX = 0, touchStartY = 0;
bool wasTouched = false;
uint32_t lastClock = 0;
uint32_t lastDraw = 0;
int openedApp = 0;

void saveOrder() {
  prefs.putBytes("order", appOrder, sizeof(appOrder));
}
void loadOrder() {
  for (int i = 0; i < APP_COUNT; ++i) appOrder[i] = i;
  if (prefs.getBytesLength("order") == sizeof(appOrder)) {
    prefs.getBytes("order", appOrder, sizeof(appOrder));
    bool valid[APP_COUNT] = {};
    for (int i = 0; i < APP_COUNT; ++i) {
      if (appOrder[i] < 0 || appOrder[i] >= APP_COUNT || valid[appOrder[i]]) {
        for (int j = 0; j < APP_COUNT; ++j) appOrder[j] = j;
        break;
      }
      valid[appOrder[i]] = true;
    }
  }
}
void centered(const String &s, int y, uint8_t size, uint16_t color) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(color, BLACK);
  tft.setTextSize(size);
  tft.drawString(s, 160, y);
}
void drawTopLabel(const char *label) {
  tft.fillScreen(BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(WHITE, BLACK);
  tft.setTextSize(2);
  tft.drawString(label, 48, 10);
  tft.drawFastHLine(48, 36, 224, PANEL);
}
void drawHome() {
  tft.fillScreen(BLACK);
  tft.drawRoundRect(FACE_X + 4, 4, FACE_SIZE - 8, FACE_SIZE - 8, 28, PANEL);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(MUTED, BLACK);
  tft.setTextSize(2);
  tft.drawString("CYBERWATCH", 160, 35);
  struct tm timeinfo;
  char timeBuf[8] = "--:--";
  char dateBuf[24] = "Offline mode";
  if (getLocalTime(&timeinfo, 5)) {
    strftime(timeBuf, sizeof(timeBuf), "%H:%M", &timeinfo);
    strftime(dateBuf, sizeof(dateBuf), "%a, %d %b", &timeinfo);
  } else {
    uint32_t mins = millis() / 60000;
    snprintf(timeBuf, sizeof(timeBuf), "%02lu:%02lu",
      (unsigned long)((mins / 60) % 24), (unsigned long)(mins % 60));
  }
  tft.setTextColor(WHITE, BLACK);
  tft.setTextSize(5);
  tft.drawString(timeBuf, 160, 105);
  tft.setTextColor(MUTED, BLACK);
  tft.setTextSize(2);
  tft.drawString(dateBuf, 160, 145);
  tft.drawRoundRect(64, 176, 88, 38, 12, PANEL);
  tft.drawRoundRect(168, 176, 88, 38, 12, PANEL);
  tft.setTextColor(WHITE, BLACK);
  tft.setTextSize(1);
  tft.drawString("APPS", 108, 195);
  tft.drawString("CONTROLS", 212, 195);
  tft.setTextColor(GREEN, BLACK);
  tft.drawString("● OFFLINE READY", 160, 226);
}
void drawAppIcon(int slot, int x, int y, bool selected = false) {
  int app = appOrder[slot];
  if (dragging && app == dragApp) return;
  int cx = x + CELL / 2;
  int cy = y + 27;
  tft.fillRoundRect(x + 13, y + 5, 54, 48, 16, PANEL);
  tft.drawRoundRect(x + 13, y + 5, 54, 48, 16, selected ? ACCENT : appColors[app]);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(appColors[app], PANEL);
  tft.setTextSize(2);
  tft.drawString(appGlyphs[app], cx, cy);
  tft.setTextColor(WHITE, BLACK);
  tft.setTextSize(1);
  tft.drawString(appNames[app], cx, y + 65);
}
void drawLauncher() {
  tft.fillScreen(BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(WHITE, BLACK);
  tft.setTextSize(2);
  tft.drawString("APPS", 12, 8);
  tft.setTextColor(MUTED, BLACK);
  tft.setTextSize(1);
  tft.drawString("HOLD + DRAG TO REORDER", 125, 16);
  for (int i = 0; i < APP_COUNT; ++i) {
    int x = 40 + (i % 3) * CELL;
    int y = 32 + (i / 3) * 68;
    drawAppIcon(i, x, y);
  }
}
void drawControls() {
  drawTopLabel("CONTROL CENTER");
  const char *labels[] = {"Wi-Fi", "Bluetooth", "Brightness", "Back to watch"};
  for (int i = 0; i < 4; ++i) {
    int y = 54 + i * 42;
    tft.drawRoundRect(48, y, 224, 32, 10, PANEL);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(WHITE, BLACK);
    tft.setTextSize(2);
    tft.drawString(labels[i], 60, y + 16);
    tft.setTextColor(MUTED, BLACK);
    tft.setTextSize(1);
    tft.drawString(i == 0 ? "OFFLINE" : (i == 1 ? "OFFLINE" : (i == 2 ? "100%" : "HOME")), 245, y + 16);
  }
}
void drawAppView() {
  tft.fillScreen(BLACK);
  tft.drawRoundRect(42, 16, 236, 208, 24, PANEL);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(appColors[openedApp], BLACK);
  tft.setTextSize(4);
  tft.drawString(appGlyphs[openedApp], 160, 78);
  tft.setTextColor(WHITE, BLACK);
  tft.setTextSize(2);
  tft.drawString(appNames[openedApp], 160, 125);
  tft.setTextColor(MUTED, BLACK);
  tft.setTextSize(1);
  tft.drawString("LOCAL / OFFLINE APP", 160, 155);
  tft.drawRoundRect(105, 184, 110, 28, 10, PANEL);
  tft.drawString("BACK", 160, 198);
}
void redraw() {
  if (screen == HOME) drawHome();
  else if (screen == LAUNCHER) drawLauncher();
  else if (screen == CONTROL) drawControls();
  else drawAppView();
}
int slotAt(int x, int y) {
  if (x < 40 || x >= 280 || y < 32 || y >= 236) return -1;
  int col = (x - 40) / CELL;
  int row = (y - 32) / 68;
  if (col < 0 || col > 2 || row < 0 || row > 2) return -1;
  return row * 3 + col;
}
void swapSlots(int a, int b) {
  if (a < 0 || b < 0 || a >= APP_COUNT || b >= APP_COUNT || a == b) return;
  int tmp = appOrder[a]; appOrder[a] = appOrder[b]; appOrder[b] = tmp;
}
void handleLauncherTouch(int x, int y, bool pressed) {
  int slot = slotAt(x, y);
  if (pressed && !wasTouched) {
    touchStartX = x; touchStartY = y;
    if (slot >= 0) {
      dragFrom = slot;
      dragApp = appOrder[slot];
      dragX = x; dragY = y;
      dragging = false;
    }
  } else if (pressed && dragFrom >= 0) {
    if (abs(x - touchStartX) > 5 || abs(y - touchStartY) > 5) dragging = true;
    if (dragging) {
      dragX = x; dragY = y;
      int target = slotAt(x, y);
      if (target >= 0 && target != dragFrom) {
        swapSlots(dragFrom, target);
        dragFrom = target;
        drawLauncher();
      }
      tft.fillRoundRect(dragX - 28, dragY - 25, 56, 50, 14, PANEL);
      tft.drawRoundRect(dragX - 28, dragY - 25, 56, 50, 14, ACCENT);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(WHITE, PANEL);
      tft.setTextSize(1);
      tft.drawString(appNames[dragApp], dragX, dragY);
    }
  } else if (!pressed && wasTouched) {
    if (dragging) {
      saveOrder();
      drawLauncher();
    } else if (dragFrom >= 0) {
      openedApp = appOrder[dragFrom];
      screen = APP_VIEW;
      drawAppView();
    }
    dragFrom = -1; dragApp = -1; dragging = false;
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);
  prefs.begin("cyberwatch", false);
  loadOrder();
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(BLACK);
  uint16_t calData[5] = { 275, 3620, 264, 3532, 1 };
  tft.setTouch(calData);
  WiFi.mode(WIFI_OFF);
  btStop();
  drawHome();
  Serial.println("CYD Cyberwatch ready - offline-first dark UI");
}
void loop() {
  uint16_t x = 0, y = 0;
  bool touched = tft.getTouch(&x, &y, 600);
  if (screen == LAUNCHER) {
    handleLauncherTouch(x, y, touched);
  } else if (touched && !wasTouched) {
    if (screen == HOME) {
      if (x > 150 && y > 165) { screen = CONTROL; drawControls(); }
      else if (y > 160 || x > 210) { screen = LAUNCHER; drawLauncher(); }
    } else if (screen == CONTROL) {
      if (y > 175) { screen = HOME; drawHome(); }
    } else if (screen == APP_VIEW) {
      screen = LAUNCHER; drawLauncher();
    }
  }
  wasTouched = touched;
  if (screen == HOME && millis() - lastClock > 1000) {
    lastClock = millis();
    drawHome();
  }
  delay(12);
}
