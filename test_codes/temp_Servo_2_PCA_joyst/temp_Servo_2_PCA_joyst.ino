#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define SERVO_MIN 150
#define SERVO_MAX 600
#define DEADBAND 2

#define JOY_X A0
#define JOY_Y A1

// 팬틸트 XY 좌표
int ptX[2] = { 300, 300 };
int ptY[2] = { 510, 300 };

// 정면 각도
int basePan[2]  = { 80, 75 };
int baseTilt[2] = { 60, 70 };

#define RANGE 30

float curPan[2]  = {0,0};
float curTilt[2] = {0,0};

int lastPan[2]  = {0,0};
int lastTilt[2] = {0,0};

int angleToPulse(int ang) {
    return map(ang, 0, 180, SERVO_MIN, SERVO_MAX);
}

void setup() {
    Serial.begin(9600);
    pwm.begin();
    pwm.setPWMFreq(50);
    delay(300);
}

void loop() {

    int rawX = analogRead(JOY_X);
    int rawY = analogRead(JOY_Y);

    // ❗ 변경 시작 (위 3줄 포함)
    // 조이스틱 XY → 좌표 0~600 (좌상 0,0)
    int Cx = map(rawX, 0, 1023, 0, 600);
    int Cy = map(rawY, 0, 1023, 0, 600);
    // ❗ 변경 끝 (아래 3줄 포함)

    float alpha = 0.10;

    for (int i = 0; i < 2; i++) {

        // ❗ 변경 시작 (위 3줄 포함)
        // dx, dy 범위도 0~600 기준
        int dx = Cx - ptX[i];
        int dy = Cy - ptY[i];
        // ❗ 변경 끝 (아래 3줄 포함)

        // ❗ 변경 시작 (위 3줄 포함)
        // map 입력 범위 -600 ~ 600으로 확장
        int offsetPan  = map(dx, -600, 600, -RANGE, RANGE);
        int offsetTilt = map(dy, -600, 600, -RANGE, RANGE);
        // ❗ 변경 끝 (아래 3줄 포함)

        int targetPan  = basePan[i]  + offsetPan;
        int targetTilt = baseTilt[i] + offsetTilt;

        curPan[i]  = curPan[i]  + (targetPan  - curPan[i])  * alpha;
        curTilt[i] = curTilt[i] + (targetTilt - curTilt[i]) * alpha;

        int sp = (int)curPan[i];
        int st = (int)curTilt[i];

        if (abs(lastPan[i] - sp) > DEADBAND) {
            pwm.setPWM(i*2, 0, angleToPulse(sp));
            lastPan[i] = sp;
        }

        if (abs(lastTilt[i] - st) > DEADBAND) {
            pwm.setPWM(i*2 + 1, 0, angleToPulse(st));
            lastTilt[i] = st;
        }
    }

    Serial.print("C=(");
    Serial.print(Cx);
    Serial.print(",");
    Serial.print(Cy);
    Serial.print(")");

    Serial.print(" | PT1(P,T)=");
    Serial.print((int)curPan[0]);
    Serial.print(",");
    Serial.print((int)curTilt[0]);

    Serial.print("  PT2(P,T)=");
    Serial.print((int)curPan[1]);
    Serial.print(",");
    Serial.println((int)curTilt[1]);

    delay(40);
}
