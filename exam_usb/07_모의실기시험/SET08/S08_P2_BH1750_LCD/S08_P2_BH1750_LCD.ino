/*
 * ==================================================================
 * 코드명   : S08_P2_BH1750_LCD
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET08 문제2 [예상] (교재 10장 실험 응용)
 * 구현 기능: BH1750 조도를 1초마다 읽어 LCD 1행 "Lux: 123.3", 2행 "BRIGHT TH:100" / "DARK   TH:100" 표시
 *            조도 < 임계값 → DARK, LED(D5) ON / 조도 >= 임계값 → BRIGHT, LED OFF
 *            상태가 바뀔 때만 시리얼에 "[변화] BRIGHT → DARK (lux 85.0)" 출력, 매 측정은 "lux : 123.33"
 *            시리얼 "TH 200" → 임계값 변경(1~65000), "?" → 현재 값 출력
 * 장/주차  : 10장 I2C (BH1750 + 문자 LCD) / 11주
 * 출처     : 교재 10장 BH1750 실험 raw Wire 명령(주소 0x23, 0x10 continuously H-resolution, (b1*256+b2)/1.2),
 *            02_교재_강의_기본실습/CH10_I2C_LCD/CH10_04_BH1750LCD 구조
 * 준비 부품: NodeMCU 1, BH1750 모듈 1, I2C 문자 LCD 16x2 1, LED 1 + 220Ω
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C   (BH1750 라이브러리 미사용 — 교재 raw Wire 방식)
 * 핀 연결  : I2C 버스 공유 — BH1750 SCL-D1, SDA-D2, ADD-GND(0x23), VCC-3V3, GND-GND
 *                           LCD    SCL-D1, SDA-D2, VCC-VIN, GND-GND (0x27)
 *            LED (+)-220Ω-D5(GPIO14), (-)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: TH 200  /  ?
 * 예상 출력:
 *   lux : 350.83                 LCD "Lux: 350.8" / "BRIGHT TH:100"
 *   (센서를 손으로 가림)
 *   lux : 12.50
 *   [변화] BRIGHT → DARK (lux 12.50) LED ON     LCD "Lux: 12.5" / "DARK   TH:100"
 *   > TH 200 → 임계값 200 lx
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 임계값, 측정 주기, LED 핀, I2C 주소
 * 원본 대비: 교재는 매 측정마다 0x10 명령 + 즉시 읽기 → 여기서는 setup에서 한 번 모드 설정 후 180ms 대기,
 *            이후 주기마다 2바이트 읽기 (연속 측정 모드라 결과 동일). 읽기 실패 시 무한 대기하지 않도록 바이트 수 검사.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>                // I2C 라이브러리
#include <LiquidCrystal_I2C.h>   // LCD 라이브러리

// ===== [시험 수정 구간] =====
#define LED_PIN D5               // 외부 LED (GPIO14)
float threshold = 100.0;         // DARK/BRIGHT 기준 조도(lx)
const unsigned long INTERVAL = 1000;  // 측정 주기(ms)
byte lightSensorAddress = 0x23;  // BH1750 주소 (ADD=GND), ADD=VCC면 0x5C
byte lightSensorCmd = 0x10;      // continuously H-resolution mode
#define lcdAddress 0x27
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(lcdAddress, 16, 2);
unsigned long lastTime = 0;
int lastState = -1;              // -1 처음, 0 BRIGHT, 1 DARK

// BH1750에서 조도 읽기 (실패하면 -1)
float readLux() {
  Wire.requestFrom(lightSensorAddress, (byte)2);   // 2바이트 요청
  if (Wire.available() < 2) return -1;
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;     // 교재 계산식
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Wire.begin();                  // I2C 시작 (SDA=D2, SCL=D1)
  lcd.init();
  lcd.backlight();
  lcd.print("BH1750 + LCD");
  // 조도센서 측정 모드 설정 (교재 명령)
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);
  Wire.endTransmission();
  delay(180);                    // 첫 측정 완료 대기 (H-resolution 최대 180ms)
  Serial.println();
  Serial.println("조도 모니터 시작. 임계값 " + String(threshold, 0) + " lx (TH n 으로 변경, ? 로 확인)");
}

void loop() {
  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();
    float lux = readLux();
    if (lux < 0) {
      Serial.println("BH1750 읽기 실패 — 배선/주소(0x23) 확인");
      lcd.setCursor(0, 0);
      lcd.print("Sensor Error    ");
    } else {
      Serial.println("lux : " + String(lux));
      int state = (lux < threshold) ? 1 : 0;       // 1 DARK, 0 BRIGHT
      digitalWrite(LED_PIN, state == 1 ? HIGH : LOW);
      if (state != lastState) {                    // 상태 변화 시에만 알림
        if (lastState >= 0) {
          Serial.println(String("[변화] ") + (lastState == 1 ? "DARK" : "BRIGHT") + " → " +
                         (state == 1 ? "DARK" : "BRIGHT") + " (lux " + String(lux) + ") LED " + (state == 1 ? "ON" : "OFF"));
        }
        lastState = state;
      }
      // LCD 표시 (남은 칸은 공백으로 지움)
      lcd.setCursor(0, 0);
      String line0 = "Lux: " + String(lux, 1) + "                ";
      lcd.print(line0.substring(0, 16));
      lcd.setCursor(0, 1);
      String line1 = String(state == 1 ? "DARK   " : "BRIGHT ") + "TH:" + String((int)threshold) + "                ";
      lcd.print(line1.substring(0, 16));
    }
  }

  // 시리얼 명령: TH n / ?
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd.startsWith("TH ")) {
      float t = cmd.substring(3).toFloat();
      if (t >= 1 && t <= 65000) {
        threshold = t;
        Serial.println("> 임계값 " + String((int)t) + " lx");
      } else {
        Serial.println("범위 오류 (1~65000)");
      }
    } else if (cmd == "?") {
      Serial.println("임계값 " + String((int)threshold) + " lx, 현재 " + String(lastState == 1 ? "DARK" : "BRIGHT"));
    } else if (cmd.length() > 0) {
      Serial.println("명령: TH n / ?");
    }
  }
}
