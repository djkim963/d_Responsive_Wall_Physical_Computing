#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_PWMServoDriver.h>
#include "BH1750.h"


// ----------------------------------------------------
// LCD & 조이스틱 입력
// ----------------------------------------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);
#define JOY_X A0
#define JOY_Y A1
#define JOY_BTN 2

// ----------------------------------------------------
// 매뉴
// ----------------------------------------------------
#define MODE_MENU 0
#define MODE_LIGHT 1
#define MODE_JOY 2
#define MODE_WAVE 3
#define MODE_EXIT 4

int MODE = MODE_MENU;

const char* menu_items[] = {
  "LIGHT MODE",
  "JOYSTICK MODE",
  "WAVE MODE",
  "EXIT SYSTEM"
};
int cursor = 0;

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
// PCA9685 – PAN/TILT
// ----------------------------------------------------
Adafruit_PWMServoDriver pca_updown(0x40);
Adafruit_PWMServoDriver pca_leftright(0x41);

//통용 0~180eh pwm값 
#define SERVO_MIN 150     //0도
#define SERVO_MAX 600     //180도
#define RANGE 40
#define DEADBAND 2    //서보 안정화 : 2도

int angleToPulse(int ang) {
  return map(ang, 0, 180, SERVO_MIN, SERVO_MAX);
}

// ----------------------------------------------------
int ptX[16] = {
  90, 230, 370, 510,
  90, 230, 370, 510,
  90, 230, 370, 510,
  90, 230, 370, 510
};
int ptY[16] = {
  90, 90, 90, 90,
  230, 230, 230, 230,
  370, 370, 370, 370,
  510, 510, 510, 510
};

// ----------------------------------------------------
int baseTilt[16] = {
  68, 73, 70, 80,
  64, 74, 68, 74,
  83, 64, 85, 65,
  61, 63, 71, 100
};

int basePan[16] = {
  75, 80, 85, 96,
  82, 76, 103, 101,
  120, 90, 110, 95,
  82, 80, 100, 120
};

float curPan[16] = { 0 };
float curTilt[16] = { 0 };
int lastPan[16] = { 0 };
int lastTilt[16] = { 0 };



// ----------------------------------------------------
void resetServos() {
  for (int i = 0; i < 16; i++) {
    curPan[i] = basePan[i];
    curTilt[i] = baseTilt[i];
    lastPan[i] = -999;
    lastTilt[i] = -999;

    pca_leftright.setPWM(i, 0, angleToPulse(basePan[i]));
    pca_updown.setPWM(i, 0, angleToPulse(baseTilt[i]));
  }
}

// ----------------------------------------------------
// LIGHT_MODE
// ----------------------------------------------------
BH1750 lightMeter;
#define TCA_ADDR 0x70

float baseLux[4];
unsigned long lastLuxPrint = 0;

void tcaSelect(uint8_t ch) {
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

float readLux(int ch) {
  tcaSelect(ch);
  delay(3);
  return lightMeter.readLightLevel();
}

// ----------------------------------------------------
void runLightMode() {

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("LIGHT MODE");
  lcd.setCursor(0, 1);
  lcd.print("Learning...");

  // 4채널 × 1.25초 학습 
  float sum[4] = {0,0,0,0};
  int count[4] = {0,0,0,0};
  for (int ch = 0; ch < 4; ch++) {
    unsigned long t0 = millis();
    while (millis() - t0 < 1250) {
      float v = readLux(ch);
      sum[ch] += v;
      count[ch]++;
      delay(20);
    }
    baseLux[ch] = sum[ch] / (float)count[ch];
  }


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("LIGHT MODE");
  lcd.setCursor(0, 1);
  lcd.print("Btn:Exit");

  while (true) {

    float l[4];
    for (int i = 0; i < 4; i++) l[i] = readLux(i);


    // 상대 변화량(diff) 계산
    float diff[4];
    for (int i = 0; i < 4; i++) {
      diff[i] = l[i] - baseLux[i];
      if (diff[i] < 0) diff[i] = 0;   // 음수 제거
    }

    // 변화가 너무 적으면 중앙 고정
    float totalDiff = diff[0] + diff[1] + diff[2] + diff[3];
    int Cx, Cy;

    if (totalDiff < 5) {     // 변화가 거의 없으면 중앙 300,300 좌표로 고정
      Cx = 300;
      Cy = 300;
    } 
    else {
      // 센서 좌표 기반 무게중심 계산
      float w0 = diff[0];
      float w1 = diff[1];
      float w2 = diff[2];
      float w3 = diff[3];

      float Wx = w0*0 + w1*600 + w2*600 + w3*0;
      float Wy = w0*0 + w1*0   + w2*600 + w3*600;

      Cx = (int)(Wx / totalDiff);
      Cy = (int)(Wy / totalDiff);
    }


    lcd.setCursor(0, 0);
    lcd.print("Cx:");
    lcd.print(Cx);
    lcd.print(" Cy:");
    lcd.print(Cy);
    lcd.print("   ");

    lcd.setCursor(0, 1);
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
      return;
    }

    delay(40);
  }
}


// ----------------------------------------------------
void runJoystickMode() {

  while (true) {

    int rawX = analogRead(JOY_X);
    int rawY = analogRead(JOY_Y);

    int Cx = map(rawX, 0, 1023, 0, 600);
    int Cy = map(rawY, 0, 1023, 0, 600);

    lcd.setCursor(0, 0);
    lcd.print("Cx:");
    lcd.print(Cx);
    lcd.print(" Cy:");
    lcd.print(Cy);
    lcd.print("   ");

    lcd.setCursor(0, 1);
    lcd.print("Btn:Exit");

    float alpha = 0.10;

    for (int i = 0; i < 16; i++) {

      int dx = Cx - ptX[i];
      int dy = Cy - ptY[i];

      int offsetPan = map(dx, -600, 600, -RANGE, RANGE);
      int offsetTilt = map(dy, -600, 600, -RANGE, RANGE);

      int targetPan = basePan[i] + offsetPan;
      int targetTilt = baseTilt[i] + offsetTilt;

      curPan[i] = curPan[i] + (targetPan - curPan[i]) * alpha;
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
// WAVE MODE + 거리 표시 + 거리 기반 속도 조절
// ----------------------------------------------------

// 초음파 센서
#define TRIG_PIN 7
#define ECHO_PIN 6

long readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 25000);
  if (duration == 0) return -1;

  long dist = duration * 0.034 / 2;
  return dist;
}

// ----------------------------------------------------
int waveGroup[7][4] = {
  { 0, -1, -1, -1 },
  { 1, 4, -1, -1 },
  { 2, 5, 8, -1 },
  { 3, 6, 9, 12 },
  { 7, 10, 13, -1 },
  { 11, 14, -1, -1 },
  { 15, -1, -1, -1 }
};
int waveGroupSize[7] = { 1, 2, 3, 4, 3, 2, 1 };
unsigned long waveStart = 0;


// ----------------------------------------------------
void runWaveMode() {

  //waveStart = millis();   //초기화              //////////////////////////////////////////////////////////
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WAVE MODE");
  lcd.setCursor(0, 1);
  lcd.print("Btn:Exit");

  while (true) {

    long dist = readDistance();
    if (dist < 0) dist = 50;

    float speed = 0.7 + (50 - constrain(dist, 10, 50)) * 0.12;

    lcd.setCursor(0, 1);
    lcd.print("Btn:Exit  Dist:");
    lcd.print(dist);
    lcd.print("cm ");

    float t = (millis() - waveStart) / 1000.0;
    float ampPan  = 22;   // 좌우 
    float ampTilt = 10;    // 상하 

    for (int g = 0; g < 7; g++) {
      float phase = g * 0.6;    //그룹별 동기화, 그룹마다 움직이는 시간 다르게

      for (int k = 0; k < waveGroupSize[g]; k++) {
        int id = waveGroup[g][k];
        if (id < 0) continue;

        float wave = sin(t * speed + phase);

        int targetPan = basePan[id] + (int)(wave * ampPan);
        int targetTilt = baseTilt[id] + (int)(wave * ampTilt);

        if (targetPan < basePan[id] - RANGE) targetPan = basePan[id] - RANGE;
        if (targetPan > basePan[id] + RANGE) targetPan = basePan[id] + RANGE;
        if (targetTilt < baseTilt[id] - RANGE) targetTilt = baseTilt[id] - RANGE;
        if (targetTilt > baseTilt[id] + RANGE) targetTilt = baseTilt[id] + RANGE;

        curPan[id] += (targetPan - curPan[id]) * 0.1;
        curTilt[id] += (targetTilt - curTilt[id]) * 0.1;

        int panInt = (int)curPan[id];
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
void runExitSystem() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Off");
  lcd.setCursor(0, 1);
  lcd.print("Reboot to start");

  resetServos();

  while (true) { delay(1000); }
}



// ----------------------------------------------------
// ----------------------------------------------------
// ----------------------------------------------------

void setup() {
  Serial.begin(9600);
  Wire.begin();

  lcd.init();
  lcd.backlight();
  pinMode(JOY_BTN, INPUT_PULLUP);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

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

  // light 모드 선택할 때마다 안정화하는 것으로 수정
  // float sum[4] = {0,0,0,0};
  // int   count = 0;
  // unsigned long t0 = millis();
  // while (millis() - t0 < 5000) {
  //   for (int i = 0; i < 4; i++) sum[i] += readLux(i);
  //   count++;
  //   delay(30);
  // }
  // for (int i = 0; i < 4; i++) baseLux[i] = sum[i] / (float)count;

  waveStart = millis();
  drawMenu();
}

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
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LIGHT MODE");
        delay(300);
      }
      if (MODE == MODE_JOY) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("JOYSTICK MODE");
        delay(300);
      }
      if (MODE == MODE_WAVE) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("WAVE MODE");
        delay(300);
      }
      if (MODE == MODE_EXIT) {
        runExitSystem();
      }
    }

    return;
  }

  if (MODE == MODE_LIGHT) {
    runLightMode();
    return;
  }
  if (MODE == MODE_JOY) {
    runJoystickMode();
    return;
  }
  if (MODE == MODE_WAVE) {
    runWaveMode();
    return;
  }
}
