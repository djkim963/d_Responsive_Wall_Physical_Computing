#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// 조이스틱 핀
const int joyX = A0;
const int joyY = A1;
const int joyBtn = 2;

// 메뉴
const char* menu_items[] = {
  "Mode 1 : light",
  "Mode 2 : noise",
  "Mode 3 : joystick",
  "Mode 4 : turn off"
};
const int MENU_COUNT = 4;

int cursor = 0;
bool btnState = false;

// 좌표 (0~29)
int cx = 15;
int cy = 15;

// ❗──────────────────────────────────────────
// ❗ 패널 중심 4×4 정의 추가
// ❗ 위아래 포함
int px[4] = {3, 10, 17, 24};   // ❗ 추가
int py[4] = {3, 10, 17, 24};   // ❗ 추가
int n = 30;                    // ❗ 최대 각도 30도
// ❗──────────────────────────────────────────

void setup() {
  Serial.begin(9600);
  delay(300);

  lcd.init();
  lcd.backlight();
  pinMode(joyBtn, INPUT_PULLUP);

  drawMenu();
}

void drawMenu() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("> ");
  lcd.print(menu_items[cursor]);

  lcd.setCursor(0,1);
  lcd.print("Select with btn");
}

void runJoystickMode() {

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("X:15  Y:15");
  lcd.setCursor(0,1);
  lcd.print("Move joystick ");
  delay(300);

  while (true) {

    int x = analogRead(joyX);
    int y = analogRead(joyY);
    int btn = digitalRead(joyBtn);

    if (x > 750) cx++;
    if (x < 250) cx--;
    if (y > 750) cy--;
    if (y < 250) cy++;

    if (cx < 0) cx = 0;
    if (cx > 29) cx = 29;
    if (cy < 0) cy = 0;
    if (cy > 29) cy = 29;

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("X:");
    lcd.print(cx);
    lcd.print("   ");

    lcd.setCursor(0,1);
    lcd.print("Y:");
    lcd.print(cy);
    lcd.print("   ");

    // ❗────────────────────────────────────────────────────────────
    // ❗ 중심 좌표가 바뀔 때마다 16개 패널 각도 계산 + 시리얼 출력 추가
    // ❗ 위아래 3줄 포함
    Serial.println("-------- PANEL ANGLES --------");   // ❗ 추가
    for (int j = 0; j < 4; j++) {                       // ❗ 추가
      for (int i = 0; i < 4; i++) {                     // ❗ 추가

        float dx = px[i] - cx;                          // ❗ 추가
        float dy = py[j] - cy;                          // ❗ 추가

        float pan  = (dx / 29.0) * n;                   // ❗ 추가
        float tilt = (dy / 29.0) * n;                   // ❗ 추가

        // 방향 문자열
        char buf[20];                                   // ❗ 추가
        char dirX[4];                                   // ❗ 추가
        char dirY[4];                                   // ❗ 추가

        if (pan >= 0)  sprintf(dirX, "우"); else sprintf(dirX, "좌");   // ❗ 추가
        if (tilt >= 0) sprintf(dirY, "하"); else sprintf(dirY, "상");  // ❗ 추가

        sprintf(buf, "%s%d, %s%d", dirX, abs((int)pan), dirY, abs((int)tilt));   // ❗ 추가
        Serial.print(buf);                              // ❗ 추가
        Serial.print("   ");                            // ❗ 추가

      }                                                 // ❗ 추가
      Serial.println();                                 // ❗ 추가
    }                                                   // ❗ 추가
    Serial.println("--------------------------------"); // ❗ 추가
    // ❗────────────────────────────────────────────────────────────

    if (btn == LOW) {
      delay(300);
      break;
    }

    delay(120);
  }

  drawMenu();
}

void loop() {
  int x = analogRead(joyX);
  int y = analogRead(joyY);
  int btn = digitalRead(joyBtn);

  if (y < 200) {
    cursor--;
    if (cursor < 0) cursor = MENU_COUNT - 1;
    drawMenu();
    delay(200);
  }

  if (y > 800) {
    cursor++;
    if (cursor >= MENU_COUNT) cursor = 0;
    drawMenu();
    delay(200);
  }

  if (digitalRead(joyBtn) == LOW && btnState == false) {
    btnState = true;

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Selected:");
    lcd.setCursor(0,1);
    lcd.print(menu_items[cursor]);
    delay(700);

    if (cursor == 3) {
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("System Off");
      while (true) {}
    }

    if (cursor == 2) {
      runJoystickMode();
    }

    drawMenu();
  }

  if (digitalRead(joyBtn) == HIGH) {
    btnState = false;
  }

  delay(50);
}
