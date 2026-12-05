/*
 * ==================================================================
 * 코드명   : C3_02_LCD_Lux
 * 분류     : [자체] 10장 BH1750 조도센서 + I2C LCD 결합 (교재 실험/강의 실습3 확장)
 * 구현 기능: 1초마다 BH1750 조도(lux)를 읽어 LCD 1행 "Light Sensor", 2행 "lux : 123.3" 표시.
 *            조도 막대(0~16칸, FULL_LUX 기준)를 1행에 그리는 옵션(SHOW_BAR).
 *            센서 응답이 없으면(배선 불량) 무한 대기하지 않고 "BH1750 ERROR" 표시.
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 자체 제작 (BH1750 raw Wire 방식: original_code/CH10/CH10-04_BH1750LCD_lec.txt 와 동일 명령 0x23/0x10)
 * 준비 부품: NodeMCU 1, BH1750(GY-302) 1, I2C 16x2 LCD 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C  (BH1750 라이브러리는 쓰지 않음 — 수업과 동일한 raw Wire)
 * 핀 연결  : I2C 버스 공유(병렬 연결): LCD·BH1750 의 SDA → D2(GPIO4), SCL → D1(GPIO5), VCC, GND 공통
 *            BH1750 VCC-3V, ADDR 핀 미연결/GND → 주소 0x23 (ADDR=VCC 이면 0x5C)
 *            LCD VCC-VU(5V) 또는 3V
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: LCD "Light Sensor    " / "lux : 123.33    "    시리얼 "lux : 123.33"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, BH1750 주소, 주기, 막대 표시
 * 원본 대비: 해당 없음(자체 제작). 원본의 while(Wire.available()<2); 무한 대기 대신 requestFrom 반환값 검사.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
byte lightSensorAddress = 0x23;       // 7비트 조도센서 주소 (ADDR=VCC 이면 0x5C)
byte lightSensorCmd = 0x10;           // continuously H-resolution mode
const unsigned long INTERVAL = 1000;  // 측정 주기(ms)
const bool SHOW_BAR = true;           // true: 1행에 조도 막대 표시 / false: "Light Sensor" 글자
const float FULL_LUX = 1000.0;        // 막대 16칸이 가득 차는 조도값
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수

// 문자열을 16칸이 될 때까지 공백으로 채움
String pad16(String s) {
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// BH1750 에서 조도 읽기. 실패하면 -1 반환
float readLux() {
  Wire.beginTransmission(lightSensorAddress); // 조도센서 주소 + 쓰기
  Wire.write(lightSensorCmd);                 // 측정 모드 커맨드 전달
  if (Wire.endTransmission() != 0) return -1; // 0 이 아니면 ACK 없음(배선/주소 오류)

  byte numReadByte = 2;                                  // 읽을 바이트 수
  if (Wire.requestFrom(lightSensorAddress, numReadByte) < 2) return -1; // 2바이트 요청
  byte firstByte = Wire.read();                          // 상위 바이트
  byte secondByte = Wire.read();                         // 하위 바이트
  return (firstByte * 256 + secondByte) / 1.2;           // 조도 값 계산 (데이터시트 공식)
}

// 1회 실행: 시리얼, I2C, LCD 초기화
void setup() {
  Serial.begin(115200);   // 시리얼 모니터 통신속도
  Wire.begin();           // I2C 시작 (SDA=D2, SCL=D1)
  lcd.init();             // LCD 초기화
  lcd.backlight();        // 백라이트 켜기
  lcd.print("Welcome I2C LCD"); // 초기메시지
  Serial.println();
  Serial.println("BH1750 조도 → LCD 표시 시작");
}

// 반복: INTERVAL 마다 조도 측정 후 LCD 출력
void loop() {
  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();

    float lux = readLux();
    if (lux < 0) {                          // 읽기 실패
      Serial.println("BH1750 응답 없음 (SDA=D2, SCL=D1, 주소 0x23 확인)");
      lcd.setCursor(0, 0); lcd.print(pad16("BH1750 ERROR"));
      lcd.setCursor(0, 1); lcd.print(pad16("Check I2C wiring"));
      return;
    }

    String luxString = "lux : " + String(lux, 2);
    Serial.println(luxString);              // 시리얼 모니터에 조도 값 출력

    lcd.setCursor(0, 0);                    // 1행
    if (SHOW_BAR) {
      int bars = (int)(lux / FULL_LUX * 16); // 조도 → 0~16칸
      if (bars > 16) bars = 16;
      String bar = "";
      for (int i = 0; i < bars; i++) bar += (char)255; // 255 = 꽉 찬 사각형 문자
      lcd.print(pad16(bar));
    }
    else {
      lcd.print(pad16("Light Sensor"));
    }
    lcd.setCursor(0, 1);                    // 2행
    lcd.print(pad16(luxString));            // 조도값 출력
  }
}
