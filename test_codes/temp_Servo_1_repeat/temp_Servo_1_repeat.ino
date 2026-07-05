#include <Servo.h>

Servo pan;

int panPos = 90;    // 현재 각도
int panDir = 1;     // 방향

void setup() {

  pan.attach(9);
  pan.write(90);
  delay(800);
}

void loop() {

  // ❗ 변경 시작 (위 3줄 포함)
  pan.write(panPos);     // 현재 위치로 이동
  delay(40);             // 기본 이동 속도 유지

  panPos += panDir;      // 1도씩 이동
  // ❗ 변경: 끝점에서 잠깐 멈춰서 떨림 방지
  if (panPos >= 130) { panPos = 130; panDir = -1; delay(120); }  // ❗
  if (panPos <= 50)  { panPos = 50;  panDir = 1;  delay(120); }  // ❗
  // ❗ 변경 끝 (아래 3줄 포함)

}
