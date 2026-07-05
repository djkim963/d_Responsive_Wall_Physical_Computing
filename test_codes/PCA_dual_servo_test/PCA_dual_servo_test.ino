#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// ❗ 변경 시작 (위 3줄 포함)
// PCA 두 개 (0번: 0x40, 1번: 0x41)
Adafruit_PWMServoDriver pca0 = Adafruit_PWMServoDriver(0x40);
Adafruit_PWMServoDriver pca1 = Adafruit_PWMServoDriver(0x41);
// ❗ 변경 끝 (아래 3줄 포함)

#define SERVO_MIN 150
#define SERVO_MAX 600

int angleToPulse(int ang) {
    return map(ang, 0, 180, SERVO_MIN, SERVO_MAX);
}

void setup() {
    Serial.begin(9600);
    Serial.println("형식: <PCA번호> <채널번호> <각도>");
    Serial.println("예: 0 0 35   또는   1 15 120");

    // ❗ 변경 시작 (위 3줄 포함)
    pca0.begin();
    pca0.setPWMFreq(50);

    pca1.begin();
    pca1.setPWMFreq(50);
    // ❗ 변경 끝 (아래 3줄 포함)

    delay(300);
}

void loop() {
    if (Serial.available()) {

        int pcaNum = Serial.parseInt();   // 0 또는 1
        int ch     = Serial.parseInt();   // 0~15
        int ang    = Serial.parseInt();   // 0~180

        if (pcaNum == 0) {
            if (ch >= 0 && ch <= 15 && ang >= 0 && ang <= 180) {
                // ❗ 변경 시작 (위 3줄 포함)
                pca0.setPWM(ch, 0, angleToPulse(ang));
                Serial.print("[PCA0] CH ");
                // ❗ 변경 끝 (아래 3줄 포함)
                Serial.print(ch);
                Serial.print(" → ");
                Serial.print(ang);
                Serial.println("도");
            }
        }

        if (pcaNum == 1) {
            if (ch >= 0 && ch <= 15 && ang >= 0 && ang <= 180) {
                // ❗ 변경 시작 (위 3줄 포함)
                pca1.setPWM(ch, 0, angleToPulse(ang));
                Serial.print("[PCA1] CH ");
                // ❗ 변경 끝 (아래 3줄 포함)
                Serial.print(ch);
                Serial.print(" → ");
                Serial.print(ang);
                Serial.println("도");
            }
        }

        while (Serial.available()) Serial.read();
    }
}
