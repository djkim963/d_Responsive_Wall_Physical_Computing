#include <Wire.h>
#include <BH1750.h>

BH1750 lightMeter;

void tcaSelect(uint8_t channel) {
  Wire.beginTransmission(0x70);
  Wire.write(1 << channel);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(9600);
  Wire.begin();
  delay(300);

  // BH1750 초기화 (각 채널)
  for (int ch = 0; ch < 4; ch++) {
    tcaSelect(ch);
    lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
    delay(50);
  }
}

void loop() {

  float lux[4];

  // 4개 조도센서 읽기
  for (int ch = 0; ch < 4; ch++) {
    tcaSelect(ch);
    lux[ch] = lightMeter.readLightLevel();
    delay(20);
  }

  // ★★★ Serial Plotter 그래프 전용 출력 ★★★
  // 중요: 숫자만 공백으로 구분하여 한 줄로 출력해야 함
  Serial.print(lux[0]); Serial.print(" ");
  Serial.print(lux[1]); Serial.print(" ");
  Serial.print(lux[2]); Serial.print(" ");
  Serial.println(lux[3]);

  delay(150);
}
