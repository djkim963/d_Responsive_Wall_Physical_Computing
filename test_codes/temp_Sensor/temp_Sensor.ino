
void setup() {
  Serial.begin(9600);      // 시리얼 모니터 속도
  while(!Serial);            // UNO R4에서는 포트 안정화 위해 필요
  Serial.println("Serial Test Start");
}

void loop() {
  Serial.println("Hello from UNO R4 WiFi!");
  delay(1000);
}
