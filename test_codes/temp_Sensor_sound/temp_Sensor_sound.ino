#include <Arduino.h>

#define MIC_PIN A0

int baseNoise = 300;       // 자동 업데이트됨
int threshold = 320;       // 사용 안 해도 됨. 일단 유지.

int smoothMic() {
  long sum = 0;
  const int N = 10;        // 말소리용: 크게 안정화

  for (int i = 0; i < N; i++) {
    sum += analogRead(MIC_PIN);
    delayMicroseconds(200);
  }
  return sum / N;
}

void updateNoiseFloor(int val) {
  // 말소리는 천천히 변하므로 baseNoise는 매우 느리게 업데이트
  baseNoise = (baseNoise * 19 + val) / 20;   // 느린 EMA
}

void setup() {
  Serial.begin(9600);
}

void loop() {
  int cur = smoothMic();          // 현재 마이크 값
  updateNoiseFloor(cur);          // 환경 소음 추적
  int voiceLevel = cur - baseNoise;   // 말소리의 실제 세기 (가장 중요!)

  // ★ Serial Plotter용 '이름: 값' 출력 형식
  Serial.print("cur:");
  Serial.print(cur);
  Serial.print(" ");

  Serial.print("base:");
  Serial.print(baseNoise);
  Serial.print(" ");

  Serial.print("voiceLevel:");
  Serial.println(voiceLevel);

  delay(50);
}
