#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pca_updown  = Adafruit_PWMServoDriver(0x40);
Adafruit_PWMServoDriver pca_leftright = Adafruit_PWMServoDriver(0x41);

#define SERVO_MIN 150
#define SERVO_MAX 600
#define RANGE 30
#define DEADBAND 2

// -------------------------------
// 팬틸트 좌표 (현재는 사용 안 함, 그대로 유지)
// -------------------------------
int ptX[16] = {
  90,230,370,510,
  90,230,370,510,
  90,230,370,510,
  90,230,370,510
};
int ptY[16] = {
  90,90,90,90,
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

float curPan[16], curTilt[16];
int lastPan[16], lastTilt[16];

// -------------------------------
// Wave mode 그룹
// -------------------------------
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

// 파동 시간 변수
unsigned long t_start = 0;

int angleToPulse(int ang){
  return map(ang,0,180,SERVO_MIN,SERVO_MAX);
}

void setup(){
  Serial.begin(9600);
  pca_updown.begin();
  pca_leftright.begin();
  pca_updown.setPWMFreq(50);
  pca_leftright.setPWMFreq(50);

  for(int i=0;i<16;i++){
    curPan[i] = basePan[i];
    curTilt[i] = baseTilt[i];
    lastPan[i] = -999;
    lastTilt[i] = -999;
  }

  // ❗ 변경 시작 (위 3줄 포함)
  // 초기 기준각도로 한 번 모두 세팅
  for(int i=0;i<16;i++){
    pca_leftright.setPWM(i, 0, angleToPulse(basePan[i]));
    pca_updown.setPWM(i, 0, angleToPulse(baseTilt[i]));
  }
  t_start = millis();
  // ❗ 변경 끝 (아래 3줄 포함)
}

// ------------------------------------
// ★ WAVE MODE 동작 (항상 실행)
// ------------------------------------
void waveMode(){
  // ❗ 변경 시작 (위 3줄 포함)
  float timeSec = (millis() - t_start) / 1000.0;   // 초 단위 시간
  float speed   = 1.5;                             // wave 속도
  float ampPan  = 10;                              // 좌우 흔들림 최대
  float ampTilt = 4;                               // 상하 흔들림 최대
  // ❗ 변경 끝 (아래 3줄 포함)

  for(int g=0; g<7; g++){
    float phase = g * 0.6;   // 그룹 간 위상차

    for(int k=0; k<waveGroupSize[g]; k++){
      int id = waveGroup[g][k];
      if(id < 0) continue;

      float wave = sin(timeSec * speed + phase);

      int targetPan  = basePan[id]  + (int)(wave * ampPan);
      int targetTilt = baseTilt[id] + (int)(wave * ampTilt);

      // 출력 제한 ±30도
      if(targetPan < basePan[id] - RANGE) targetPan = basePan[id] - RANGE;
      if(targetPan > basePan[id] + RANGE) targetPan = basePan[id] + RANGE;
      if(targetTilt < baseTilt[id] - RANGE) targetTilt = baseTilt[id] - RANGE;
      if(targetTilt > baseTilt[id] + RANGE) targetTilt = baseTilt[id] + RANGE;

      // 외형 smoothing
      curPan[id]  += (targetPan  - curPan[id]) * 0.1;
      curTilt[id] += (targetTilt - curTilt[id]) * 0.1;

      int panInt  = (int)curPan[id];
      int tiltInt = (int)curTilt[id];

      if(abs(lastPan[id] - panInt) > DEADBAND){
        pca_leftright.setPWM(id,0,angleToPulse(panInt));
        lastPan[id] = panInt;
      }
      if(abs(lastTilt[id] - tiltInt) > DEADBAND){
        pca_updown.setPWM(id,0,angleToPulse(tiltInt));
        lastTilt[id] = tiltInt;
      }
    }
  }
}

void loop(){
  // ❗ 변경 시작 (위 3줄 포함)
  // 항상 파도타기 모드 실행
  waveMode();
  // ❗ 변경 끝 (아래 3줄 포함)

  delay(20);
}
