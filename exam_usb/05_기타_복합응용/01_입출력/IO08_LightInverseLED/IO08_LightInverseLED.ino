/*
 * ==================================================================
 * 코드명   : IO08_LightInverseLED
 * 분류     : [자체] 복합 응용 (교재 실험 10-2 BH1750 + 7장 PWM 결합)
 * 구현 기능: BH1750 조도(lux)를 읽어 어두울수록 LED를 밝게 (자동 야간등)
 *            lux <= LUX_DARK  → PWM 1023(최대),  lux >= LUX_BRIGHT → PWM 0(꺼짐), 그 사이는 비례(반비례)
 *            500ms 마다 측정, 시리얼에 lux / PWM / 밝기% 출력
 *            시리얼: DARK 값 / BRIGHT 값 으로 기준 변경
 * 장/주차  : 10장 I2C(조도센서) + 7장 PWM / 복합
 * 출처     : 자체 제작 (참고: CH10_02_BH1750Serial — raw Wire, 0x23, 0x10 명령, lux=(b1*256+b2)/1.2)
 * 준비 부품: NodeMCU 1, BH1750(GY-302) 1, LED 1, 220Ω 1
 * 라이브러리: Wire (코어 내장)  ※BH1750 라이브러리 미사용(교재 방식)
 * 핀 연결  :
 *   | 부품    | 부품 핀   | NodeMCU           |
 *   |---------|-----------|-------------------|
 *   | BH1750  | VCC / GND | 3V3 / GND         |
 *   |         | SCL       | D1 (GPIO5)        |
 *   |         | SDA       | D2 (GPIO4)        |
 *   |         | ADDR      | GND 또는 미연결 (0x23) |
 *   | LED     | + / -     | D5 (GPIO14) -220Ω / GND |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (센서를 손으로 가림)  /  BRIGHT 300  /  DARK 5
 * 예상 출력: lux   12.5 → PWM  1001 ( 97%)
 *            lux  450.0 → PWM     0 (  0%)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LUX_DARK, LUX_BRIGHT, 주기, 센서 주소
 * 원본 대비: 해당 없음(자체 제작). 원본의 while(Wire.available()<2); 무한대기 대신
 *            수신 바이트 확인 후 실패 메시지 출력(센서 미연결 시 멈추지 않도록)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>  // I2C 라이브러리

// ===== [시험 수정 구간] =====
const int ledPin = 14;               // D5 LED
float LUX_DARK = 10.0;               // 이 값 이하 → LED 최대 밝기
float LUX_BRIGHT = 500.0;            // 이 값 이상 → LED 꺼짐
const unsigned long INTERVAL = 500;  // 측정 주기(ms)
byte lightSensorAddress = 0x23;      // BH1750 주소 (ADDR=GND), ADDR=VCC 이면 0x5C
byte lightSensorCmd = 0x10;          // Continuously H-resolution mode
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;

// BH1750 lux 읽기, 실패 시 -1
float readLux() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);        // 측정 모드 명령
  Wire.endTransmission();
  Wire.requestFrom(lightSensorAddress, (byte)2);  // 2바이트 요청
  if (Wire.available() < 2) return -1;            // 수신 실패
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;    // lux 계산
}

// lux → PWM (어두울수록 밝게)
int luxToPWM(float lux) {
  if (lux <= LUX_DARK) return 1023;
  if (lux >= LUX_BRIGHT) return 0;
  return (int)(1023.0 * (LUX_BRIGHT - lux) / (LUX_BRIGHT - LUX_DARK));  // 직선 반비례
}

void setup() {
  Serial.begin(115200);
  Wire.begin();                      // I2C 시작 (SDA=D2, SCL=D1)
  pinMode(ledPin, OUTPUT);
  analogWriteRange(1023);            // PWM 0~1023
  analogWrite(ledPin, 0);
  Serial.println();
  Serial.println("===== 조도 → LED 반비례 밝기 =====");
  Serial.println("명령: DARK 값 / BRIGHT 값");
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString.startsWith("DARK ")) {
      float v = rcvString.substring(5).toFloat();
      if (v >= 0 && v < LUX_BRIGHT) { LUX_DARK = v; Serial.println("LUX_DARK → " + String(LUX_DARK, 1)); }
      else Serial.println("DARK 는 0 이상, BRIGHT 미만");
    } else if (rcvString.startsWith("BRIGHT ")) {
      float v = rcvString.substring(7).toFloat();
      if (v > LUX_DARK) { LUX_BRIGHT = v; Serial.println("LUX_BRIGHT → " + String(LUX_BRIGHT, 1)); }
      else Serial.println("BRIGHT 는 DARK 보다 커야 함");
    } else if (rcvString.length() > 0) {
      Serial.println("명령: DARK 값 / BRIGHT 값");
    }
  }

  // 2) 주기적으로 측정 → PWM
  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();
    float lux = readLux();
    if (lux < 0) {
      Serial.println("BH1750 읽기 실패 ! (배선/주소 0x23 확인)");
      return;
    }
    int pwmValue = luxToPWM(lux);
    analogWrite(ledPin, pwmValue);
    char buf[48];
    sprintf(buf, "lux %7.1f → PWM %5d (%3d%%)", lux, pwmValue, (int)(pwmValue * 100L / 1023));
    Serial.println(buf);
  }
}
