// MADE BY ANSHIL RAO
// CODED BY GEMINI AI
// YOU ARE FREE TO EDIT THE CODE BECAUSE IT DOES NOT HAVE COPYRIGHT
// LIBRARIES USED :
// MCUFRIEND_kbv.h 
// Adafruit_GFX.h
// TouchScreen.h
// EEPROM.h
// avr/pgmspace.h
// ctype.h
// ITEMS USED :
// ARDUINO UNO R3
// 2.4 INCH TOUCHSCREEN MODULE

#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>
#include <TouchScreen.h>
#include <EEPROM.h>
#include <avr/pgmspace.h>
#include <ctype.h>

#ifdef PAINT
#undef PAINT
#endif

#define TFT_ID 0x9341

MCUFRIEND_kbv tft;
const int XP = 7, XM = A1, YP = A2, YM = 6;
TouchScreen ts(XP, YP, XM, YM, 300);

const int TS_LEFT = 906, TS_RT = 201, TS_TOP = 938, TS_BOT = 208;
const int MIN_P = 120, MAX_P = 950;

constexpr int EE_MAGIC = 0, EE_PIN = 1, EE_12H = 5, EE_WALL = 6, EE_NOTE = 7, EE_NET = 108, EE_CLK = 109, EE_CWALL = 112, EE_PAINT = 124, EE_CONT = 664;
constexpr uint8_t NOTE_MAX = 100, MAGIC_V = 0x64, PW = 30, PH = 36;
constexpr uint16_t PAINT_BYTES = (PW * PH) / 2;

enum Screen { LOCK, HOME, PHONE, CONT, MSG, CALC, TIMER, SET, NOTE, TASK, PAINT };
enum SetSub { SUB_MAIN, SUB_WALLS, SUB_PIN, SUB_CLK, SUB_MAKE_WALL };

Screen curApp = LOCK;
SetSub setSub = SUB_MAIN;
uint8_t homePage = 0;

char pinCode[5] = "1234", pinBuf[5], newPinBuf[5];
uint8_t pinLen = 0, newPinLen = 0;

char cNames[3][9] = { "MOM", "DAD", "HELP" };
char cNums[3][13]  = { "9876543210", "9876543211", "112" };
bool contEdit = false, contEditNum = false;
uint8_t contIdx = 0;

uint8_t clkDigits[4] = {1, 2, 0, 5}, clkLen = 0;

bool use12h = false, qwShift = true, qwSym = false, noteDirty = false, inCall = false, cSec = false;
bool touchArmed = true, volteOn = true, wallCustom = false, wallAdv = false, screenOff = false;
uint8_t releaseCount = 0;
unsigned long ignoreUntil = 0;

uint8_t hr = 12, mn = 5, lastMin = 255, batPct = 100;
uint8_t wallIdx = 0, accIdx = 0, pwrMode = 1, msgIdx = 0;
uint8_t wallBaseIdx = 0, wallPat = 1, wallAccIdx = 0, paintColor = 1;
int pLastX = -1, pLastY = -1;
uint8_t sigBars = 3, netGen = 3;
unsigned long lastClk = 0, lastPoll = 0, lastTouch = 0, lastFpsMs = 0, lastDrain = 0;
uint16_t fpsFrames = 0, fpsVal = 0;

char noteBuf[NOTE_MAX + 1], dialBuf[13], cDisp[12] = "0";
uint8_t noteLen = 0, dialLen = 0;
long cA = 0, cB = 0;
char cOp = 0;

bool tRun = false, tTimeUp = false, tEdit = false;
uint8_t tEditDigits[4] = {0, 1, 0, 0}, tEditCount = 0;
unsigned long tRemainMs = 60000UL, tTargetMs = 60000UL, tEndMs = 0, tLastDispSec = 999999UL;

uint8_t paintPacked[PAINT_BYTES];

static const uint16_t WALLS[4] PROGMEM = { 0x084A, 0x7800, 0x0320, 0x10A2 };
static const uint16_t PALETTE[6] PROGMEM = { 0x084A, 0x7800, 0x0320, 0x0018, 0x4010, 0x2104 };
static const uint16_t PAINT_COLS[7] PROGMEM = { 0x0000, 0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xFFFF };
static const uint16_t ACCS[4] PROGMEM = { 0x07FF, 0xFFE0, 0xFD20, 0x07E0 };
static const char GEN_LBL[4][3] PROGMEM = { "2G", "3G", "4G", "5G" };
static const char PAT_LBL[4][5] PROGMEM = { "FLAT", "GRID", "DOTS", "BAND" };
static const char KP[12][4] PROGMEM = { "1","2","3","4","5","6","7","8","9","CLR","0","OK" };
static const char TKP[12][4] PROGMEM = { "1","2","3","4","5","6","7","8","9","CLR","0","GO" };
static const char APP_LBL[8][6] PROGMEM = { "PHONE","CONT","MSG","CALC","TIMER","SET","NOTE","TASK" };
static const uint16_t APP_COL[8] PROGMEM = { 0x03E0, 0x041F, 0xFD20, 0x781F, 0x07FF, 0xF810, 0xFFE0, 0x07E0 };
static const char M_FROM[3][5] PROGMEM = { "MOM", "BANK", "HOME" };
static const char M_TEXT[3][12] PROGMEM = { "Call free!", "OTP:482910", "Dinner 8PM" };
static const char QW_ROW[3][11] PROGMEM = { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM" };
static const char SYM_ROW[3][11] PROGMEM = { "!@#$%^&*()", "-_=+[]{}|", ":'\",.<>?/\\" };
static const char CALC_K[] PROGMEM = "789/456*123-C0=+";

uint16_t col16(const uint16_t *t, uint8_t i) { return pgm_read_word(t + i); }
uint16_t wallCol() { return col16(wallCustom ? PALETTE : WALLS, wallCustom ? (wallBaseIdx % 6) : (wallIdx & 3)); }
uint16_t accCol()  { return col16(ACCS, accIdx & 3); }
bool inBox(int px, int py, int x, int y, int w, int h) { return px >= x && px <= x + w && py >= y && py <= y + h; }
void restoreLcdBus() { pinMode(XM, OUTPUT); pinMode(YP, OUTPUT); digitalWrite(XM, HIGH); digitalWrite(YP, HIGH); }
void eeUp(int addr, uint8_t val) { EEPROM.update(addr, val); EEPROM.update(EE_MAGIC, MAGIC_V); }
void eeBlock(int addr, const uint8_t *src, uint16_t n) { for (uint16_t i = 0; i < n; i++) EEPROM.update(addr + i, src[i]); EEPROM.update(EE_MAGIC, MAGIC_V); }

void setScreenOff(bool off) {
  if (screenOff == off) return;
  screenOff = off;
  tft.pushCommand(off ? 0x28 : 0x29, nullptr, 0);
  restoreLcdBus();
}

uint8_t getPaintCell(uint8_t cx, uint8_t cy) {
  uint16_t idx = (uint16_t)cy * PW + cx;
  uint8_t b = paintPacked[idx >> 1];
  return (idx & 1) ? (b & 0x0F) : (b >> 4);
}
void setPaintCell(uint8_t cx, uint8_t cy, uint8_t val) {
  if (cx >= PW || cy >= PH) return;
  uint16_t idx = (uint16_t)cy * PW + cx;
  uint8_t &b = paintPacked[idx >> 1];
  b = (idx & 1) ? ((b & 0xF0) | (val & 0x0F)) : ((b & 0x0F) | ((val & 0x0F) << 4));
}
void clearPaint() { memset(paintPacked, 0, sizeof(paintPacked)); }
void savePaint() { eeBlock(EE_PAINT, paintPacked, PAINT_BYTES); }
void loadPaint() { for (uint16_t i = 0; i < PAINT_BYTES; i++) paintPacked[i] = EEPROM.read(EE_PAINT + i); }

void saveContacts() {
  int addr = EE_CONT;
  for (uint8_t i = 0; i < 3; i++) {
    eeBlock(addr, (const uint8_t *)cNames[i], 9); addr += 9;
    eeBlock(addr, (const uint8_t *)cNums[i], 13); addr += 13;
  }
}
void loadContacts() {
  int addr = EE_CONT;
  for (uint8_t i = 0; i < 3; i++) {
    char n[9], num[13]; bool nok = false, dok = false;
    for (uint8_t j = 0; j < 9; j++) { n[j] = EEPROM.read(addr++); if (n[j] >= 32 && n[j] < 127) nok = true; }
    for (uint8_t j = 0; j < 13; j++) { num[j] = EEPROM.read(addr++); if (num[j] >= '0' && num[j] <= '9') dok = true; }
    n[8] = num[12] = '\0';
    if (nok && n[0]) strcpy(cNames[i], n);
    if (dok && num[0]) strcpy(cNums[i], num);
  }
}

unsigned long timerMsNow(unsigned long now) { return !tRun ? tRemainMs : ((long)(tEndMs - now) > 0 ? (tEndMs - now) : 0UL); }
unsigned long editDigitsToMs() {
  uint16_t m = tEditDigits[0] * 10 + tEditDigits[1], s = tEditDigits[2] * 10 + tEditDigits[3];
  if (s >= 60) { m += s / 60; s %= 60; }
  return (m * 60UL + s) * 1000UL;
}
void loadEditFromMs(unsigned long ms) {
  unsigned long sec = (ms + 999UL) / 1000UL, m = (sec / 60UL) % 100UL, s = sec % 60UL;
  tEditDigits[0] = m / 10; tEditDigits[1] = m % 10; tEditDigits[2] = s / 10; tEditDigits[3] = s % 10;
}

void savePin() { eeBlock(EE_PIN, (const uint8_t *)pinCode, 4); }
void saveWall() { eeUp(EE_WALL, ((wallIdx & 3) << 2) | (accIdx & 3)); }
void saveCustomWall() { eeUp(EE_CWALL, (wallCustom ? 0x80 : 0) | (wallAdv ? 0x40 : 0) | ((wallBaseIdx % 6) << 3) | ((wallPat & 3) << 1) | (wallAccIdx & 1)); }
void saveNet() { eeUp(EE_NET, ((sigBars & 7) << 3) | ((netGen & 3) << 1) | (volteOn ? 1 : 0)); }
void saveClk() { EEPROM.update(EE_CLK + 1, hr); eeUp(EE_CLK + 2, mn); }
void saveNote() {
  uint8_t tmp[NOTE_MAX];
  for (uint8_t i = 0; i < NOTE_MAX; i++) tmp[i] = i < noteLen ? (uint8_t)noteBuf[i] : 0;
  eeBlock(EE_NOTE, tmp, NOTE_MAX); noteDirty = false;
}

void loadPrefs() {
  if (EEPROM.read(EE_MAGIC) != MAGIC_V) return;
  char t[5]; bool ok = true;
  for (uint8_t i = 0; i < 4; i++) { t[i] = EEPROM.read(EE_PIN + i); if (t[i] < '0' || t[i] > '9') ok = false; }
  t[4] = '\0'; if (ok) strcpy(pinCode, t);
  uint8_t v = EEPROM.read(EE_12H); if (v <= 1) use12h = v;
  v = EEPROM.read(EE_WALL); if (v != 0xFF) { wallIdx = (v >> 2) & 3; accIdx = v & 3; }
  v = EEPROM.read(EE_CWALL); if (v != 0xFF) { wallCustom = v & 0x80; wallAdv = v & 0x40; wallBaseIdx = (v >> 3) % 6; wallPat = (v >> 1) & 3; wallAccIdx = v & 1; }
  v = EEPROM.read(EE_NET); if (v != 0xFF) { uint8_t b = (v >> 3) & 7; sigBars = b <= 4 ? b : 3; netGen = (v >> 1) & 3; volteOn = v & 1; }
  uint8_t eh = EEPROM.read(EE_CLK + 1), em = EEPROM.read(EE_CLK + 2);
  if (eh < 24 && em < 60) { hr = eh; mn = em; }
  noteLen = 0;
  for (uint8_t i = 0; i < NOTE_MAX; i++) { char c = EEPROM.read(EE_NOTE + i); if (!c) break; if (c >= 32 && c < 127) noteBuf[noteLen++] = c; }
  noteBuf[noteLen] = '\0';
  loadPaint(); loadContacts();
}

void drawPatternRect(int x, int y, int w, int h, uint16_t base, uint8_t pat, uint16_t trim, uint8_t step) {
  tft.fillRect(x, y, w, h, base);
  if (pat == 1) {
    for (int gx = x + step; gx < x + w; gx += step) tft.drawFastVLine(gx, y, h, trim);
    for (int gy = y + step; gy < y + h; gy += step) tft.drawFastHLine(x, gy, w, trim);
  } else if (pat == 2) {
    for (int gy = y + step / 2; gy < y + h; gy += step)
      for (int gx = x + step / 2; gx < x + w; gx += step) tft.fillRect(gx - 1, gy - 1, 3, 3, trim);
  } else if (pat == 3) {
    for (int gy = y; gy < y + h; gy += step * 2) tft.fillRect(x, gy, w, step, trim);
  }
}

void drawPaintOverlay(int x, int y, int cw, int ch) {
  for (uint8_t cy = 0; cy < PH; cy++)
    for (uint8_t cx = 0; cx < PW; cx++) {
      uint8_t v = getPaintCell(cx, cy);
      if (v) tft.fillRect(x + cx * cw, y + cy * ch, cw, ch, col16(PAINT_COLS, v));
    }
}

void btn(int x, int y, int w, int h, uint16_t f, const char *l, uint8_t s, uint16_t b = 0xFFFF) {
  tft.fillRect(x, y, w, h, f); tft.drawRect(x, y, w, h, b);
  tft.setTextColor(0xFFFF, f); tft.setTextSize(s);
  tft.setCursor(x + (w - (int)strlen(l) * 6 * s) / 2, y + (h - 8 * s) / 2);
  tft.print(l);
}

uint16_t barBg() { return tTimeUp ? 0x7800 : 0x10A2; }

void drawBootScreen() {
  tft.fillScreen(0x0000);
  tft.setTextColor(0x07FF, 0x0000); tft.setTextSize(2); tft.setCursor(32, 148);
  tft.print(F("BOOTING..."));
  delay(350);
  restoreLcdBus();
}

void drawClock() {
  uint16_t bg = barBg();
  tft.fillRect(104, 6, 66, 20, bg);
  tft.setTextColor(0xFFFF, bg); tft.setTextSize(2); tft.setCursor(105, 8);
  uint8_t h = use12h ? ((hr % 12) ? (hr % 12) : 12) : hr;
  if (h < 10) tft.print('0'); tft.print(h); tft.print(':');
  if (mn < 10) tft.print('0'); tft.print(mn);
  if (use12h) { tft.setTextSize(1); tft.setCursor(164, 14); tft.print(hr >= 12 ? 'P' : 'A'); }
}

void drawSignalMeter(int x, int y, uint16_t bg) {
  char gl[3]; strcpy_P(gl, GEN_LBL[netGen & 3]);
  tft.fillRect(x, y, 64, 22, bg);
  for (uint8_t i = 0; i < 4; i++) tft.fillRect(x + i * 5, y + 15 - i * 4, 3, 5 + i * 4, i < sigBars ? 0xFFFF : 0x528A);
  tft.setTextSize(1); tft.setTextColor(0xFFFF, bg); tft.setCursor(x + 23, y + 3); tft.print(gl);
  tft.setTextColor(volteOn ? accCol() : 0x7BEF, bg); tft.setCursor(x + 23, y + 13); tft.print(volteOn ? F("V:ON") : F("V:OFF"));
}

void drawBattery(int x, int y, uint16_t bg) {
  tft.fillRect(x, y, 66, 22, bg);
  tft.drawRect(x + 2, y + 5, 22, 12, 0xFFFF); tft.fillRect(x + 24, y + 8, 2, 6, 0xFFFF);
  uint8_t pct = batPct > 100 ? 100 : batPct;
  uint8_t fw = (uint8_t)(((uint16_t)pct * 18 + 50) / 100);
  if (fw) tft.fillRect(x + 4, y + 7, fw, 8, pct <= 20 ? 0xF800 : (pct <= 45 ? 0xFFE0 : 0x07E0));
  tft.setTextColor(0xFFFF, bg); tft.setTextSize(1); tft.setCursor(x + 29, y + 4); tft.print(pct); tft.print('%');
  tft.setTextColor(0x07FF, bg); tft.setCursor(x + 29, y + 13); tft.print(fpsVal);
}

void drawBar(const char *title, bool back) {
  uint16_t bg = barBg();
  tft.fillRect(0, 0, 240, 32, bg); tft.drawFastHLine(0, 31, 240, accCol());
  if (back) { btn(4, 4, 32, 24, 0x528A, "<", 2, accCol()); drawSignalMeter(39, 5, bg); }
  else { drawSignalMeter(4, 5, bg); tft.setTextColor(0xFFFF, bg); tft.setTextSize(1); tft.setCursor(70, 12); tft.print(tTimeUp ? "TIMEUP" : title); }
  drawClock(); drawBattery(173, 5, bg);
}

void drawKeypad(int y0, const char *rightLbl, uint16_t rightCol, const char (*table)[4] = KP) {
  char lbl[6];
  for (uint8_t i = 0; i < 12; i++) {
    if (i < 11) strcpy_P(lbl, table[i]); else { strncpy(lbl, rightLbl, 5); lbl[5] = '\0'; }
    btn(10 + (i % 3) * 75, y0 + (i / 3) * 48, 70, 42, i == 9 ? 0x7800 : (i == 11 ? rightCol : 0x2124), lbl, i >= 9 ? 2 : 3);
  }
}

void drawMiniNumPad(int y0) {
  char d[2] = {0, 0};
  for (uint8_t i = 0; i < 9; i++) { d[0] = '1' + i; btn(12 + (i % 3) * 74, y0 + (i / 3) * 34, 68, 30, 0x2124, d, 2); }
  int ry = y0 + 102;
  btn(12, ry, 68, 32, 0x7800, "CLR", 2); btn(86, ry, 68, 32, 0x2124, "0", 2); btn(160, ry, 68, 32, 0xD000, "DEL", 2);
}

int miniNumHit(int px, int py, int y0) {
  for (uint8_t i = 0; i < 9; i++) if (inBox(px, py, 12 + (i % 3) * 74, y0 + (i / 3) * 34, 68, 30)) return i;
  int ry = y0 + 102;
  return inBox(px, py, 12, ry, 68, 32) ? 9 : (inBox(px, py, 86, ry, 68, 32) ? 10 : (inBox(px, py, 160, ry, 68, 32) ? 11 : -1));
}

void drawBoxFrame(int x, int y, int w, int h, uint16_t col) { tft.fillRect(x, y, w, h, 0x0000); tft.drawRect(x, y, w, h, col); }

void drawPinBox(const char *status, uint8_t len, uint16_t col, int y0 = 44) {
  drawBoxFrame(16, y0, 208, 48, col);
  tft.setTextColor(col, 0x0000); tft.setTextSize(1); tft.setCursor(24, y0 + 6); tft.print(status);
  tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(3); tft.setCursor(66, y0 + 20);
  for (uint8_t i = 0; i < 4; i++) { tft.print(i < len ? '*' : '-'); tft.print(' '); }
}

void drawQwertyRows(int y0, int stepY, int h) {
  char ch[2] = {0, 0};
  const char (*rows)[11] = qwSym ? SYM_ROW : QW_ROW;
  for (uint8_t r = 0; r < 3; r++) {
    uint8_t n = strlen_P(rows[r]); int kw = 240 / n, y = y0 + r * stepY;
    for (uint8_t c = 0; c < n; c++) {
      char v = pgm_read_byte(&rows[r][c]);
      ch[0] = qwSym ? v : (qwShift ? v : tolower(v));
      btn(c * kw + 1, y, kw - 2, h, 0x2124, ch, 1);
    }
  }
}

void appendChar(char *buf, uint8_t &len, uint8_t maxLen, char ch) {
  if (ch > 0 && len < maxLen) { buf[len++] = qwSym ? ch : (qwShift ? ch : tolower(ch)); buf[len] = '\0'; }
}

void drawContEditUi() {
  drawBoxFrame(12, 40, 216, 76, accCol());
  tft.setTextSize(2);
  tft.setTextColor(contEditNum ? 0x7BEF : 0xFFFF, 0x0000); tft.setCursor(18, 52); tft.print(cNames[contIdx][0] ? cNames[contIdx] : "_");
  tft.setTextColor(contEditNum ? 0xFFFF : 0x7BEF, 0x0000); tft.setCursor(18, 84); tft.print(cNums[contIdx]);
  btn(12, 122, 68, 28, !contEditNum ? accCol() : 0x2124, "NAME", 1);
  btn(86, 122, 68, 28, contEditNum ? accCol() : 0x2124, "NUM", 1);
  btn(160, 122, 68, 28, 0x03E0, "SAVE", 1);
  tft.fillRect(0, 154, 240, 166, 0x0000);
  if (contEditNum) drawMiniNumPad(164);
  else {
    drawQwertyRows(168, 30, 26);
    btn(6, 268, 54, 36, qwShift && !qwSym ? accCol() : 0x528A, "CAPS", 1);
    btn(64, 268, 54, 36, qwSym ? accCol() : 0x528A, "SYM", 1);
    btn(122, 268, 56, 36, 0x7800, "CLR", 2); btn(182, 268, 52, 36, 0xD000, "DEL", 2);
  }
}

void drawMakeWallUi() {
  uint16_t base = col16(PALETTE, wallBaseIdx % 6), trim = col16(ACCS, wallAccIdx & 3);
  drawPatternRect(16, 42, 208, 108, base, wallPat, trim, 14);
  if (wallAdv)
    for (uint8_t cy = 0; cy < PH; cy += 3)
      for (uint8_t cx = 0; cx < PW; cx += 2) {
        uint8_t v = getPaintCell(cx, cy);
        if (v) tft.fillRect(16 + (cx * 208) / PW, 42 + (cy * 108) / PH, 7, 4, col16(PAINT_COLS, v));
      }
  tft.drawRect(16, 42, 208, 108, trim);
  char pl[5]; strcpy_P(pl, PAT_LBL[wallPat & 3]);
  btn(16, 158, 100, 40, base, "BASE", 2, trim); btn(124, 158, 100, 40, 0x2124, pl, 2, trim);
  btn(16, 206, 100, 40, trim, "TRIM", 2, 0xFFFF); btn(124, 206, 100, 40, wallAdv ? 0x03E0 : 0x528A, wallAdv ? "ADV:ON" : "ADV:OFF", 1);
  btn(16, 254, 100, 44, 0x7800, "CLR ART", 1); btn(124, 254, 100, 44, 0x041F, "SAVE", 2);
}

void drawNoteBox() {
  drawBoxFrame(8, 38, 224, 158, accCol());
  tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(1);
  int y = 44;
  for (uint8_t i = 0; i < noteLen && y <= 182; y += 10) {
    char line[35]; uint8_t k = 0; while (k < 34 && i < noteLen) line[k++] = noteBuf[i++];
    line[k] = '\0'; tft.setCursor(12, y); tft.print(line);
  }
  tft.setTextColor(accCol(), 0x0000); tft.setCursor(192, 185); tft.print(noteLen); tft.print(F("/100"));
}

void drawTimerTop() {
  unsigned long remMs = timerMsNow(millis());
  uint16_t bg = tTimeUp ? 0x7800 : (tEdit ? 0x001F : 0x0000);
  tft.fillRect(10, 38, 220, 62, bg); tft.drawRect(10, 38, 220, 62, tEdit ? 0xFFE0 : accCol());
  tft.setTextSize(4); tft.setTextColor(0xFFFF, bg); tft.setCursor(28, 54);
  if (tEdit) { for (uint8_t i = 0; i < 4; i++) { if (i == 2) tft.print(':'); tft.print(tEditDigits[i]); } }
  else {
    unsigned long sec = (remMs + 999UL) / 1000UL, m = (sec / 60UL) % 100UL, s = sec % 60UL;
    if (m < 10) tft.print('0'); tft.print(m); tft.print(':'); if (s < 10) tft.print('0'); tft.print(s);
  }
  btn(154, 46, 68, 44, tTimeUp ? 0xD000 : (tRun ? 0xFD20 : 0x7800), tTimeUp ? "ACK" : (tRun ? "PAUS" : "RST"), 2, tTimeUp ? 0xFFE0 : 0xFFFF);
}

void redrawTimer() { drawBar("TIMER", true); drawTimerTop(); drawKeypad(108, tRun ? "STOP" : "GO", tRun ? 0xD000 : 0x03E0, TKP); }

void drawBoxText(int x, int y, int w, int h, const char *txt, uint8_t sz = 3) {
  drawBoxFrame(x, y, w, h, accCol());
  tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(sz); tft.setCursor(x + 6, y + 12); tft.print(txt);
}

void drawPaintBar() {
  for (uint8_t i = 0; i < 7; i++) btn(i * 34, 286, 32, 32, col16(PAINT_COLS, i), i == 0 ? "X" : "", 1, paintColor == i ? 0xFFE0 : 0xFFFF);
}

void drawMsgRow(uint8_t i) {
  uint16_t fc = i == msgIdx ? accCol() : 0x2124; int y = 48 + i * 62;
  tft.fillRect(12, y, 216, 52, fc); tft.drawRect(12, y, 216, 52, accCol());
  tft.setTextColor(0xFFFF, fc); tft.setTextSize(2); tft.setCursor(20, y + 8); tft.print((const __FlashStringHelper *)M_FROM[i]);
  tft.setTextSize(1); tft.setCursor(20, y + 32); tft.print((const __FlashStringHelper *)M_TEXT[i]);
}

void drawScreen() {
  uint16_t bgCol = (curApp == LOCK || curApp == HOME) ? wallCol() : 0x0000;
  tft.fillRect(0, 32, 240, 288, bgCol);
  if ((curApp == LOCK || curApp == HOME) && wallCustom) {
    drawPatternRect(0, 32, 240, 288, bgCol, wallPat, col16(ACCS, wallAccIdx & 3), 24);
    if (wallAdv) drawPaintOverlay(0, 32, 8, 8);
  }

  if (curApp == LOCK) { drawBar("LOCK", false); drawPinBox("PIN", pinLen, 0x07FF); drawKeypad(108, "OK", 0x03E0); }
  else if (curApp == HOME) {
    drawBar(homePage ? "2/2" : "1/2", false);
    if (homePage == 0) {
      char lbl[6];
      for (uint8_t i = 0; i < 8; i++) { strcpy_P(lbl, APP_LBL[i]); btn(18 + (i % 2) * 108, 40 + (i / 2) * 60, 96, 50, col16(APP_COL, i), lbl, 2, accCol()); }
      btn(18, 284, 204, 30, 0x528A, "PAINT >", 2, 0xFFE0);
    } else {
      btn(18, 56, 204, 96, 0x041F, "PAINT", 3, 0xFFE0);
      tft.fillRect(44, 166, 152, 60, col16(PAINT_COLS, paintColor)); tft.drawRect(44, 166, 152, 60, accCol());
      btn(18, 242, 98, 34, 0x7800, "CLR", 2); btn(124, 242, 98, 34, 0x528A, "< 1/2", 2, accCol());
    }
  } else if (curApp == PHONE) { drawBar("PHONE", true); drawBoxText(16, 44, 208, 46, dialLen ? dialBuf : "DIAL"); drawKeypad(108, inCall ? "END" : "CALL", inCall ? 0xD000 : 0x03E0); }
  else if (curApp == CONT) {
    drawBar("CONT", true);
    if (contEdit) drawContEditUi();
    else for (uint8_t i = 0; i < 3; i++) {
      int y = 48 + i * 68;
      tft.fillRect(12, y, 216, 52, 0x2124); tft.drawRect(12, y, 216, 52, accCol());
      tft.setTextColor(0xFFFF, 0x2124); tft.setTextSize(2); tft.setCursor(20, y + 8); tft.print(cNames[i]);
      tft.setTextSize(1); tft.setCursor(20, y + 32); tft.print(cNums[i]);
      btn(132, y + 10, 44, 32, 0x528A, "EDT", 1); btn(180, y + 10, 44, 32, 0x03E0, "CALL", 1);
    }
  } else if (curApp == PAINT) { drawBar("PAINT", true); drawPaintOverlay(0, 32, 8, 7); drawPaintBar(); }
  else if (curApp == MSG) { drawBar("MSG", true); for (uint8_t i = 0; i < 3; i++) drawMsgRow(i); }
  else if (curApp == CALC) {
    drawBar("CALC", true); drawBoxText(12, 42, 216, 44, cDisp); char l[2] = {0, 0};
    for (uint8_t i = 0; i < 16; i++) { l[0] = pgm_read_byte(&CALC_K[i]); btn(8 + (i % 4) * 57, 96 + (i / 4) * 54, 54, 48, ((i % 4) == 3 || i == 14) ? accCol() : (i == 12 ? 0x7800 : 0x2124), l, 2); }
  } else if (curApp == TIMER) redrawTimer();
  else if (curApp == NOTE) {
    drawBar("NOTE", true); drawNoteBox(); drawQwertyRows(214, 26, 24);
    btn(4, 294, 38, 24, qwShift && !qwSym ? accCol() : 0x528A, "Aa", 1);
    btn(45, 294, 38, 24, qwSym ? accCol() : 0x528A, "SYM", 1);
    btn(86, 294, 46, 24, 0x528A, "SPC", 1); btn(135, 294, 46, 24, 0x7800, "DEL", 1); btn(184, 294, 52, 24, 0x03E0, "SAVE", 1);
  } else if (curApp == TASK) {
    drawBar("TASK", true); const char *TL[3] = { "PERF", "BAL", "SAVE" };
    for (uint8_t i = 0; i < 3; i++) btn(16, 48 + i * 54, 208, 44, pwrMode == i ? accCol() : 0x2124, TL[i], 2);
    char sl[12] = "SIG: 0/4"; sl[5] = '0' + sigBars; btn(16, 214, 208, 40, 0x041F, sl, 2, accCol());
    char gl[10] = "NET: 5G"; strcpy_P(gl + 5, GEN_LBL[netGen & 3]); btn(16, 262, 100, 40, 0x2124, gl, 2, accCol());
    btn(124, 262, 100, 40, volteOn ? 0x03E0 : 0x528A, volteOn ? "V ON" : "V OFF", 2);
  } else if (curApp == SET) {
    if (setSub == SUB_MAIN) {
      drawBar("SET", true);
      const char *SL[5] = { "WALL", "ADV WALL", "PIN", "", "CLOCK" };
      const uint16_t SC[5] = { 0x041F, 0x2124, 0x781F, 0x03E0, 0x528A };
      for (uint8_t i = 0; i < 5; i++) btn(16, 44 + i * 52, 208, 44, SC[i], i == 3 ? (use12h ? "12H" : "24H") : SL[i], 2, i == 1 || i == 4 ? 0xFFE0 : accCol());
    } else if (setSub == SUB_WALLS) {
      drawBar("WALLS", true);
      for (uint8_t i = 0; i < 4; i++) btn(16, 48 + i * 54, 208, 44, col16(WALLS, i), "WALL", 2, (!wallCustom && wallIdx == i) ? 0xFFE0 : 0xFFFF);
      btn(16, 268, 208, 40, accCol(), "ACCENT", 2);
    } else if (setSub == SUB_PIN) { drawBar("PIN", true); drawPinBox("NEW PIN", newPinLen, 0x07FF); drawKeypad(108, "SAVE", 0x03E0); }
    else if (setSub == SUB_CLK) {
      drawBar("CLOCK", true);
      uint8_t dh = clkDigits[0] * 10 + clkDigits[1], dispH = use12h ? ((dh % 12) ? (dh % 12) : 12) : dh;
      drawBoxFrame(16, 44, 208, 48, accCol());
      tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(3); tft.setCursor(22, 56);
      if (dispH < 10) tft.print('0'); tft.print(dispH); tft.print(':'); tft.print(clkDigits[2]); tft.print(clkDigits[3]);
      drawKeypad(104, "OK", 0x03E0); btn(16, 262, 208, 44, 0x528A, (dh >= 12) ? "PM" : "AM", 2, 0xFFE0);
    } else if (setSub == SUB_MAKE_WALL) { drawBar("ADV WALL", true); drawMakeWallUi(); }
  }
  restoreLcdBus();
}

void setApp(Screen s) { curApp = s; setSub = SUB_MAIN; contEdit = tEdit = false; pLastX = -1; if (s == HOME) homePage = 0; touchArmed = false; releaseCount = 0; ignoreUntil = millis() + 350; drawScreen(); }
void openClockEditor() { clkDigits[0] = hr / 10; clkDigits[1] = hr % 10; clkDigits[2] = mn / 10; clkDigits[3] = mn % 10; clkLen = 0; setApp(SET); setSub = SUB_CLK; drawScreen(); }

int keypadHit(int px, int py, int y0) {
  for (uint8_t i = 0; i < 12; i++) if (inBox(px, py, 10 + (i % 3) * 75, y0 + (i / 3) * 48, 70, 42)) return i;
  return -1;
}

int qwHit(int px, int py, int y0, int stepY, int h) {
  if (py < y0 || py >= y0 + 3 * stepY) return -1;
  uint8_t r = (py - y0) / stepY; if (r >= 3 || (py - y0) % stepY > h) return -1;
  const char (*rows)[11] = qwSym ? SYM_ROW : QW_ROW;
  uint8_t n = strlen_P(rows[r]); int kw = 240 / n, c = px / kw;
  return (c >= 0 && c < n) ? pgm_read_byte(&rows[r][c]) : -1;
}

void onTouch(int px, int py) {
  unsigned long now = millis();
  if (screenOff) { if (batPct == 0) batPct = 1; setScreenOff(false); drawScreen(); return; }
  if (curApp != LOCK && inBox(px, py, 104, 4, 66, 24)) { openClockEditor(); return; }

  if (curApp == LOCK) {
    int k = keypadHit(px, py, 108); if (k < 0) return;
    if (k == 9) { pinLen = 0; drawPinBox("CLR", 0, 0x07FF); }
    else if (k == 11) { pinBuf[pinLen] = '\0'; if (pinLen == 4 && !strcmp(pinBuf, pinCode)) { pinLen = 0; setApp(HOME); return; } pinLen = 0; drawPinBox("ERR", 0, 0xF800); }
    else if (pinLen < 4) { pinBuf[pinLen++] = k == 10 ? '0' : ('1' + k); drawPinBox("PIN", pinLen, 0x07FF); }
  } else if (curApp != HOME && inBox(px, py, 4, 4, 32, 24)) {
    if (curApp == NOTE && noteDirty) saveNote();
    if (curApp == PAINT) savePaint();
    if (curApp == CONT && contEdit) { contEdit = false; drawScreen(); return; }
    if (curApp == SET && setSub != SUB_MAIN) { setSub = SUB_MAIN; drawScreen(); } else setApp(HOME);
    return;
  } else if (curApp == HOME) {
    if (homePage == 0) {
      for (uint8_t i = 0; i < 8; i++) if (inBox(px, py, 18 + (i % 2) * 108, 40 + (i / 2) * 60, 96, 50)) { setApp((Screen)(i + 2)); return; }
      if (inBox(px, py, 18, 284, 204, 30)) { homePage = 1; drawScreen(); }
    } else {
      if (inBox(px, py, 18, 56, 204, 96)) { setApp(PAINT); return; }
      if (inBox(px, py, 18, 242, 98, 34)) { clearPaint(); savePaint(); drawScreen(); }
      else if (inBox(px, py, 124, 242, 98, 34)) { homePage = 0; drawScreen(); }
    }
  } else if (curApp == PHONE) {
    int k = keypadHit(px, py, 108); if (k < 0) return;
    if (k == 9) { dialLen = inCall = 0; }
    else if (k == 11) inCall = (!inCall && dialLen > 0);
    else if (!inCall && dialLen < 12) { dialBuf[dialLen++] = k == 10 ? '0' : ('1' + k); dialBuf[dialLen] = '\0'; }
    drawBoxText(16, 44, 208, 46, dialLen ? dialBuf : "DIAL");
    drawKeypad(108, inCall ? "END" : "CALL", inCall ? 0xD000 : 0x03E0);
  } else if (curApp == CONT) {
    if (contEdit) {
      if (inBox(px, py, 12, 122, 68, 28)) { contEditNum = false; cNames[contIdx][0] = '\0'; }
      else if (inBox(px, py, 86, 122, 68, 28)) contEditNum = true;
      else if (inBox(px, py, 160, 122, 68, 28)) { saveContacts(); contEdit = false; drawScreen(); return; }
      else if (contEditNum) {
        int k = miniNumHit(px, py, 164); if (k < 0) return;
        char *num = cNums[contIdx]; uint8_t len = strlen(num);
        if (k == 9) num[0] = '\0';
        else if (k == 10) { if (len < 12) { num[len] = '0'; num[len + 1] = '\0'; } }
        else if (k == 11) { if (len) num[len - 1] = '\0'; }
        else if (len < 12) { num[len] = '1' + k; num[len + 1] = '\0'; }
      } else {
        char *nm = cNames[contIdx]; uint8_t len = strlen(nm);
        if (inBox(px, py, 6, 268, 54, 36)) { qwSym = false; qwShift = !qwShift; }
        else if (inBox(px, py, 64, 268, 54, 36)) qwSym = !qwSym;
        else if (inBox(px, py, 122, 268, 56, 36)) nm[0] = '\0';
        else if (inBox(px, py, 182, 268, 52, 36) && len) nm[len - 1] = '\0';
        else appendChar(nm, len, 8, qwHit(px, py, 168, 30, 26));
      }
      drawContEditUi();
    } else for (uint8_t i = 0; i < 3; i++) {
      if (inBox(px, py, 132, 58 + i * 68, 44, 32)) { contIdx = i; contEditNum = false; contEdit = true; drawScreen(); return; }
      if (inBox(px, py, 180, 58 + i * 68, 44, 32)) { strcpy(dialBuf, cNums[i]); dialLen = strlen(dialBuf); inCall = true; setApp(PHONE); return; }
    }
  } else if (curApp == PAINT) {
    if (py >= 286) { uint8_t i = px / 34; if (i < 7) { paintColor = i; pLastX = -1; drawPaintBar(); } }
    else if (py >= 32) {
      uint8_t cx = px / 8, cy = (py - 32) / 7;
      setPaintCell(cx, cy, paintColor);
      tft.fillRect(cx * 8, 32 + cy * 7, 8, 7, paintColor ? col16(PAINT_COLS, paintColor) : 0x0000);
    }
  } else if (curApp == MSG) {
    for (uint8_t i = 0; i < 3; i++) if (inBox(px, py, 12, 48 + i * 62, 216, 52)) { msgIdx = i; drawScreen(); return; }
  } else if (curApp == CALC) {
    for (uint8_t i = 0; i < 16; i++) if (inBox(px, py, 8 + (i % 4) * 57, 96 + (i / 4) * 54, 54, 48)) {
      char k = pgm_read_byte(&CALC_K[i]);
      if (k == 'C') { cA = cB = cOp = cSec = 0; strcpy(cDisp, "0"); }
      else if (k >= '0' && k <= '9') { long &v = cSec ? cB : cA; v = v * 10 + (k - '0'); ltoa(v, cDisp, 10); }
      else if (k == '=') {
        long r = cA;
        if (cOp == '+') r = cA + cB; else if (cOp == '-') r = cA - cB; else if (cOp == '*') r = cA * cB; else if (cOp == '/' && cB) r = cA / cB;
        cA = r; cB = cOp = cSec = 0; ltoa(r, cDisp, 10);
      } else { cOp = k; cSec = true; }
      drawBoxText(12, 42, 216, 44, cDisp); break;
    }
  } else if (curApp == TIMER) {
    if (inBox(px, py, 154, 46, 68, 44)) { if (tTimeUp) { tTimeUp = tRun = tEdit = false; tRemainMs = tTargetMs; } else if (tRun) { tRemainMs = timerMsNow(now); tRun = false; } else { tRun = tEdit = tTimeUp = false; tRemainMs = tTargetMs; } redrawTimer(); }
    else if (inBox(px, py, 10, 38, 142, 62)) { tRun = tTimeUp = false; tEdit = true; tEditCount = 0; memset(tEditDigits, 0, 4); drawTimerTop(); }
    else {
      int k = keypadHit(px, py, 108); if (k < 0) { restoreLcdBus(); return; }
      if (k == 9) { tRun = tTimeUp = false; tEdit = true; tEditCount = 0; memset(tEditDigits, 0, 4); tRemainMs = tTargetMs = 0; }
      else if (k == 11) { if (tEdit) { tRemainMs = tTargetMs = editDigitsToMs(); tEdit = false; } if (!tRemainMs) tRemainMs = tTargetMs = 60000UL; tTimeUp = false; tRun = !tRun; if (tRun) tEndMs = now + tRemainMs; else tRemainMs = timerMsNow(now); }
      else { uint8_t d = k == 10 ? 0 : (k + 1); if (!tEdit) { tRun = tTimeUp = false; tEdit = true; tEditCount = 0; memset(tEditDigits, 0, 4); } if (tEditCount < 4) { for (uint8_t j = 0; j < 3; j++) tEditDigits[j] = tEditDigits[j + 1]; tEditDigits[3] = d; tEditCount++; } }
      redrawTimer();
    }
  } else if (curApp == NOTE) {
    if (inBox(px, py, 4, 294, 38, 24)) { qwSym = false; qwShift = !qwShift; drawScreen(); return; }
    else if (inBox(px, py, 45, 294, 38, 24)) { qwSym = !qwSym; drawScreen(); return; }
    else if (inBox(px, py, 86, 294, 46, 24) && noteLen < NOTE_MAX) { noteBuf[noteLen++] = ' '; noteBuf[noteLen] = '\0'; noteDirty = true; }
    else if (inBox(px, py, 135, 294, 46, 24) && noteLen) { noteBuf[--noteLen] = '\0'; noteDirty = true; }
    else if (inBox(px, py, 184, 294, 52, 24)) saveNote();
    else { uint8_t prev = noteLen; appendChar(noteBuf, noteLen, NOTE_MAX, qwHit(px, py, 214, 26, 24)); if (noteLen != prev) noteDirty = true; }
    drawNoteBox();
  } else if (curApp == TASK) {
    for (uint8_t i = 0; i < 3; i++) if (inBox(px, py, 16, 48 + i * 54, 208, 44)) { pwrMode = i; drawScreen(); return; }
    if (inBox(px, py, 16, 214, 208, 40)) { sigBars = (sigBars + 1) % 5; saveNet(); }
    else if (inBox(px, py, 16, 262, 100, 40)) { netGen = (netGen + 1) & 3; saveNet(); }
    else if (inBox(px, py, 124, 262, 100, 40)) { volteOn = !volteOn; saveNet(); }
    drawScreen();
  } else if (curApp == SET) {
    if (setSub == SUB_MAIN) {
      if (inBox(px, py, 16, 44, 208, 44)) setSub = SUB_WALLS;
      else if (inBox(px, py, 16, 96, 208, 44)) setSub = SUB_MAKE_WALL;
      else if (inBox(px, py, 16, 148, 208, 44)) { setSub = SUB_PIN; newPinLen = 0; }
      else if (inBox(px, py, 16, 200, 208, 44)) { use12h = !use12h; eeUp(EE_12H, use12h); }
      else if (inBox(px, py, 16, 252, 208, 44)) { openClockEditor(); return; }
      drawScreen();
    } else if (setSub == SUB_WALLS) {
      for (uint8_t i = 0; i < 4; i++) if (inBox(px, py, 16, 48 + i * 54, 208, 44)) { wallIdx = i; wallCustom = false; saveWall(); drawScreen(); return; }
      if (inBox(px, py, 16, 268, 208, 40)) { accIdx = (accIdx + 1) & 3; saveWall(); drawScreen(); }
    } else if (setSub == SUB_MAKE_WALL) {
      if (inBox(px, py, 16, 158, 100, 40)) { wallBaseIdx = (wallBaseIdx + 1) % 6; wallCustom = true; saveCustomWall(); }
      else if (inBox(px, py, 124, 158, 100, 40)) { wallPat = (wallPat + 1) & 3; wallCustom = true; saveCustomWall(); }
      else if (inBox(px, py, 16, 206, 100, 40)) { wallAccIdx = (wallAccIdx + 1) & 3; accIdx = wallAccIdx; wallCustom = true; saveCustomWall(); saveWall(); drawBar("ADV WALL", true); }
      else if (inBox(px, py, 124, 206, 100, 40)) { wallAdv = !wallAdv; wallCustom = true; saveCustomWall(); }
      else if (inBox(px, py, 16, 254, 100, 44)) { clearPaint(); savePaint(); }
      else if (inBox(px, py, 124, 254, 100, 44)) { wallCustom = true; saveCustomWall(); savePaint(); }
      drawMakeWallUi();
    } else if (setSub == SUB_PIN) {
      int k = keypadHit(px, py, 108); if (k < 0) return;
      if (k == 9) { newPinLen = 0; drawPinBox("CLR", 0, 0x07FF); }
      else if (k == 11) { if (newPinLen == 4) { newPinBuf[4] = '\0'; strcpy(pinCode, newPinBuf); savePin(); newPinLen = 0; drawPinBox("SAVED", 0, 0x07E0); } else drawPinBox("ERR", 0, 0xF800); }
      else if (newPinLen < 4) { newPinBuf[newPinLen++] = k == 10 ? '0' : ('1' + k); drawPinBox("PIN", newPinLen, 0x07FF); }
    } else if (setSub == SUB_CLK) {
      if (inBox(px, py, 16, 262, 208, 44)) { uint8_t dh = clkDigits[0] * 10 + clkDigits[1]; dh = dh >= 12 ? dh - 12 : dh + 12; clkDigits[0] = dh / 10; clkDigits[1] = dh % 10; drawScreen(); return; }
      int k = keypadHit(px, py, 104); if (k < 0) return;
      if (k == 9) { clkLen = 0; memset(clkDigits, 0, 4); drawBoxText(16, 44, 208, 48, "CLR"); }
      else if (k == 11) { uint8_t nh = clkDigits[0] * 10 + clkDigits[1], nm = clkDigits[2] * 10 + clkDigits[3]; if (nh < 24 && nm < 60) { hr = nh; mn = nm; lastMin = mn; lastClk = now; saveClk(); drawClock(); drawBoxText(16, 44, 208, 48, "SAVED"); } else drawBoxText(16, 44, 208, 48, "ERR"); }
      else { uint8_t d = k == 10 ? 0 : (k + 1); if (!clkLen) memset(clkDigits, 0, 4); for (uint8_t j = 0; j < 3; j++) clkDigits[j] = clkDigits[j + 1]; clkDigits[3] = d; if (clkLen < 4) clkLen++; drawScreen(); }
    }
  }
  restoreLcdBus();
}

void handleSerial() {
  if (!Serial.available()) return;
  char cmd[16]; uint8_t n = Serial.readBytesUntil('\n', cmd, 15); cmd[n] = '\0';
  if (n && cmd[n - 1] == '\r') cmd[n - 1] = '\0';
  bool netChg = false, batChg = false;
  if (!strncmp(cmd, "SIG=", 4) && cmd[4] >= '0' && cmd[4] <= '4') { sigBars = cmd[4] - '0'; saveNet(); netChg = true; }
  else if (!strncmp(cmd, "GEN=", 4)) { for (uint8_t i = 0; i < 4; i++) { char g[3]; strcpy_P(g, GEN_LBL[i]); if (!strcmp(cmd + 4, g)) { netGen = i; saveNet(); netChg = true; } } }
  else if (!strcmp(cmd, "VOLTE=ON")) { volteOn = true; saveNet(); netChg = true; }
  else if (!strcmp(cmd, "VOLTE=OFF")) { volteOn = false; saveNet(); netChg = true; }
  else if (!strncmp(cmd, "BAT=", 4)) {
    int v = atoi(cmd + 4);
    if (v >= 0 && v <= 100) {
      batPct = v; batChg = true;
      if (batPct == 0) setScreenOff(true);
      else if (screenOff) { setScreenOff(false); drawScreen(); }
    }
  }
  if (!screenOff && (netChg || batChg)) {
    if (netChg) drawSignalMeter(curApp == HOME ? 4 : 39, 5, barBg());
    if (batChg) drawBattery(173, 5, barBg());
    restoreLcdBus();
  }
}

void setup() {
  Serial.begin(115200);
  loadPrefs(); loadEditFromMs(tTargetMs);
  tft.reset(); tft.begin(TFT_ID); tft.setRotation(0);
  drawBootScreen();
  lastMin = mn; lastFpsMs = lastDrain = millis(); drawScreen();
}

void loop() {
  unsigned long now = millis(); fpsFrames++; handleSerial();
  bool batDirty = false;
  unsigned long drainMs = pwrMode == 0 ? 15000UL : (pwrMode == 2 ? 120000UL : 45000UL);
  if (now - lastDrain >= drainMs) { lastDrain = now; if (batPct > 0) { batPct--; batDirty = true; if (batPct == 0) setScreenOff(true); } }
  if (now - lastFpsMs >= 1000UL) { fpsVal = fpsFrames; fpsFrames = 0; lastFpsMs = now; batDirty = true; }
  if (!screenOff && batDirty && curApp != LOCK) { drawBattery(173, 5, barBg()); restoreLcdBus(); }
  if (!screenOff && now - lastClk >= 60000UL) { lastClk = now; if (++mn >= 60) { mn = 0; hr = (hr + 1) % 24; } if (mn != lastMin) { lastMin = mn; drawClock(); restoreLcdBus(); } }
  if (tRun) {
    unsigned long remMs = timerMsNow(now);
    if (!remMs) { tRemainMs = tRun = 0; tTimeUp = true; if (!screenOff) { drawBar("TIMER", true); if (curApp == TIMER) drawScreen(); restoreLcdBus(); } }
    else { unsigned long sec = (remMs + 999UL) / 1000UL; if (sec != tLastDispSec) { tLastDispSec = sec; if (!screenOff && curApp == TIMER && !tEdit) { drawTimerTop(); restoreLcdBus(); } } }
  }
  if (now - lastPoll >= (pwrMode == 0 ? 10 : (pwrMode == 2 ? 60 : 35))) {
    lastPoll = now; TSPoint p = ts.getPoint(); restoreLcdBus();
    if (!(p.z > MIN_P && p.z < MAX_P)) {
      pLastX = -1;
      if (releaseCount < 2) releaseCount++;
      if (releaseCount >= 2) touchArmed = true;
    } else {
      releaseCount = 0;
      int px = map(p.x, TS_LEFT, TS_RT, 0, 240), py = map(p.y, TS_TOP, TS_BOT, 0, 320);
      if (!screenOff && curApp == PAINT && py >= 32 && py < 286 && now >= ignoreUntil) {
        int tx = px / 8, ty = (py - 32) / 7, x = pLastX < 0 ? tx : pLastX, y = pLastY < 0 ? ty : pLastY;
        uint16_t col = paintColor ? col16(PAINT_COLS, paintColor) : 0x0000;
        while (x != tx || y != ty) {
          if ((uint8_t)x < PW && (uint8_t)y < PH && getPaintCell(x, y) != paintColor) { setPaintCell(x, y, paintColor); tft.fillRect(x * 8, 32 + y * 7, 8, 7, col); }
          if (x != tx) x += x < tx ? 1 : -1;
          if (y != ty) y += y < ty ? 1 : -1;
        }
        pLastX = tx; pLastY = ty; restoreLcdBus();
      } else if (touchArmed && now >= ignoreUntil && now - lastTouch >= 280) {
        touchArmed = false; lastTouch = now; onTouch(px, py);
      }
    }
  }
}
