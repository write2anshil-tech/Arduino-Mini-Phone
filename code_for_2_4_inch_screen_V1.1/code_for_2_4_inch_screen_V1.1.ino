// ARDUINO UNO R3 + 2.4" TFT TOUCH SHIELD (3 WRONG TRIES -> 60s LOCK -> PERMA LOCK UNTIL RESET)
#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>
#include <TouchScreen.h>
#include <EEPROM.h>
#include <avr/pgmspace.h>

#define TFT_ID 0x9341

MCUFRIEND_kbv tft;
constexpr int XP = 7, XM = A1, YP = A2, YM = 6;
TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int TS_LEFT = 906, TS_RT = 201, TS_TOP = 938, TS_BOT = 208;
constexpr int MIN_P = 80, MAX_P = 980;

constexpr int EE_MAGIC = 0, EE_PIN = 1, EE_12H = 5, EE_WALL = 6, EE_NOTE = 7, EE_NET = 108, EE_CLK = 109, EE_CONT = 124, EE_ADV = 192, EE_DATE = 195;
constexpr uint8_t NOTE_MAX = 96, MAGIC_V = 0x64, ADV_MAGIC = 0x5A;

enum Screen : uint8_t { LOCK, HOME, PHONE, MSG, CALC, TIMER, SET, NOTE, TASK, PAINT };
enum SetSub : uint8_t { SUB_MAIN, SUB_WALLS, SUB_PIN, SUB_CLK, SUB_DATE };

Screen curApp = LOCK;
SetSub setSub = SUB_MAIN;
uint8_t advWall = 1;

char pinCode[5] = "1234", pinBuf[5];
uint8_t pinLen = 0, pinFails = 0;

// 0: normal, 1: 60s lockdown, 2: permanent lock until hardware RESET
uint8_t lockStage = 0;
unsigned long lockEndMs = 0, lastLockSec = 999999UL;

char cNames[3][9] = { "MOM", "DAD", "HELP" };
char cNums[3][10]  = { "987654321", "987654322", "112" };
bool contEdit = false, contEditNum = false, phoneContView = false;
uint8_t contIdx = 0;

bool use12h = false, qwShift = true, noteDirty = false, inCall = false, cSec = false;
bool touchArmed = true, volteOn = true, screenOff = false, paintErase = false;
uint8_t releaseCount = 0, hr = 15, mn = 13, batPct = 100, lastDrawnBat = 255, dtDay = 31, dtMonth = 12;
uint16_t dtYear = 2026;
uint8_t wallIdx = 0, accIdx = 0, pwrMode = 1, msgIdx = 0, sigBars = 3, netGen = 3, paintColIdx = 0, symPage = 0;
unsigned long lastClk = 0, lastPoll = 0, lastBat = 0, ignoreUntil = 0, lastTimerSec = 999999UL;

char noteBuf[NOTE_MAX + 1], dialBuf[10];
uint8_t noteLen = 0, dialLen = 0;
long cA = 0, cB = 0;
char cOp = 0;

bool tRun = false, tTimeUp = false, tEdit = false;
uint8_t tEditDigits[4] = {0, 1, 0, 0}, tEditCount = 0;
unsigned long tRemainMs = 60000UL, tTargetMs = 60000UL, tEndMs = 0;

static const uint16_t WALLS[4] PROGMEM = { 0x084A, 0x7800, 0x0320, 0x10A2 };
static const uint16_t ACCS[4] PROGMEM  = { 0x07FF, 0xFFE0, 0xFD20, 0x07E0 };
static const uint16_t COLS[4] PROGMEM  = { 0xFFFF, 0xF800, 0x07E0, 0xFFE0 };
static const char GEN_LBL[4][3] PROGMEM = { "2G", "3G", "4G", "5G" };
static const char APP_LBL[8][6] PROGMEM = { "PHONE", "MSG", "CALC", "TIMER", "SET", "NOTE", "TASK", "PAINT" };
static const uint16_t APP_COL[8] PROGMEM = { 0x03E0, 0xFD20, 0x781F, 0x07FF, 0xF810, 0xFFE0, 0x07E0, 0xF800 };
static const char M_FROM[3][5] PROGMEM = { "MOM", "BANK", "HOME" };
static const char M_TEXT[3][13] PROGMEM = { "Call free!", "OTP:482910", "Dinner 8PM" };
static const char QW_ROW[3][11] PROGMEM = { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM" };
static const char SYM_ROW[3][11] PROGMEM = { "!@#$%^&*()", "[]{}<>/?\\|", "~`_-+=:;,." };
static const char CALC_K[17] PROGMEM = "789/456*123-C0=+";
static const char SET_L[5][6] PROGMEM = { "WALL", "PIN", "12/24", "CLOCK", "DATE" };

uint16_t p16(const uint16_t *t, uint8_t i) { return pgm_read_word(t + i); }
uint16_t accCol() { return p16(ACCS, accIdx & 3); }
bool hit(int px, int py, int x, int y, int w, int h) { return (unsigned)(px - x) <= (unsigned)w && (unsigned)(py - y) <= (unsigned)h; }
void lcdBus() { pinMode(XM, OUTPUT); pinMode(YP, OUTPUT); digitalWrite(XM, HIGH); digitalWrite(YP, HIGH); }
void eeSave(int a, uint8_t v) { EEPROM.update(a, v); EEPROM.update(EE_MAGIC, MAGIC_V); }

void txt(int x, int y, uint8_t s, uint16_t fg, uint16_t bg, const char *str) {
  tft.setTextColor(fg, bg); tft.setTextSize(s); tft.setCursor(x, y); tft.print(str);
}
void p2(uint8_t v) { if (v < 10) tft.print('0'); tft.print(v); }
void frame(int x, int y, int w, int h, uint16_t f, uint16_t b) { tft.fillRect(x, y, w, h, f); tft.drawRect(x, y, w, h, b); }
void btn(int x, int y, int w, int h, uint16_t f, const char *l, uint8_t s, uint16_t b = 0xFFFF) {
  frame(x, y, w, h, f, b);
  txt(x + (w - (int)strlen(l) * 6 * s) / 2, y + (h - 8 * s) / 2, s, 0xFFFF, f, l);
}
void wbtn(int y, int h, uint16_t f, const char *l, uint16_t b = 0xFFFF) { btn(16, y, 208, h, f, l, 2, b); }
void rbtn(int x, int y, int w, int h, uint16_t f, const char *l) { btn(x, y, w, h, f, l, 1); }

void kpXY(uint8_t i, int y0, int &x, int &y) { x = 10 + (i % 3) * 75; y = y0 + (i / 3) * 48; }
int kpHit(int px, int py, int y0) {
  for (uint8_t i = 0; i < 12; i++) { int x, y; kpXY(i, y0, x, y); if (hit(px, py, x, y, 70, 42)) return i; }
  return -1;
}
void pushCh(char *s, uint8_t cap, char c) { uint8_t n = strlen(s); if (n < cap) { s[n] = c; s[n + 1] = '\0'; } }

uint8_t autoSigBars() {
  uint8_t b = (netGen & 3) + 1;
  if (pwrMode == 2 && b > 1) b--;
  if (pwrMode == 0 && b < 4) b++;
  return b;
}

void eeBlock(int a, uint8_t *p, uint8_t n, bool wr) {
  for (uint8_t i = 0; i < n; i++) { if (wr) EEPROM.update(a + i, p[i]); else p[i] = EEPROM.read(a + i); }
}
void eeContacts(bool wr) {
  int a = EE_CONT;
  for (uint8_t i = 0; i < 3; i++) {
    eeBlock(a, (uint8_t *)cNames[i], 9, wr); a += 9;
    eeBlock(a, (uint8_t *)cNums[i], 10, wr); a += 10;
    if (!wr) cNames[i][8] = cNums[i][9] = '\0';
  }
  if (wr) EEPROM.update(EE_MAGIC, MAGIC_V);
}
void saveNet()  { eeSave(EE_NET, ((sigBars & 7) << 3) | ((netGen & 3) << 1) | (volteOn ? 1 : 0)); }
void saveWall() { eeSave(EE_WALL, ((wallIdx & 3) << 2) | (accIdx & 3)); }
void saveNote() { eeBlock(EE_NOTE, (uint8_t *)noteBuf, NOTE_MAX, true); eeSave(EE_MAGIC, MAGIC_V); noteDirty = false; }
void saveDate() {
  EEPROM.update(EE_DATE, dtDay); EEPROM.update(EE_DATE + 1, dtMonth);
  EEPROM.update(EE_DATE + 2, (uint8_t)(dtYear - 2000)); eeSave(EE_DATE + 3, 1);
}

void loadPrefs() {
  if (EEPROM.read(EE_MAGIC) != MAGIC_V) return;
  char t[5]; eeBlock(EE_PIN, (uint8_t *)t, 4, false); t[4] = '\0';
  if (t[0] >= '0' && t[3] >= '0') strcpy(pinCode, t);
  uint8_t v = EEPROM.read(EE_12H); if (v <= 1) use12h = v;
  v = EEPROM.read(EE_WALL); if (v != 0xFF) { wallIdx = (v >> 2) & 3; accIdx = v & 3; }
  if (EEPROM.read(EE_ADV) == ADV_MAGIC) advWall = EEPROM.read(EE_ADV + 1) % 3;
  v = EEPROM.read(EE_NET); if (v != 0xFF) { netGen = (v >> 1) & 3; volteOn = v & 1; }
  sigBars = autoSigBars();
  uint8_t eh = EEPROM.read(EE_CLK + 1), em = EEPROM.read(EE_CLK + 2);
  if (eh < 24 && em < 60) { hr = eh; mn = em; }
  if (EEPROM.read(EE_DATE + 3) == 1) {
    uint8_t d = EEPROM.read(EE_DATE), m = EEPROM.read(EE_DATE + 1);
    if (d >= 1 && d <= 31 && m >= 1 && m <= 12) { dtDay = d; dtMonth = m; dtYear = 2000U + EEPROM.read(EE_DATE + 2); }
  }
  eeBlock(EE_NOTE, (uint8_t *)noteBuf, NOTE_MAX, false); noteBuf[NOTE_MAX] = '\0'; noteLen = strlen(noteBuf);
  eeContacts(false);
}

unsigned long timerNow(unsigned long now) { return !tRun ? tRemainMs : ((long)(tEndMs - now) > 0 ? (tEndMs - now) : 0UL); }
uint16_t barBg() { return (lockStage == 2 || tTimeUp || batPct <= 5) ? 0x7800 : 0x10A2; }

void drawClock() {
  uint16_t bg = barBg();
  tft.fillRect(84, 4, 96, 24, bg);
  uint8_t h = use12h ? ((hr % 12) ? (hr % 12) : 12) : hr;
  tft.setTextColor(0xFFFF, bg); tft.setTextSize(2); tft.setCursor(86, 6);
  p2(h); tft.print(':'); p2(mn);
  if (use12h) { tft.setTextSize(1); tft.setCursor(146, 12); tft.print(hr >= 12 ? 'P' : 'A'); }
  tft.setTextColor(0xBDF7, bg); tft.setTextSize(1); tft.setCursor(86, 23);
  p2(dtDay); tft.print('-'); p2(dtMonth); tft.print('-'); p2(dtYear % 100);
}

void drawBar(const char *title, bool back) {
  uint16_t bg = barBg();
  int sx = back ? 36 : 4;
  tft.fillRect(0, 0, 240, 32, bg); tft.drawFastHLine(0, 31, 240, accCol());
  if (back) btn(4, 4, 30, 24, 0x528A, "<", 2, accCol());
  else txt(50, 12, 1, 0xFFFF, bg, lockStage == 2 ? "LOCKED" : (tTimeUp ? "TIMEUP" : title));
  char gl[3]; strcpy_P(gl, GEN_LBL[netGen & 3]);
  for (uint8_t i = 0; i < 4; i++) tft.fillRect(sx + i * 4, 20 - i * 3, 2, 4 + i * 3, i < sigBars ? 0xFFFF : 0x528A);
  txt(sx + 18, 8, 1, 0xFFFF, bg, gl);
  txt(sx + 18, 18, 1, volteOn ? accCol() : 0x7BEF, bg, volteOn ? "V" : "-");
  drawClock();
  uint8_t pct = batPct > 100 ? 100 : batPct;
  lastDrawnBat = pct;
  frame(184, 8, 48, 16, 0x0000, 0xFFFF); tft.fillRect(232, 12, 3, 8, 0xFFFF);
  if (pct) tft.fillRect(186, 10, (pct * 44) / 100, 12, pct <= 20 ? 0x9800 : (pct <= 45 ? 0x8400 : 0x03E0));
  tft.setTextColor(0xFFFF); tft.setTextSize(1); tft.setCursor(196, 13); tft.print(pct); tft.print('%');
}

void drawBox(int x, int y, int w, int h, const char *s, uint8_t sz = 2, uint16_t b = 0) {
  frame(x, y, w, h, 0x0000, b ? b : accCol());
  txt(x + 6, y + 12, sz, 0xFFFF, 0x0000, s);
}
void drawCalcDisp() { drawBox(12, 42, 216, 44, "", 3); tft.setCursor(18, 54); tft.print(cA); }
void drawKeypad(int y0, const char *rLbl, uint16_t rCol) {
  char lbl[2] = {0, 0};
  for (uint8_t i = 0; i < 12; i++) {
    int x, y; kpXY(i, y0, x, y); lbl[0] = '1' + i;
    btn(x, y, 70, 42, i == 9 ? 0x7800 : (i == 11 ? rCol : 0x2124), i < 9 ? lbl : (i == 9 ? "CLR" : (i == 10 ? "0" : rLbl)), i < 11 ? (i == 9 ? 2 : 3) : 2);
  }
}
void drawPin(const char *st, uint8_t len, uint16_t col) {
  drawBox(16, 44, 208, 48, "", 3, col);
  txt(24, 50, 1, col, 0x0000, st);
  char pb[9]; for (uint8_t i = 0; i < 4; i++) { pb[i * 2] = i < len ? '*' : '-'; pb[i * 2 + 1] = ' '; }
  pb[8] = '\0'; txt(66, 64, 3, 0xFFFF, 0x0000, pb);
}

void drawLockBanner() {
  frame(12, 112, 216, 128, 0x3800, 0xF800);
  if (lockStage == 2) { txt(38, 146, 3, 0xFFFF, 0x3800, "PERMA"); return; }
  unsigned long s = ((lockEndMs > millis() ? (lockEndMs - millis()) : 0UL) + 999UL) / 1000UL;
  txt(48, 126, 2, 0xFFE0, 0x3800, "LOCK 60S");
  tft.setTextSize(4); tft.setCursor(52, 162); p2((s / 60UL) % 100UL); tft.print(':'); p2(s % 60UL);
}

const char *kbRowPtr(uint8_t r) { return symPage ? SYM_ROW[r] : QW_ROW[r]; }
void drawQw(int y0, int stepY, int h) {
  char ch[2] = {0, 0};
  for (uint8_t r = 0; r < 3; r++) {
    const char *p = kbRowPtr(r); uint8_t n = strlen_P(p); int kw = 240 / n;
    for (uint8_t c = 0; c < n; c++) {
      char v = pgm_read_byte(p + c);
      ch[0] = (!symPage && !qwShift && v >= 'A' && v <= 'Z') ? (v + 32) : v;
      rbtn(c * kw + 1, y0 + r * stepY, kw - 2, h, 0x2124, ch);
    }
  }
}
char qwHit(int px, int py, int y0, int stepY, int h) {
  if (py < y0 || py >= y0 + 3 * stepY) return 0;
  uint8_t r = (py - y0) / stepY; if (r >= 3 || (py - y0) % stepY > h) return 0;
  const char *p = kbRowPtr(r); uint8_t n = strlen_P(p); int c = px / (240 / n);
  if (c < 0 || c >= (int)n) return 0;
  char v = pgm_read_byte(p + c);
  return (!symPage && !qwShift && v >= 'A' && v <= 'Z') ? (v + 32) : v;
}
void addChar(char *buf, uint8_t &len, uint8_t maxLen, char ch) { if (ch > 0 && len < maxLen) { buf[len++] = ch; buf[len] = '\0'; } }

void drawContEdit(bool full) {
  frame(12, 40, 216, 76, 0x0000, accCol());
  txt(18, 52, 2, contEditNum ? 0x7BEF : 0xFFFF, 0x0000, cNames[contIdx][0] ? cNames[contIdx] : "_");
  txt(18, 84, 2, contEditNum ? 0xFFFF : 0x7BEF, 0x0000, cNums[contIdx]);
  rbtn(12, 122, 68, 28, !contEditNum ? accCol() : 0x2124, "NAME");
  rbtn(86, 122, 68, 28, contEditNum ? accCol() : 0x2124, "NUM");
  rbtn(160, 122, 68, 28, 0x03E0, "OK");
  if (!full) return;
  tft.fillRect(0, 154, 240, 166, 0x0000);
  if (contEditNum) {
    char d[2] = {0, 0};
    for (uint8_t i = 0; i < 9; i++) { d[0] = '1' + i; btn(12 + (i % 3) * 74, 164 + (i / 3) * 34, 68, 30, 0x2124, d, 2); }
    btn(12, 266, 68, 32, 0x7800, "CLR", 2); btn(86, 266, 68, 32, 0x2124, "0", 2); btn(160, 266, 68, 32, 0xD000, "DEL", 2);
  } else {
    drawQw(162, 32, 28);
    rbtn(8, 268, 52, 36, symPage ? accCol() : 0x528A, "SYM");
    rbtn(64, 268, 52, 36, qwShift ? accCol() : 0x528A, "AA");
    btn(120, 268, 56, 36, 0x7800, "CLR", 2); btn(180, 268, 52, 36, 0xD000, "DEL", 2);
  }
}

void drawPhoneScreen() {
  drawBar("PHONE", true); tft.fillRect(0, 32, 240, 288, 0x0000);
  if (contEdit) { drawContEdit(true); return; }
  drawBox(16, 42, 152, 40, dialLen ? dialBuf : "DIAL");
  rbtn(174, 42, 50, 40, phoneContView ? accCol() : 0x528A, phoneContView ? "DIAL" : "LIST");
  if (phoneContView) {
    for (uint8_t i = 0; i < 3; i++) {
      int y = 92 + i * 70; frame(12, y, 216, 58, 0x2124, accCol());
      txt(20, y + 8, 2, 0xFFFF, 0x2124, cNames[i]); txt(20, y + 34, 1, 0xFFFF, 0x2124, cNums[i]);
      rbtn(132, y + 12, 44, 34, 0x528A, "EDT"); rbtn(180, y + 12, 44, 34, 0x03E0, "CALL");
    }
  } else drawKeypad(96, inCall ? "END" : "CALL", inCall ? 0xD000 : 0x03E0);
}

void drawNoteBox() {
  frame(8, 38, 224, 158, 0x0000, accCol());
  int y = 44;
  for (uint8_t i = 0; i < noteLen && y <= 182; y += 10) {
    char line[35]; uint8_t k = 0; while (k < 34 && i < noteLen) line[k++] = noteBuf[i++];
    line[k] = '\0'; txt(12, y, 1, 0xFFFF, 0x0000, line);
  }
  tft.setTextColor(accCol(), 0x0000); tft.setTextSize(1); tft.setCursor(192, 185); tft.print(noteLen); tft.print("/96");
}

void drawTimerDigitsOnly() {
  unsigned long rem = timerNow(millis());
  uint16_t bg = tTimeUp ? 0x7800 : (tEdit ? 0x001F : 0x0000);
  frame(10, 38, 142, 62, bg, tEdit ? 0xFFE0 : accCol());
  tft.setTextSize(4); tft.setTextColor(0xFFFF, bg); tft.setCursor(20, 54);
  if (tEdit) { for (uint8_t i = 0; i < 4; i++) { if (i == 2) tft.print(':'); tft.print(tEditDigits[i]); } }
  else { unsigned long s = (rem + 999UL) / 1000UL; p2((s / 60UL) % 100UL); tft.print(':'); p2(s % 60UL); }
}

void redrawTimer(bool full) {
  if (full) { drawBar("TIMER", true); drawKeypad(108, tRun ? "STOP" : "GO", tRun ? 0xD000 : 0x03E0); }
  drawTimerDigitsOnly();
  btn(154, 46, 68, 44, tTimeUp ? 0xD000 : (tRun ? 0xFD20 : 0x7800), tTimeUp ? "ACK" : (tRun ? "PAUS" : "RST"), 2);
  int x, y; kpXY(11, 108, x, y); btn(x, y, 70, 42, tRun ? 0xD000 : 0x03E0, tRun ? "STOP" : "GO", 2);
}

void drawAdjRow(uint8_t i, const char *lbl, uint16_t val) {
  int y = 52 + i * 54; frame(16, y, 208, 44, 0x2124, accCol());
  txt(24, y + 14, 2, 0xFFFF, 0x2124, lbl); btn(108, y + 6, 34, 32, 0x7800, "-", 2);
  tft.setTextColor(0xFFE0, 0x2124); tft.setTextSize(2); tft.setCursor(148, y + 14);
  if (val < 100) p2(val); else tft.print(val);
  btn(194, y + 6, 26, 32, 0x03E0, "+", 2);
}

int hitAdjDelta(int px, int py, uint8_t i) {
  int y = 52 + i * 54;
  return hit(px, py, 108, y + 6, 34, 32) ? -1 : (hit(px, py, 194, y + 6, 26, 32) ? 1 : 0);
}

void drawClkDate(bool isClk, bool full) {
  if (full) { drawBar(isClk ? "CLOCK" : "DATE", true); wbtn(246, 46, 0x03E0, "OK", accCol()); }
  if (isClk) {
    drawAdjRow(0, use12h ? (hr >= 12 ? "PM" : "AM") : "HH", use12h ? ((hr % 12) ? (hr % 12) : 12) : hr);
    drawAdjRow(1, "MM", mn);
  } else {
    drawAdjRow(0, "DD", dtDay); drawAdjRow(1, "MM", dtMonth); drawAdjRow(2, "YY", dtYear);
  }
}

void drawPaintUi(bool clr) {
  drawBar("PAINT", true);
  if (clr) tft.fillRect(0, 38, 240, 216, 0x0000);
  tft.fillRect(0, 254, 240, 66, 0x10A2);
  for (uint8_t i = 0; i < 4; i++) btn(8 + i * 58, 260, 50, 24, p16(COLS, i), "", 1, (!paintErase && paintColIdx == i) ? 0xFFE0 : 0xFFFF);
  rbtn(8, 290, 108, 24, paintErase ? accCol() : 0x528A, "ERASE"); rbtn(124, 290, 108, 24, 0x7800, "CLR");
}

void drawScreen() {
  if (screenOff) return;
  uint16_t ac = accCol();
  if (curApp == LOCK || curApp == HOME) tft.fillRect(0, 32, 240, 288, p16(WALLS, wallIdx & 3));
  else if (curApp != PAINT && curApp != PHONE) tft.fillRect(0, 32, 240, 288, 0x0000);

  if (curApp == LOCK) {
    drawBar("LOCK", false);
    if (lockStage == 2 || (lockStage == 1 && lockEndMs > millis())) drawLockBanner();
    else { drawPin("PIN", pinLen, 0x07FF); drawKeypad(108, "OK", 0x03E0); }
  } else if (curApp == HOME) {
    drawBar("LOCK", false); char lbl[6];
    for (uint8_t i = 0; i < 8; i++) { strcpy_P(lbl, APP_LBL[i]); btn(18 + (i % 2) * 108, 42 + (i / 2) * 66, 96, 54, p16(APP_COL, i), lbl, 2, ac); }
  } else if (curApp == PHONE) drawPhoneScreen();
  else if (curApp == MSG) {
    drawBar("MSG", true); char f[5], t[13];
    for (uint8_t i = 0; i < 3; i++) {
      int y = 48 + i * 62; uint16_t fc = i == msgIdx ? ac : 0x2124;
      strcpy_P(f, M_FROM[i]); strcpy_P(t, M_TEXT[i]);
      frame(12, y, 216, 52, fc, ac); txt(20, y + 8, 2, 0xFFFF, fc, f); txt(20, y + 32, 1, 0xFFFF, fc, t);
    }
  } else if (curApp == CALC) {
    drawBar("CALC", true); drawCalcDisp(); char l[2] = {0, 0};
    for (uint8_t i = 0; i < 16; i++) { l[0] = pgm_read_byte(CALC_K + i); btn(8 + (i % 4) * 57, 96 + (i / 4) * 54, 54, 48, ((i % 4) == 3 || i == 14) ? ac : (i == 12 ? 0x7800 : 0x2124), l, 2); }
  } else if (curApp == TIMER) redrawTimer(true);
  else if (curApp == NOTE) {
    drawBar("NOTE", true); drawNoteBox(); drawQw(214, 26, 24);
    rbtn(4, 294, 34, 24, symPage ? ac : 0x528A, "SYM"); rbtn(42, 294, 34, 24, qwShift ? ac : 0x528A, "Aa");
    rbtn(80, 294, 48, 24, 0x528A, "SPC"); rbtn(132, 294, 50, 24, 0x7800, "DEL"); rbtn(186, 294, 50, 24, 0x03E0, "OK");
  } else if (curApp == TASK) {
    drawBar("TASK", true); const char *TL[3] = { "PERF", "BAL", "SAVE" };
    for (uint8_t i = 0; i < 3; i++) wbtn(48 + i * 54, 44, pwrMode == i ? ac : 0x2124, TL[i]);
    char sl[12] = "SIG: 0/4"; sl[5] = '0' + sigBars; wbtn(214, 40, 0x041F, sl, ac);
    char gl[10] = "NET: "; strcpy_P(gl + 5, GEN_LBL[netGen & 3]);
    btn(16, 262, 100, 40, 0x2124, gl, 2, ac); btn(124, 262, 100, 40, volteOn ? 0x03E0 : 0x528A, volteOn ? "V ON" : "V OFF", 2);
  } else if (curApp == PAINT) drawPaintUi(true);
  else if (curApp == SET) {
    if (setSub == SUB_MAIN) {
      drawBar("SET", true); char lbl[6];
      for (uint8_t i = 0; i < 5; i++) {
        if (i == 2) strcpy(lbl, use12h ? "12H" : "24H"); else strcpy_P(lbl, SET_L[i]);
        wbtn(44 + i * 50, 44, p16(APP_COL, i), lbl, ac);
      }
    } else if (setSub == SUB_WALLS) {
      drawBar("WALLS", true);
      for (uint8_t i = 0; i < 4; i++) wbtn(46 + i * 50, 42, p16(WALLS, i), "WALL", wallIdx == i ? 0xFFE0 : 0xFFFF);
      wbtn(256, 44, ac, "ACCENT");
    } else if (setSub == SUB_PIN) { drawBar("PIN", true); drawPin("NEW", pinLen, 0x07FF); drawKeypad(108, "OK", 0x03E0); }
    else drawClkDate(setSub == SUB_CLK, true);
  }
  lcdBus();
}

void setApp(Screen s) { curApp = s; setSub = SUB_MAIN; contEdit = phoneContView = tEdit = false; symPage = 0; touchArmed = false; releaseCount = 0; ignoreUntil = millis() + 350; drawScreen(); }

void handlePin(int k, char *buf, uint8_t &len, const char *lbl, bool isLock) {
  if (k < 0) return;
  if (k == 9) { len = 0; drawPin("CLR", 0, 0x07FF); return; }
  if (k == 11) {
    buf[len] = '\0';
    if (isLock) {
      if (len == 4 && !strcmp(buf, pinCode)) { len = pinFails = lockStage = 0; setApp(HOME); }
      else {
        len = 0;
        if (lockStage == 1) { lockStage = 2; drawScreen(); }
        else if (++pinFails >= 3) { pinFails = 0; lockStage = 1; lockEndMs = millis() + 60000UL; lastLockSec = 999999UL; drawScreen(); }
        else { char e[8] = "ERR 0/3"; e[4] = '0' + pinFails; drawPin(e, 0, 0xF800); }
      }
      return;
    }
    if (len == 4) { eeBlock(EE_PIN, (uint8_t *)buf, 4, true); eeSave(EE_MAGIC, MAGIC_V); strcpy(pinCode, buf); len = 0; drawPin("OK", 4, 0x07E0); }
    else drawPin("4 DIG", len, 0xF800);
    return;
  }
  if (len < 4) { buf[len++] = (k == 10) ? '0' : ('1' + k); drawPin(lbl, len, 0x07FF); }
}

void resetTimerEdit() { tRun = tTimeUp = false; tEdit = true; tEditCount = 0; memset(tEditDigits, 0, 4); }

void onTouch(int px, int py) {
  unsigned long now = millis();
  if (screenOff) { if (batPct > 0) { screenOff = false; drawScreen(); } return; }
  if (curApp == LOCK) { if (lockStage == 2 || (lockStage == 1 && lockEndMs > now)) return; handlePin(kpHit(px, py, 108), pinBuf, pinLen, "PIN", true); lcdBus(); return; }
  if (hit(px, py, 84, 4, 96, 24)) { curApp = SET; setSub = SUB_CLK; drawScreen(); return; }
  if (curApp != HOME && hit(px, py, 4, 4, 30, 24)) {
    if (curApp == NOTE && noteDirty) saveNote();
    if (curApp == PHONE && contEdit) { contEdit = false; symPage = 0; drawPhoneScreen(); }
    else if (curApp == SET && setSub != SUB_MAIN) { setSub = SUB_MAIN; drawScreen(); }
    else setApp(HOME);
  } else if (curApp == HOME) {
    if (hit(px, py, 45, 4, 38, 24)) { pinLen = 0; setApp(LOCK); }
    else for (uint8_t i = 0; i < 8; i++) if (hit(px, py, 18 + (i % 2) * 108, 42 + (i / 2) * 66, 96, 54)) { setApp((Screen)(i + 2)); break; }
  } else if (curApp == PAINT) {
    if (hit(px, py, 2, 40, 236, 212)) tft.fillRect(max(2, px - 2), max(40, py - 2), 5, 5, paintErase ? 0x0000 : p16(COLS, paintColIdx));
    else {
      bool ch = false;
      for (uint8_t i = 0; i < 4; i++) if (hit(px, py, 8 + i * 58, 260, 50, 24)) { paintColIdx = i; paintErase = false; ch = true; break; }
      if (!ch && hit(px, py, 8, 290, 108, 24)) { paintErase = !paintErase; ch = true; }
      if (ch) drawPaintUi(false); else if (hit(px, py, 124, 290, 108, 24)) drawPaintUi(true);
    }
  } else if (curApp == PHONE) {
    if (contEdit) {
      bool kbCh = false;
      if (hit(px, py, 12, 122, 68, 28)) { contEditNum = false; cNames[contIdx][0] = '\0'; kbCh = true; }
      else if (hit(px, py, 86, 122, 68, 28)) { contEditNum = true; kbCh = true; }
      else if (hit(px, py, 160, 122, 68, 28)) { eeContacts(true); contEdit = false; symPage = 0; drawPhoneScreen(); lcdBus(); return; }
      else if (contEditNum) {
        char *num = cNums[contIdx]; uint8_t len = strlen(num);
        if (hit(px, py, 12, 266, 68, 32)) num[0] = '\0';
        else if (hit(px, py, 160, 266, 68, 32) && len) num[len - 1] = '\0';
        else if (hit(px, py, 86, 266, 68, 32)) pushCh(num, 9, '0');
        else for (uint8_t i = 0; i < 9; i++) if (hit(px, py, 12 + (i % 3) * 74, 164 + (i / 3) * 34, 68, 30)) pushCh(num, 9, '1' + i);
      } else {
        char *nm = cNames[contIdx]; uint8_t len = strlen(nm);
        if (hit(px, py, 8, 268, 52, 36)) { symPage = !symPage; kbCh = true; }
        else if (hit(px, py, 64, 268, 52, 36)) { symPage = 0; qwShift = !qwShift; kbCh = true; }
        else if (hit(px, py, 120, 268, 56, 36)) nm[0] = '\0';
        else if (hit(px, py, 180, 268, 52, 36) && len) nm[len - 1] = '\0';
        else addChar(nm, len, 8, qwHit(px, py, 162, 32, 28));
      }
      drawContEdit(kbCh);
    } else if (hit(px, py, 174, 42, 50, 40)) { phoneContView = !phoneContView; drawPhoneScreen(); }
    else if (phoneContView) {
      for (uint8_t i = 0; i < 3; i++) {
        int y = 92 + i * 70;
        if (hit(px, py, 132, y + 12, 44, 34)) { contIdx = i; contEditNum = false; contEdit = true; symPage = 0; drawPhoneScreen(); break; }
        if (hit(px, py, 180, y + 12, 44, 34)) { strcpy(dialBuf, cNums[i]); dialLen = strlen(dialBuf); inCall = true; phoneContView = false; drawPhoneScreen(); break; }
      }
    } else {
      int k = kpHit(px, py, 96);
      if (k >= 0) {
        if (k == 9) dialLen = inCall = 0; else if (k == 11) inCall = (!inCall && dialLen > 0);
        else if (!inCall) pushCh(dialBuf, 9, k == 10 ? '0' : ('1' + k));
        dialLen = strlen(dialBuf); drawBox(16, 42, 152, 40, dialLen ? dialBuf : "DIAL");
        int x, y; kpXY(11, 96, x, y); btn(x, y, 70, 42, inCall ? 0xD000 : 0x03E0, inCall ? "END" : "CALL", 2);
      }
    }
  } else if (curApp == MSG) {
    for (uint8_t i = 0; i < 3; i++) if (hit(px, py, 12, 48 + i * 62, 216, 52)) { msgIdx = i; drawScreen(); break; }
  } else if (curApp == CALC) {
    for (uint8_t i = 0; i < 16; i++) if (hit(px, py, 8 + (i % 4) * 57, 96 + (i / 4) * 54, 54, 48)) {
      char k = pgm_read_byte(CALC_K + i);
      if (k == 'C') cA = cB = cOp = cSec = 0;
      else if (k >= '0' && k <= '9') { long &v = cSec ? cB : cA; v = v * 10 + (k - '0'); }
      else if (k == '=') { cA = (cOp == '+') ? cA + cB : (cOp == '-') ? cA - cB : (cOp == '*') ? cA * cB : (cOp == '/' && cB) ? cA / cB : cA; cB = cOp = cSec = 0; }
      else { cOp = k; cSec = true; }
      drawCalcDisp(); break;
    }
  } else if (curApp == TIMER) {
    if (hit(px, py, 154, 46, 68, 44)) { tRun = tEdit = tTimeUp = false; tRemainMs = tTargetMs; redrawTimer(false); }
    else if (hit(px, py, 10, 38, 142, 62)) { resetTimerEdit(); redrawTimer(false); }
    else {
      int k = kpHit(px, py, 108);
      if (k >= 0) {
        if (k == 9) { resetTimerEdit(); tRemainMs = tTargetMs = 0; }
        else if (k == 11) {
          if (tEdit) { uint16_t m = tEditDigits[0] * 10 + tEditDigits[1], s = tEditDigits[2] * 10 + tEditDigits[3]; tRemainMs = tTargetMs = (m * 60UL + s) * 1000UL; tEdit = false; }
          if (!tRemainMs) tRemainMs = tTargetMs = 60000UL;
          tTimeUp = false; tRun = !tRun; if (tRun) tEndMs = now + tRemainMs; else tRemainMs = timerNow(now);
        } else {
          uint8_t d = k == 10 ? 0 : (k + 1);
          if (!tEdit) resetTimerEdit();
          if (tEditCount < 4) { for (uint8_t j = 0; j < 3; j++) tEditDigits[j] = tEditDigits[j + 1]; tEditDigits[3] = d; tEditCount++; }
        }
        redrawTimer(false);
      }
    }
  } else if (curApp == NOTE) {
    bool r = false;
    if (hit(px, py, 4, 294, 34, 24)) { symPage = !symPage; r = true; }
    else if (hit(px, py, 42, 294, 34, 24)) { symPage = 0; qwShift = !qwShift; r = true; }
    else if (hit(px, py, 80, 294, 48, 24)) { pushCh(noteBuf, NOTE_MAX, ' '); noteLen = strlen(noteBuf); noteDirty = true; }
    else if (hit(px, py, 132, 294, 50, 24) && noteLen) { noteBuf[--noteLen] = '\0'; noteDirty = true; }
    else if (hit(px, py, 186, 294, 50, 24)) saveNote();
    else { uint8_t prev = noteLen; addChar(noteBuf, noteLen, NOTE_MAX, qwHit(px, py, 214, 26, 24)); if (noteLen != prev) noteDirty = true; }
    if (r) drawScreen(); else drawNoteBox();
  } else if (curApp == TASK) {
    bool ch = false;
    for (uint8_t i = 0; i < 3; i++) if (hit(px, py, 16, 48 + i * 54, 208, 44)) { pwrMode = i; sigBars = autoSigBars(); ch = true; break; }
    if (!ch) {
      if (hit(px, py, 16, 214, 208, 40)) { sigBars = (sigBars % 4) + 1; saveNet(); ch = true; }
      else if (hit(px, py, 16, 262, 100, 40)) { netGen = (netGen + 1) & 3; sigBars = autoSigBars(); saveNet(); ch = true; }
      else if (hit(px, py, 124, 262, 100, 40)) { volteOn = !volteOn; saveNet(); ch = true; }
    }
    if (ch) drawScreen();
  } else if (curApp == SET) {
    if (setSub == SUB_MAIN) {
      for (uint8_t i = 0; i < 5; i++) if (hit(px, py, 16, 44 + i * 50, 208, 44)) {
        if (i == 0) setSub = SUB_WALLS; else if (i == 1) { setSub = SUB_PIN; pinLen = 0; }
        else if (i == 2) { use12h = !use12h; eeSave(EE_12H, use12h); drawClock(); }
        else setSub = (i == 3) ? SUB_CLK : SUB_DATE;
        drawScreen(); break;
      }
    } else if (setSub == SUB_WALLS) {
      bool c = false;
      for (uint8_t i = 0; i < 4; i++) if (hit(px, py, 16, 46 + i * 50, 208, 42)) { wallIdx = i; saveWall(); c = true; break; }
      if (!c && hit(px, py, 16, 256, 208, 44)) { accIdx = (accIdx + 1) & 3; saveWall(); c = true; }
      if (c) drawScreen();
    } else if (setSub == SUB_PIN) handlePin(kpHit(px, py, 108), pinBuf, pinLen, "NEW", false);
    else if (hit(px, py, 16, 246, 208, 46)) {
      if (setSub == SUB_CLK) { EEPROM.update(EE_CLK + 1, hr); eeSave(EE_CLK + 2, mn); } else saveDate();
      drawClock(); setSub = SUB_MAIN; drawScreen(); lcdBus(); return;
    } else {
      int d; bool isClk = (setSub == SUB_CLK);
      if (isClk) {
        if ((d = hitAdjDelta(px, py, 0))) hr = (hr + 24 + d) % 24;
        else if ((d = hitAdjDelta(px, py, 1))) mn = (mn + 60 + d) % 60;
      } else {
        if ((d = hitAdjDelta(px, py, 0))) dtDay = (dtDay + 30 + d) % 31 + 1;
        else if ((d = hitAdjDelta(px, py, 1))) dtMonth = (dtMonth + 11 + d) % 12 + 1;
        else if ((d = hitAdjDelta(px, py, 2))) dtYear = 2000U + ((dtYear - 2000 + 100 + d) % 100);
      }
      drawClkDate(isClk, false);
    }
  }
  lcdBus();
}

void setup() {
  loadPrefs(); uint16_t id = tft.readID(); if (id == 0xD3D3 || id == 0x0000) id = TFT_ID;
  tft.begin(id); tft.setRotation(0); tft.setTextWrap(false); lcdBus();
  lastClk = lastBat = millis(); drawScreen();
}

void loop() {
  unsigned long now = millis();
  if (!screenOff && curApp == LOCK && lockStage == 1) {
    if (now >= lockEndMs) { lastLockSec = 999999UL; drawScreen(); }
    else { unsigned long s = ((lockEndMs - now) + 999UL) / 1000UL; if (s != lastLockSec) { lastLockSec = s; drawLockBanner(); lcdBus(); } }
  }
  unsigned long bIv = pwrMode == 0 ? 3000UL : (pwrMode == 1 ? 6000UL : 12000UL);
  if (batPct > 0 && now - lastBat >= bIv) {
    lastBat = now; batPct--;
    if (!batPct) { screenOff = true; tft.fillScreen(0x0000); return; }
    if (!screenOff && batPct != lastDrawnBat) { drawBar(curApp == LOCK ? "LOCK" : "HOME", curApp != LOCK && curApp != HOME); lcdBus(); }
  }
  if (now - lastClk >= 60000UL) {
    lastClk = now;
    if (++mn >= 60) { mn = 0; if (++hr >= 24) { hr = 0; if (++dtDay > 31) { dtDay = 1; if (++dtMonth > 12) { dtMonth = 1; dtYear++; } } } }
    if (!screenOff) { drawClock(); lcdBus(); }
  }
  if (tRun) {
    if ((long)(now - tEndMs) >= 0) { tRun = false; tRemainMs = 0; tTimeUp = true; lastTimerSec = 999999UL; if (!screenOff && curApp == TIMER) { redrawTimer(false); lcdBus(); } }
    else if (!screenOff && curApp == TIMER) { unsigned long s = (timerNow(now) + 999UL) / 1000UL; if (s != lastTimerSec) { lastTimerSec = s; drawTimerDigitsOnly(); lcdBus(); } }
  }
  if (now >= ignoreUntil && now - lastPoll >= 35) {
    lastPoll = now; TSPoint p = ts.getPoint(); lcdBus();
    if (p.z < MIN_P || p.z > MAX_P) { if (++releaseCount >= 2) touchArmed = true; return; }
    releaseCount = 0;
    int px = constrain(map(p.x, TS_LEFT, TS_RT, 0, 239), 0, 239);
    int py = constrain(map(p.y, TS_TOP, TS_BOT, 0, 319), 0, 319);
    if (touchArmed || (curApp == PAINT && hit(px, py, 2, 40, 236, 212))) { touchArmed = false; onTouch(px, py); }
  }
}