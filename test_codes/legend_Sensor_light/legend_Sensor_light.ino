#include <Wire.h>
#include "BH1750.h"
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pca_updown  = Adafruit_PWMServoDriver(0x40);
Adafruit_PWMServoDriver pca_leftright = Adafruit_PWMServoDriver(0x41);

BH1750 lightMeter;
#define TCA 0x70

#define SERVO_MIN 150
#define SERVO_MAX 600
#define DEADBAND 2
#define RANGE 30

// -------------------------------
// 팬틸트 좌표
// -------------------------------
int ptX[16] = {
  90,230,370,510,
  90,230,370,510,
  90,230,370,510,
  90,230,370,510
};
int ptY[16] = {
  90, 90, 90, 90,
  230,230,230,230,
  370,370,370,370,
  510,510,510,510
};

// -------------------------------
// 기준 각도
// -------------------------------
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

float curPan[16];
float curTilt[16];
int lastPan[16];
int lastTilt[16];

float baseLux[4];
unsigned long lastPrint = 0;

// ------------------------------
int angleToPulse(int ang){
  return map(ang,0,180,SERVO_MIN,SERVO_MAX);
}

void tcaSelect(uint8_t ch){
  Wire.beginTransmission(TCA);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

float readLux(int ch){
  tcaSelect(ch);
  delay(3);
  return lightMeter.readLightLevel();
}
// ------------------------------

void setup(){
  Serial.begin(9600);
  Wire.begin();

  pca_updown.begin();
  pca_leftright.begin();
  pca_updown.setPWMFreq(50);
  pca_leftright.setPWMFreq(50);

  for(int ch = 0; ch < 4; ch++){
    tcaSelect(ch);
    delay(5);
    lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
    delay(10);
  }

  // -----------------------------
  // 5초 baseline
  // -----------------------------
  Serial.println("▶ baseline 학습 중…");

  float sum[4] = {0,0,0,0};
  unsigned long t0 = millis();

  int count = 0;
  while(millis() - t0 < 5000){
    for(int i=0;i<4;i++){
      sum[i] += readLux(i);
    }
    count++;
    delay(30);
  }

  for(int i=0;i<4;i++){
    baseLux[i] = sum[i] / count;
  }

  Serial.println("▶ baseline 완료");
  Serial.print("BASE: ");
  Serial.print(baseLux[0]); Serial.print("  ");
  Serial.print(baseLux[1]); Serial.print("  ");
  Serial.print(baseLux[2]); Serial.print("  ");
  Serial.println(baseLux[3]);

  for(int i=0;i<16;i++){
    curPan[i] = basePan[i];
    curTilt[i] = baseTilt[i];
    lastPan[i] = lastTilt[i] = -999;
  }
}

// =======================================================
//              ★ 중심 좌표 계산 알고리즘 ★
//  a,b,c,d 를 기반으로 → wx, wy 만들고 → Cx,Cy = 0~600
// =======================================================
void loop(){

  float l[4];
  for(int i=0;i<4;i++){
    l[i] = readLux(i);
  }

  // baseline 제거, 음수 제거
  float a = l[0] - baseLux[0]; if(a < 0) a = 0;
  float b = l[1] - baseLux[1]; if(b < 0) b = 0;
  float c = l[2] - baseLux[2]; if(c < 0) c = 0;
  float d = l[3] - baseLux[3]; if(d < 0) d = 0;

  float total = a + b + c + d;
  if(total < 1) total = 1;

  // 방향 비율 계산 (조이스틱 변환)
  float wx = (b + c) / total;  // 오른쪽 비율
  float wy = (c + d) / total;  // 아래쪽 비율

  int Cx = wx * 600.0;
  int Cy = wy * 600.0;

  // -----------------------------
  // 출력
  // -----------------------------
  if(millis() - lastPrint > 1000){
    lastPrint = millis();
    Serial.print("Lux: ");
    Serial.print(l[0]); Serial.print("  ");
    Serial.print(l[1]); Serial.print("  ");
    Serial.print(l[2]); Serial.print("  ");
    Serial.print(l[3]);

    Serial.print("   | Center = ");
    Serial.print(Cx); Serial.print(", ");
    Serial.println(Cy);
  }

  // -----------------------------
  // 16 팬틸트 회전 (조이스틱 버전과 완전 동일)
  // -----------------------------
  float alpha = 0.10;

  for(int i=0;i<16;i++){
    int dx = Cx - ptX[i];
    int dy = Cy - ptY[i];

    int offsetPan  = map(dx, -600,600, -RANGE, RANGE);
    int offsetTilt = map(dy, -600,600, -RANGE, RANGE);

    int targetPan  = basePan[i]  + offsetPan;
    int targetTilt = baseTilt[i] + offsetTilt;

    curPan[i]  += (targetPan  - curPan[i])  * alpha;
    curTilt[i] += (targetTilt - curTilt[i]) * alpha;

    int p = (int)curPan[i];
    int t = (int)curTilt[i];

    if(abs(lastPan[i] - p) > DEADBAND){
      pca_leftright.setPWM(i, 0, angleToPulse(p));
      lastPan[i] = p;
    }
    if(abs(lastTilt[i] - t) > DEADBAND){
      pca_updown.setPWM(i, 0, angleToPulse(t));
      lastTilt[i] = t;
    }
  }

  delay(40);
}
