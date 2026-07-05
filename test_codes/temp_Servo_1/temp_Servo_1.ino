#include <Servo.h>

Servo s;

void flushSerial() {
  while (Serial.available()) {
    Serial.read();   // 버퍼 완전 삭제
  }
}

void setup() {
  Serial.begin(9600);
  s.attach(9);
  delay(300);

  Serial.println("각도 입력: 0~180");
  flushSerial();
}

void loop() {
  if (Serial.available()) {

    int angle = Serial.parseInt();

    // 남은 개행 문자 제거
    flushSerial();

    if (angle >= 0 && angle <= 180) {
      s.write(angle);
      Serial.print("이동 : ");
      Serial.println(angle);
    }
  }
}
