#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_PWMServoDriver.h>
#include "BH1750.h"

// ----------------------------------------------------
// LCD & 조이스틱 입력
// ----------------------------------------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define JOY_X   A0
#define JOY_Y   A1
#define JOY_BTN 2

// ----------------------------------------------------
// PCA9685 – PAN/TILT
// ----------------------------------------------------
Adafruit_PWMServoDriver pca_updown(0x40);      // 상하
Adafruit_PWMServoDriver pca_leftright(0x41);   // 좌우

#define SERVO_MIN 150
#define SERVO_MAX 600
#define RANGE     30
#define DEADBAND  2

int angleToPulse(int ang) {
  return map(ang, 0, 180, SERVO_MIN, SERVO_MAX);
}

// ----------------------------------------------------
// 16개 팬틸트 좌표 (0~600 공간상의 위치)
// ----------------------------------------------------
int ptX[16] = {
  90, 230, 370, 510,
  90, 230, 370, 510,
  90, 230, 370, 510,
  90, 230, 370, 510
};
int ptY[16] = {
  90,  90,  90,  90,
  230,230,230,230,
  370,370,370,370,
  510,510,510,510
};

// ----------------------------------------------------
// 기준 각도 (정면 기준)
// ----------------------------------------------------
int baseTilt[16] = {
  68,75,70,79,
  61,76,95,80,
  83,61,85,69,
  63,63,69,100
};

int basePan[16] = {
  75,80,82,93,
  82,76,114,98,
  120,92,110,97,
  82,78,100,118
};

float curPan[16]  = {0};
float curTilt[16] = {0};
int   lastPan[16] = {0};
int   lastTilt[16]= {0};

// ----------------------------------------------------
// 모드 정의
// ----------------------------------------------------
#define MODE_MENU    0
#define MODE_LIGHT   1
#define MODE_JOY     2
#define MODE_WAVE    3
#define MODE_EXIT    4

int MODE = MODE_MENU;

const char* menu_items[] = {
  "LIGHT MODE",
  "JOY MODE",
  "WAVE MODE",
  "EXIT SYSTEM"
};
int cursor = 0;    // 0~3

// ----------------------------------------------------
// BH1750 + TCA (LIGHT MODE용)
// ----------------------------------------------------
BH1750 lightMeter;
#define TCA_ADDR 0x70

float baseLux[4];
unsigned long lastLuxPrint = 0;

void tcaSelect(uint8_t ch){
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

float readLux(int ch){
  tcaSelect(ch);
  delay(3);
  return lightMeter.readLightLevel();
}

// ----------------------------------------------------
// WAVE MODE 설정
// ----------------------------------------------------
int waveGroup[7][4] = {
  {0, -1,-1,-1},
  {1,4,-1,-1},
  {2,5,8,-1},
  {3,6,9,12},
  {7,10,13,-1},
  {11,14,-1,-1},
  {15,-1,-1,-1}
};
int waveGroupSize[7] = {1,2,3,4,3,2,1};
unsigned long waveStart = 0;

// ----------------------------------------------------
// 공통: 모든 서보 기준각도로 초기화
// ----------------------------------------------------
void resetServos() {
  for (int i = 0; i < 16; i++) {
    curPan[i]  = basePan[i];
    curTilt[i] = baseTilt[i];
    lastPan[i]  = -999;
    lastTilt[i] = -999;

    pca_leftright.setPWM(i, 0, angleToPulse(basePan[i]));
    pca_updown.setPWM(i, 0, angleToPulse(baseTilt[i]));
  }
}

// ----------------------------------------------------
// LCD 메뉴 표시
// ----------------------------------------------------
void drawMenu() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("> ");
  lcd.print(menu_items[cursor]);

  lcd.setCursor(0, 1);
  lcd.print("Btn:Select  ->Next");
}

// ----------------------------------------------------
// JOY MODE (좌표 LCD 출력 포함)
// ----------------------------------------------------
void runJoystickMode() {

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("JOY MODE");
  lcd.setCursor(0,1);
  lcd.print("Btn:Exit");

  while (true) {

    int rawX = analogRead(JOY_X);
    int rawY = analogRead(JOY_Y);

    int Cx = map(rawX, 0, 1023, 0, 600);
    int Cy = map(rawY, 0, 1023, 0, 600);

    // LCD 좌표 표시
    lcd.setCursor(0,0);
    lcd.print("Cx:");
    lcd.print(Cx);
    lcd.print(" Cy:");
    lcd.print(Cy);
    lcd.print("   ");

    lcd.setCursor(0,1);
    lcd.print("JOY MODE Btn:Exit");

    float alpha = 0.10;

    for (int i = 0; i < 16; i++) {

      int dx = Cx - ptX[i];
      int dy = Cy - ptY[i];

      int offsetPan  = map(dx, -600, 600, -RANGE, RANGE);
      int offsetTilt = map(dy, -600, 600, -RANGE, RANGE);

      int targetPan  = basePan[i]  + offsetPan;
      int targetTilt = baseTilt[i] + offsetTilt;

      curPan[i]  = curPan[i]  + (targetPan  - curPan[i])  * alpha;
      curTilt[i] = curTilt[i] + (targetTilt - curTilt[i]) * alpha;

      int sp = (int)curPan[i];
      int st = (int)curTilt[i];

      if (abs(lastTilt[i] - st) > DEADBAND) {
        pca_updown.setPWM(i, 0, angleToPulse(st));
        lastTilt[i] = st;
      }

      if (abs(lastPan[i] - sp) > DEADBAND) {
        pca_leftright.setPWM(i, 0, angleToPulse(sp));
        lastPan[i] = sp;
      }
    }

    if (digitalRead(JOY_BTN) == LOW) {
      delay(300);
      resetServos();
      MODE = MODE_MENU;
      drawMenu();
      return;
    }

    delay(40);
  }
}

// ----------------------------------------------------
// LIGHT MODE (LCD 중심 좌표 출력 포함)
// ----------------------------------------------------
void runLightMode() {
  static bool inited = false;
  if (!inited) {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("LIGHT MODE");
    lcd.setCursor(0,1);
    lcd.print("Btn:Exit");
    inited = true;
  }

  float l[4];
  for (int i = 0; i < 4; i++) {
    l[i] = readLux(i);
  }

  float a = l[0] - baseLux[0]; if (a < 0) a = 0;
  float b = l[1] - baseLux[1]; if (b < 0) b = 0;
  float c = l[2] - baseLux[2]; if (c < 0) c = 0;
  float d = l[3] - baseLux[3]; if (d < 0) d = 0;

  float total = a + b + c + d;
  if (total < 1) total = 1;

  float wx = (b + c) / total;
  float wy = (c + d) / total;

  int Cx = (int)(wx * 600.0);
  int Cy = (int)(wy * 600.0);

  lcd.setCursor(0,0);
  lcd.print("Cx:");
  lcd.print(Cx);
  lcd.print(" Cy:");
  lcd.print(Cy);
  lcd.print("   ");

  lcd.setCursor(0,1);
  lcd.print("Btn:Exit");

  float alpha = 0.10;

  for (int i = 0; i < 16; i++) {
    int dx = Cx - ptX[i];
    int dy = Cy - ptY[i];

    int offsetPan  = map(dx, -600, 600, -RANGE, RANGE);
    int offsetTilt = map(dy, -600, 600, -RANGE, RANGE);

    int targetPan  = basePan[i]  + offsetPan;
    int targetTilt = baseTilt[i] + offsetTilt;

    curPan[i]  += (targetPan  - curPan[i])  * alpha;
    curTilt[i] += (targetTilt - curTilt[i]) * alpha;

    int p = (int)curPan[i];
    int t = (int)curTilt[i];

    if (abs(lastPan[i] - p) > DEADBAND) {
      pca_leftright.setPWM(i, 0, angleToPulse(p));
      lastPan[i] = p;
    }
    if (abs(lastTilt[i] - t) > DEADBAND) {
      pca_updown.setPWM(i, 0, angleToPulse(t));
      lastTilt[i] = t;
    }
  }

  if (digitalRead(JOY_BTN) == LOW) {
    delay(300);
    resetServos();
    MODE = MODE_MENU;
    drawMenu();
    inited = false;
    return;
  }

  delay(40);
}

// ----------------------------------------------------
// WAVE MODE
// ----------------------------------------------------
void runWaveMode() {

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("WAVE MODE");
  lcd.setCursor(0,1);
  lcd.print("Btn:Exit");

  while (true) {

    float t = (millis() - waveStart) / 1000.0;
    float speed   = 1.5;
    float ampPan  = 10;
    float ampTilt = 4;

    for (int g = 0; g < 7; g++) {
      float phase = g * 0.6;

      for (int k = 0; k < waveGroupSize[g]; k++) {
        int id = waveGroup[g][k];
        if (id < 0) continue;

        float wave = sin(t * speed + phase);

        int targetPan  = basePan[id]  + (int)(wave * ampPan);
        int targetTilt = baseTilt[id] + (int)(wave * ampTilt);

        if (targetPan  < basePan[id]  - RANGE) targetPan  = basePan[id]  - RANGE;
        if (targetPan  > basePan[id]  + RANGE) targetPan  = basePan[id]  + RANGE;
        if (targetTilt < baseTilt[id] - RANGE) targetTilt = baseTilt[id] - RANGE;
        if (targetTilt > baseTilt[id] + RANGE) targetTilt = baseTilt[id] + RANGE;

        curPan[id]  += (targetPan  - curPan[id])  * 0.1;
        curTilt[id] += (targetTilt - curTilt[id]) * 0.1;

        int panInt  = (int)curPan[id];
        int tiltInt = (int)curTilt[id];

        pca_leftright.setPWM(id, 0, angleToPulse(panInt));
        pca_updown.setPWM(id, 0, angleToPulse(tiltInt));
      }
    }

    if (digitalRead(JOY_BTN) == LOW) {
      delay(300);
      resetServos();
      MODE = MODE_MENU;
      drawMenu();
      return;
    }

    delay(20);
  }
}

// ----------------------------------------------------
// EXIT SYSTEM
// ----------------------------------------------------
void runExitSystem() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("System Off");
  lcd.setCursor(0,1);
  lcd.print("Reboot to start");

  resetServos();

  while (true) { delay(1000); }
}

// ----------------------------------------------------
// SETUP
// ----------------------------------------------------
void setup() {
  Serial.begin(9600);
  Wire.begin();

  lcd.init();
  lcd.backlight();
  pinMode(JOY_BTN, INPUT_PULLUP);

  pca_updown.begin();
  pca_leftright.begin();
  pca_updown.setPWMFreq(50);
  pca_leftright.setPWMFreq(50);

  resetServos();

  for (int ch = 0; ch < 4; ch++) {
    tcaSelect(ch);
    delay(10);
    lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
  }

  float sum[4] = {0,0,0,0};
  int   count = 0;
  unsigned long t0 = millis();
  while (millis() - t0 < 5000) {
    for (int i = 0; i < 4; i++) sum[i] += readLux(i);
    count++;
    delay(30);
  }
  for (int i = 0; i < 4; i++) baseLux[i] = sum[i] / (float)count;

  waveStart = millis();
  drawMenu();
}

// ----------------------------------------------------
// LOOP
// ----------------------------------------------------
void loop() {

  if (MODE == MODE_MENU) {

    int x = analogRead(JOY_X);
    int btn = digitalRead(JOY_BTN);

    if (x > 800) {
      cursor++;
      if (cursor > 3) cursor = 0;
      drawMenu();
      delay(200);
    }
    if (x < 200) {
      cursor--;
      if (cursor < 0) cursor = 3;
      drawMenu();
      delay(200);
    }

    if (btn == LOW) {
      delay(300);
      if (cursor == 0) MODE = MODE_LIGHT;
      if (cursor == 1) MODE = MODE_JOY;
      if (cursor == 2) MODE = MODE_WAVE;
      if (cursor == 3) MODE = MODE_EXIT;

      if (MODE == MODE_LIGHT) {
        lcd.clear(); lcd.setCursor(0,0); lcd.print("LIGHT MODE"); delay(300);
      }
      if (MODE == MODE_JOY) {
        lcd.clear(); lcd.setCursor(0,0); lcd.print("JOY MODE"); delay(300);
      }
      if (MODE == MODE_WAVE) {
        lcd.clear(); lcd.setCursor(0,0); lcd.print("WAVE MODE"); delay(300);
      }
      if (MODE == MODE_EXIT) {
        runExitSystem();
      }
    }

    return;
  }

  if (MODE == MODE_LIGHT) { runLightMode(); return; }
  if (MODE == MODE_JOY)   { runJoystickMode(); return; }
  if (MODE == MODE_WAVE)  { runWaveMode();   return; }
}
