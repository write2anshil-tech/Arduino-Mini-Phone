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

#define TFT_ID 0x9341

MCUFRIEND_kbv tft;
const int XP = 7, XM = A1, YP = A2, YM = 6;
TouchScreen ts(XP, YP, XM, YM, 300);

const int TS_LEFT = 906, TS_RT = 201, TS_TOP = 938, TS_BOT = 208;
const int MIN_P = 120, MAX_P = 950;

constexpr int EE_MAGIC = 0, EE_PIN = 1, EE_12H = 5, EE_WALL = 6, EE_NOTE = 7, EE_NET = 108, EE_CLK = 109, EE_DATE = 115, EE_CONT = 124;
constexpr uint8_t NOTE_MAX = 100, MAGIC_V = 0x64;

enum Screen { LOCK, HOME, PHONE, CONT, MSG, CALC, TIMER, SET, NOTE, TASK };
enum SetSub { SUB_MAIN, SUB_WALLS, SUB_PIN, SUB_CLK, SUB_DATE };

Screen curApp = LOCK;
SetSub setSub = SUB_MAIN;

char pinCode[5] = "1234", pinBuf[5];
uint8_t pinLen = 0;

char cNames[3][9] = { "MOM", "DAD", "HELP" };
char cNums[3][13]  = { "9876543210", "9876543211", "112" };
bool contEdit = false, contEditNum = false;
uint8_t contIdx = 0;

uint8_t clkDigits[4] = {1, 9, 4, 8}, clkLen = 0;
uint8_t dateDigits[6] = {3, 0, 1, 2, 2, 6}, dateLen = 0;

bool use12h = false, qwShift = true, qwSym = false, noteDirty = false, inCall = false, cSec = false;
bool touchArmed = true, volteOn = true, screenOff = false;
uint8_t releaseCount = 0;
unsigned long ignoreUntil = 0;

uint8_t hr = 19, mn = 48, batPct = 100;
uint8_t dtDay = 30, dtMonth = 12;
uint16_t dtYear = 2026;
uint8_t wallIdx = 0, accIdx = 0, pwrMode = 1, msgIdx = 0;
uint8_t sigBars = 3, netGen = 3;
unsigned long lastClk = 0, lastPoll = 0;

char noteBuf[NOTE_MAX + 1], dialBuf[13], cDisp[12] = "0";
uint8_t noteLen = 0, dialLen = 0;
long cA = 0, cB = 0;
char cOp = 0;

bool tRun = false, tTimeUp = false, tEdit = false;
uint8_t tEditDigits[4] = {0, 1, 0, 0}, tEditCount = 0;
unsigned long tRemainMs = 60000UL, tTargetMs = 60000UL, tEndMs = 0;

struct MenuRow { uint8_t y; uint16_t col; char lbl[7]; };

static const uint16_t WALLS[4] PROGMEM = { 0x084A, 0x7800, 0x0320, 0x10A2 };
static const uint16_t ACCS[4] PROGMEM = { 0x07FF, 0xFFE0, 0xFD20, 0x07E0 };
static const char GEN_LBL[4][3] PROGMEM = { "2G", "3G", "4G", "5G" };
static const char KP[12][4] PROGMEM = { "1","2","3","4","5","6","7","8","9","CLR","0","OK" };
static const char TKP[12][4] PROGMEM = { "1","2","3","4","5","6","7","8","9","CLR","0","GO" };
static const char APP_LBL[8][6] PROGMEM = { "PHONE","CONT","MSG","CALC","TIMER","SET","NOTE","TASK" };
static const uint16_t APP_COL[8] PROGMEM = { 0x03E0, 0x041F, 0xFD20, 0x781F, 0x07FF, 0xF810, 0xFFE0, 0x07E0 };
static const char M_FROM[3][5] PROGMEM = { "MOM", "BANK", "HOME" };
static const char M_TEXT[3][12] PROGMEM = { "Call free!", "OTP:482910", "Dinner 8PM" };
static const char QW_ROW[3][11] PROGMEM = { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM" };
static const char SYM_ROW[3][11] PROGMEM = { "!@#$%^&*()", "-_=+[]{}|", ":'\",.<>?/\\" };
static const char CALC_K[] PROGMEM = "789/456*123-C0=+";
static const MenuRow SET_ROWS[5] PROGMEM = {
  { 44,  0x041F, "WALL" },
  { 96,  0x781F, "PIN" },
  { 148, 0x03E0, "" },
  { 200, 0x528A, "CLOCK" },
  { 252, 0x07E0, "DATE" }
};

uint16_t col16(const uint16_t *t, uint8_t i) { return pgm_read_word(t + i); }
uint16_t accCol() { return col16(ACCS, accIdx & 3); }
uint16_t wallCol() { return col16(WALLS, wallIdx & 3); }
bool inBox(int px, int py, int x, int y, int w, int h) { return px >= x && px <= x + w && py >= y && py <= y + h; }
void restoreLcdBus() { pinMode(XM, OUTPUT); pinMode(YP, OUTPUT); digitalWrite(XM, HIGH); digitalWrite(YP, HIGH); }
void eeUp(int addr, uint8_t val) { EEPROM.update(addr, val); EEPROM.update(EE_MAGIC, MAGIC_V); }
void eeBlock(int addr, const uint8_t *src, uint16_t n) { for (uint16_t i = 0; i < n; i++) EEPROM.update(addr + i, src[i]); EEPROM.update(EE_MAGIC, MAGIC_V); }

void txt(int x, int y, uint8_t s, uint16_t fg, uint16_t bg, const char *str) {
  tft.setTextColor(fg, bg); tft.setTextSize(s); tft.setCursor(x, y); tft.print(str);
}
void print2(uint8_t v) { if (v < 10) tft.print('0'); tft.print(v); }

void setScreenOff(bool off) {
  if (screenOff == off) return;
  screenOff = off;
  tft.pushCommand(off ? 0x28 : 0x29, nullptr, 0);
  restoreLcdBus();
}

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

void saveWall() { eeUp(EE_WALL, ((wallIdx & 3) << 2) | (accIdx & 3)); }
void saveNet() { eeUp(EE_NET, ((sigBars & 7) << 3) | ((netGen & 3) << 1) | (volteOn ? 1 : 0)); }
void saveClk() { EEPROM.update(EE_CLK + 1, hr); eeUp(EE_CLK + 2, mn); }
void saveDate() {
  uint8_t yOff = (dtYear >= 2000 && dtYear <= 2255) ? (uint8_t)(dtYear - 2000) : 26;
  EEPROM.update(EE_DATE, dtDay); EEPROM.update(EE_DATE + 1, dtMonth); EEPROM.update(EE_DATE + 2, yOff); eeUp(EE_DATE + 3, 1);
}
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
  v = EEPROM.read(EE_NET); if (v != 0xFF) { uint8_t b = (v >> 3) & 7; sigBars = b <= 4 ? b : 3; netGen = (v >> 1) & 3; volteOn = v & 1; }
  uint8_t eh = EEPROM.read(EE_CLK + 1), em = EEPROM.read(EE_CLK + 2);
  if (eh < 24 && em < 60) { hr = eh; mn = em; }
  if (EEPROM.read(EE_DATE + 3) == 1) {
    uint8_t d = EEPROM.read(EE_DATE), m = EEPROM.read(EE_DATE + 1), yOff = EEPROM.read(EE_DATE + 2);
    if (d >= 1 && d <= 31 && m >= 1 && m <= 12) { dtDay = d; dtMonth = m; dtYear = 2000U + yOff; }
  }
  noteLen = 0;
  for (uint8_t i = 0; i < NOTE_MAX; i++) { char c = EEPROM.read(EE_NOTE + i); if (!c) break; if (c >= 32 && c < 127) noteBuf[noteLen++] = c; }
  noteBuf[noteLen] = '\0';
  loadContacts();
}

void btn(int x, int y, int w, int h, uint16_t f, const char *l, uint8_t s, uint16_t b = 0xFFFF) {
  tft.fillRect(x, y, w, h, f); tft.drawRect(x, y, w, h, b);
  txt(x + (w - (int)strlen(l) * 6 * s) / 2, y + (h - 8 * s) / 2, s, 0xFFFF, f, l);
}
void wideBtn(int y, int h, uint16_t f, const char *l, uint16_t b = 0xFFFF) { btn(16, y, 208, h, f, l, 2, b); }

uint16_t barBg() { return tTimeUp ? 0x7800 : 0x10A2; }

void drawBootScreen() {
  tft.fillScreen(0x0000); txt(32, 148, 2, 0x07FF, 0x0000, "BOOTING...");
  delay(350); restoreLcdBus();
}

void drawClock() {
  uint16_t bg = barBg();
  tft.fillRect(84, 4, 96, 24, bg);
  uint8_t h = use12h ? ((hr % 12) ? (hr % 12) : 12) : hr;
  tft.setTextColor(0xFFFF, bg); tft.setTextSize(2); tft.setCursor(86, 6);
  print2(h); tft.print(':'); print2(mn);
  if (use12h) { tft.setTextSize(1); tft.setCursor(146, 12); tft.print(hr >= 12 ? 'P' : 'A'); }
  tft.setTextColor(0xBDF7, bg); tft.setTextSize(1); tft.setCursor(86, 23);
  print2(dtDay); tft.print('-'); print2(dtMonth); tft.print('-'); print2(dtYear % 100);
}

void drawSignalMeter(int x, int y, uint16_t bg) {
  char gl[3]; strcpy_P(gl, GEN_LBL[netGen & 3]);
  tft.fillRect(x, y, 44, 22, bg);
  for (uint8_t i = 0; i < 4; i++) tft.fillRect(x + i * 4, y + 15 - i * 3, 2, 4 + i * 3, i < sigBars ? 0xFFFF : 0x528A);
  txt(x + 18, y + 3, 1, 0xFFFF, bg, gl);
  txt(x + 18, y + 13, 1, volteOn ? accCol() : 0x7BEF, bg, volteOn ? "V" : "-");
}

void drawBattery(int x, int y, uint16_t bg) {
  tft.fillRect(x, y, 56, 22, bg);
  uint8_t pct = batPct > 100 ? 100 : batPct;
  uint16_t fillCol = pct <= 20 ? 0x9800 : (pct <= 45 ? 0x8400 : 0x03E0);
  tft.drawRect(x + 2, y + 3, 48, 16, 0xFFFF); tft.fillRect(x + 50, y + 7, 3, 8, 0xFFFF);
  uint8_t fw = (uint8_t)(((uint16_t)pct * 44 + 50) / 100);
  if (fw) tft.fillRect(x + 4, y + 5, fw, 12, fillCol);
  uint8_t digits = pct == 100 ? 4 : (pct >= 10 ? 3 : 2);
  tft.setTextSize(1); tft.setTextColor(0xFFFF);
  tft.setCursor(x + 4 + (44 - digits * 6) / 2, y + 8);
  tft.print(pct); tft.print('%');
}

void drawBar(const char *title, bool back) {
  uint16_t bg = barBg();
  tft.fillRect(0, 0, 240, 32, bg); tft.drawFastHLine(0, 31, 240, accCol());
  if (back) { btn(4, 4, 30, 24, 0x528A, "<", 2, accCol()); drawSignalMeter(36, 5, bg); }
  else { drawSignalMeter(4, 5, bg); txt(50, 12, 1, 0xFFFF, bg, tTimeUp ? "TIMEUP" : title); }
  drawClock(); drawBattery(182, 5, bg);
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

void drawPinBox(const char *status, uint8_t len, uint16_t col) {
  drawBoxFrame(16, 44, 208, 48, col);
  txt(24, 50, 1, col, 0x0000, status);
  tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(3); tft.setCursor(66, 64);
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

void shiftDigitBuf(uint8_t *buf, uint8_t n, uint8_t d) {
  for (uint8_t j = 0; j + 1 < n; j++) buf[j] = buf[j + 1];
  buf[n - 1] = d;
}

void drawContEditUi() {
  drawBoxFrame(12, 40, 216, 76, accCol());
  txt(18, 52, 2, contEditNum ? 0x7BEF : 0xFFFF, 0x0000, cNames[contIdx][0] ? cNames[contIdx] : "_");
  txt(18, 84, 2, contEditNum ? 0xFFFF : 0x7BEF, 0x0000, cNums[contIdx]);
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

void drawNoteBox() {
  drawBoxFrame(8, 38, 224, 158, accCol());
  int y = 44;
  for (uint8_t i = 0; i < noteLen && y <= 182; y += 10) {
    char line[35]; uint8_t k = 0; while (k < 34 && i < noteLen) line[k++] = noteBuf[i++];
    line[k] = '\0'; txt(12, y, 1, 0xFFFF, 0x0000, line);
  }
  tft.setTextColor(accCol(), 0x0000); tft.setTextSize(1); tft.setCursor(192, 185); tft.print(noteLen); tft.print(F("/100"));
}

void drawTimerTop() {
  unsigned long remMs = timerMsNow(millis());
  uint16_t bg = tTimeUp ? 0x7800 : (tEdit ? 0x001F : 0x0000);
  tft.fillRect(10, 38, 220, 62, bg); tft.drawRect(10, 38, 220, 62, tEdit ? 0xFFE0 : accCol());
  tft.setTextSize(4); tft.setTextColor(0xFFFF, bg); tft.setCursor(28, 54);
  if (tEdit) { for (uint8_t i = 0; i < 4; i++) { if (i == 2) tft.print(':'); tft.print(tEditDigits[i]); } }
  else {
    unsigned long sec = (remMs + 999UL) / 1000UL;
    print2((sec / 60UL) % 100UL); tft.print(':'); print2(sec % 60UL);
  }
  btn(154, 46, 68, 44, tTimeUp ? 0xD000 : (tRun ? 0xFD20 : 0x7800), tTimeUp ? "ACK" : (tRun ? "PAUS" : "RST"), 2, tTimeUp ? 0xFFE0 : 0xFFFF);
}

void redrawTimer() { drawBar("TIMER", true); drawTimerTop(); drawKeypad(108, tRun ? "STOP" : "GO", tRun ? 0xD000 : 0x03E0, TKP); }

void drawBoxText(int x, int y, int w, int h, const char *txtStr, uint8_t sz = 3) {
  drawBoxFrame(x, y, w, h, accCol()); txt(x + 6, y + 12, sz, 0xFFFF, 0x0000, txtStr);
}

void drawMsgRow(uint8_t i) {
  uint16_t fc = i == msgIdx ? accCol() : 0x2124; int y = 48 + i * 62;
  char fbuf[6], tbuf[13];
  strcpy_P(fbuf, M_FROM[i]); strcpy_P(tbuf, M_TEXT[i]);
  tft.fillRect(12, y, 216, 52, fc); tft.drawRect(12, y, 216, 52, accCol());
  txt(20, y + 8, 2, 0xFFFF, fc, fbuf); txt(20, y + 32, 1, 0xFFFF, fc, tbuf);
}

void drawScreen() {
  uint16_t bgCol = (curApp == LOCK || curApp == HOME) ? wallCol() : 0x0000;
  tft.fillRect(0, 32, 240, 288, bgCol);

  if (curApp == LOCK) { drawBar("LOCK", false); drawPinBox("PIN", pinLen, 0x07FF); drawKeypad(108, "OK", 0x03E0); }
  else if (curApp == HOME) {
    drawBar("LOCK", false);
    char lbl[6];
    for (uint8_t i = 0; i < 8; i++) { strcpy_P(lbl, APP_LBL[i]); btn(18 + (i % 2) * 108, 44 + (i / 2) * 66, 96, 54, col16(APP_COL, i), lbl, 2, accCol()); }
  } else if (curApp == PHONE) { drawBar("PHONE", true); drawBoxText(16, 44, 208, 46, dialLen ? dialBuf : "DIAL"); drawKeypad(108, inCall ? "END" : "CALL", inCall ? 0xD000 : 0x03E0); }
  else if (curApp == CONT) {
    drawBar("CONT", true);
    if (contEdit) drawContEditUi();
    else for (uint8_t i = 0; i < 3; i++) {
      int y = 48 + i * 68;
      tft.fillRect(12, y, 216, 52, 0x2124); tft.drawRect(12, y, 216, 52, accCol());
      txt(20, y + 8, 2, 0xFFFF, 0x2124, cNames[i]); txt(20, y + 32, 1, 0xFFFF, 0x2124, cNums[i]);
      btn(132, y + 10, 44, 32, 0x528A, "EDT", 1); btn(180, y + 10, 44, 32, 0x03E0, "CALL", 1);
    }
  } else if (curApp == MSG) { drawBar("MSG", true); for (uint8_t i = 0; i < 3; i++) drawMsgRow(i); }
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
    for (uint8_t i = 0; i < 3; i++) wideBtn(48 + i * 54, 44, pwrMode == i ? accCol() : 0x2124, TL[i]);
    char sl[12] = "SIG: 0/4"; sl[5] = '0' + sigBars; wideBtn(214, 40, 0x041F, sl, accCol());
    char gl[10] = "NET: 5G"; strcpy_P(gl + 5, GEN_LBL[netGen & 3]); btn(16, 262, 100, 40, 0x2124, gl, 2, accCol());
    btn(124, 262, 100, 40, volteOn ? 0x03E0 : 0x528A, volteOn ? "V ON" : "V OFF", 2);
  } else if (curApp == SET) {
    if (setSub == SUB_MAIN) {
      drawBar("SET", true);
      for (uint8_t i = 0; i < 5; i++) {
        MenuRow r; memcpy_P(&r, &SET_ROWS[i], sizeof(r));
        wideBtn(r.y, 44, r.col, i == 2 ? (use12h ? "12H" : "24H") : r.lbl, accCol());
      }
    } else if (setSub == SUB_WALLS) {
      drawBar("WALLS", true);
      for (uint8_t i = 0; i < 4; i++) wideBtn(48 + i * 54, 44, col16(WALLS, i), "WALL", wallIdx == i ? 0xFFE0 : 0xFFFF);
      wideBtn(268, 40, accCol(), "ACCENT");
    } else if (setSub == SUB_PIN) { drawBar("PIN", true); drawPinBox("NEW PIN", pinLen, 0x07FF); drawKeypad(108, "SAVE", 0x03E0); }
    else if (setSub == SUB_CLK) {
      drawBar("CLOCK", true);
      uint8_t dh = clkDigits[0] * 10 + clkDigits[1], dispH = use12h ? ((dh % 12) ? (dh % 12) : 12) : dh;
      drawBoxFrame(16, 44, 208, 48, accCol());
      tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(3); tft.setCursor(22, 56);
      print2(dispH); tft.print(':'); tft.print(clkDigits[2]); tft.print(clkDigits[3]);
      drawKeypad(104, "OK", 0x03E0); wideBtn(262, 44, 0x528A, (dh >= 12) ? "PM" : "AM", 0xFFE0);
    } else if (setSub == SUB_DATE) {
      drawBar("DATE", true);
      drawBoxFrame(16, 44, 208, 48, accCol());
      tft.setTextColor(0xFFFF, 0x0000); tft.setTextSize(3); tft.setCursor(28, 56);
      for (uint8_t i = 0; i < 6; i++) { if (i == 2 || i == 4) tft.print('-'); tft.print(dateDigits[i]); }
      drawKeypad(108, "SAVE", 0x03E0);
    }
  }
  restoreLcdBus();
}

void setApp(Screen s) { curApp = s; setSub = SUB_MAIN; contEdit = tEdit = false; touchArmed = false; releaseCount = 0; ignoreUntil = millis() + 350; drawScreen(); }
void openClockEditor() { clkDigits[0] = hr / 10; clkDigits[1] = hr % 10; clkDigits[2] = mn / 10; clkDigits[3] = mn % 10; clkLen = 0; setApp(SET); setSub = SUB_CLK; drawScreen(); }
void openDateEditor() {
  uint8_t y2 = dtYear % 100;
  dateDigits[0] = dtDay / 10; dateDigits[1] = dtDay % 10; dateDigits[2] = dtMonth / 10; dateDigits[3] = dtMonth % 10; dateDigits[4] = y2 / 10; dateDigits[5] = y2 % 10;
  dateLen = 0; setApp(SET); setSub = SUB_DATE; drawScreen();
}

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

bool handlePinBuf(int k, char *buf, uint8_t &len, const char *lbl, bool isLock) {
  if (k < 0) return false;
  if (k == 9) { len = 0; drawPinBox("CLR", 0, 0x07FF); return false; }
  if (k == 11) {
    buf[len] = '\0';
    if (isLock) {
      if (len == 4 && !strcmp(buf, pinCode)) { len = 0; setApp(HOME); return true; }
      len = 0; drawPinBox("ERR", 0, 0xF800); return false;
    }
    if (len == 4) { eeBlock(EE_PIN, (const uint8_t *)buf, 4); strcpy(pinCode, buf); len = 0; drawPinBox("SAVED", 4, 0x07E0); }
    else drawPinBox("4 DIGITS", len, 0xF800);
    return false;
  }
  if (len < 4) { buf[len++] = (k == 10) ? '0' : ('1' + k); drawPinBox(lbl, len, 0x07FF); }
  return false;
}

void onTouch(int px, int py) {
  unsigned long now = millis();
  if (screenOff) { if (batPct == 0) batPct = 1; setScreenOff(false); drawScreen(); return; }
  if (curApp != LOCK && inBox(px, py, 84, 4, 96, 24)) { openClockEditor(); return; }

  if (curApp == LOCK) { handlePinBuf(keypadHit(px, py, 108), pinBuf, pinLen, "PIN", true); }
  else if (curApp != HOME && inBox(px, py, 4, 4, 30, 24)) {
    if (curApp == NOTE && noteDirty) saveNote();
    if (curApp == CONT && contEdit) { contEdit = false; drawScreen(); return; }
    if (curApp == SET && setSub != SUB_MAIN) { setSub = SUB_MAIN; drawScreen(); } else setApp(HOME);
    return;
  } else if (curApp == HOME) {
    if (inBox(px, py, 45, 4, 38, 24)) { pinLen = 0; setApp(LOCK); return; }
    for (uint8_t i = 0; i < 8; i++) if (inBox(px, py, 18 + (i % 2) * 108, 44 + (i / 2) * 66, 96, 54)) { setApp((Screen)(i + 2)); return; }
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
        else if (k == 11) { if (len) num[len - 1] = '\0'; }
        else if (len < 12) { num[len] = (k == 10) ? '0' : ('1' + k); num[len + 1] = '\0'; }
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
      else { uint8_t d = k == 10 ? 0 : (k + 1); if (!tEdit) { tRun = tTimeUp = false; tEdit = true; tEditCount = 0; memset(tEditDigits, 0, 4); } if (tEditCount < 4) { shiftDigitBuf(tEditDigits, 4, d); tEditCount++; } }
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
      for (uint8_t i = 0; i < 5; i++) {
        uint8_t y = pgm_read_byte(&SET_ROWS[i].y);
        if (inBox(px, py, 16, y, 208, 44)) {
          if (i == 0) setSub = SUB_WALLS;
          else if (i == 1) { setSub = SUB_PIN; pinLen = 0; }
          else if (i == 2) { use12h = !use12h; eeUp(EE_12H, use12h); }
          else if (i == 3) { openClockEditor(); return; }
          else { openDateEditor(); return; }
          drawScreen(); return;
        }
      }
    } else if (setSub == SUB_WALLS) {
      for (uint8_t i = 0; i < 4; i++) if (inBox(px, py, 16, 48 + i * 54, 208, 44)) { wallIdx = i; saveWall(); drawScreen(); return; }
      if (inBox(px, py, 16, 268, 208, 40)) { accIdx = (accIdx + 1) & 3; saveWall(); drawScreen(); }
    } else if (setSub == SUB_PIN) { handlePinBuf(keypadHit(px, py, 108), pinBuf, pinLen, "NEW PIN", false); }
    else if (setSub == SUB_CLK) {
      if (inBox(px, py, 16, 262, 208, 44)) {
        uint8_t dh = clkDigits[0] * 10 + clkDigits[1];
        dh = (dh >= 12) ? (dh % 12) : (dh + 12);
        clkDigits[0] = dh / 10; clkDigits[1] = dh % 10; drawScreen(); return;
      }
      int k = keypadHit(px, py, 104); if (k < 0) return;
      if (k == 9) { clkLen = 0; memset(clkDigits, 0, 4); drawScreen(); }
      else if (k == 11) {
        uint8_t nh = clkDigits[0] * 10 + clkDigits[1], nm = clkDigits[2] * 10 + clkDigits[3];
        if (nh < 24 && nm < 60) { hr = nh; mn = nm; saveClk(); setSub = SUB_MAIN; drawScreen(); }
      } else if (clkLen < 4) { shiftDigitBuf(clkDigits, 4, (k == 10) ? 0 : (k + 1)); clkLen++; drawScreen(); }
    } else if (setSub == SUB_DATE) {
      int k = keypadHit(px, py, 108); if (k < 0) return;
      if (k == 9) { dateLen = 0; memset(dateDigits, 0, 6); drawScreen(); }
      else if (k == 11) {
        uint8_t d = dateDigits[0] * 10 + dateDigits[1], m = dateDigits[2] * 10 + dateDigits[3];
        uint16_t y = 2000U + dateDigits[4] * 10 + dateDigits[5];
        if (d >= 1 && d <= 31 && m >= 1 && m <= 12) { dtDay = d; dtMonth = m; dtYear = y; saveDate(); setSub = SUB_MAIN; drawScreen(); return; }
        drawBoxFrame(16, 44, 208, 48, 0xF800); txt(32, 60, 2, 0xF800, 0x0000, "BAD DD-MM-YY");
      } else if (dateLen < 6) { shiftDigitBuf(dateDigits, 6, (k == 10) ? 0 : (k + 1)); dateLen++; drawScreen(); }
    }
  }
  restoreLcdBus();
}

void pollTouch(unsigned long now) {
  if (now < ignoreUntil || now - lastPoll < 35) return;
  lastPoll = now;
  TSPoint p = ts.getPoint(); restoreLcdBus();
  if (p.z < MIN_P || p.z > MAX_P) { if (++releaseCount >= 2) touchArmed = true; return; }
  releaseCount = 0;
  int px = constrain(map(p.x, TS_LEFT, TS_RT, 0, 239), 0, 239);
  int py = constrain(map(p.y, TS_TOP, TS_BOT, 0, 319), 0, 319);
  if (touchArmed) { touchArmed = false; onTouch(px, py); }
}

void setup() {
  loadPrefs();
  uint16_t id = tft.readID();
  if (id == 0xD3D3 || id == 0x0000) id = TFT_ID;
  tft.begin(id); tft.setRotation(0); restoreLcdBus();
  drawBootScreen(); lastClk = millis(); drawScreen();
}

void loop() {
  unsigned long now = millis();
  if (now - lastClk >= 60000UL) {
    lastClk = now;
    if (++mn >= 60) { mn = 0; if (++hr >= 24) { hr = 0; if (++dtDay > 31) { dtDay = 1; if (++dtMonth > 12) { dtMonth = 1; dtYear++; } } } }
    if (!screenOff) drawClock();
  }
  if (tRun && (long)(now - tEndMs) >= 0) { tRun = false; tRemainMs = 0; tTimeUp = true; if (!screenOff) drawScreen(); }
  pollTouch(now);
}