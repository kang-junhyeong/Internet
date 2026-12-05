/*
 * ==================================================================
 * 코드명   : CH10_04_BH1750LCD
 * 분류     : [수업] 강의 [실습 3] / 교재 실험 10-4 기반 (원문 오류 수정)
 * 구현 기능: BH1750FVI 조도값을 읽어 "lux : 500.23" 형식으로 시리얼과 I2C LCD 2행에 출력
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 강의 [11주] I2C통신 p.34~37 [실습 3], 교재 p.282~284 (실험 10-4)
 *            original_code/CH10/CH10-04_BH1750LCD_lec.txt, CH10-04_BH1750LCD_book.txt
 * 준비 부품: NodeMCU 1, BH1750FVI 1, I2C 16x2 문자 LCD 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C (Frank de Brabander)
 * 핀 연결  : 한 I2C 버스 공유 — 센서·LCD 모두 SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V, GND-GND, 센서 ADD-GND
 *            (주소 센서 0x23 / LCD 0x27 로 구분)
 * 시리얼   : 115200 bps
 * 입력 예시: (없음)
 * 예상 출력: 시리얼/LCD 2행 "lux : 500.23"  (LCD 1행 "Welcome I2C LCD")
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주기, LCD 주소, 센서 주소
 * 원본 대비: 강의판 기반. ① 선언부 끝 짝 없는 "}" 삭제 ② loop() 닫는 "}" 추가
 *            ③ 주석 "1초"→ 실제 값에 맞게 수정, 주기는 요구사항 "5초마다"(교재 5000) 채택 (강의 코드 2000)
 *            ※ 자릿수가 줄면(1000.00→99.17) 뒤 글자 잔상이 남는 원본 동작 유지 → 잔상 제거판은 _EXTRA_자체제작/CH10_X03
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>  //I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h>  //LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
int lcdColumns = 16; // 열의 수
int lcdRows = 2;     // 행의 수
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);  // 인스턴스 생성 (안 되면 0x3F)
String InitMessage = "Welcome I2C LCD"; // 초기메시지
const unsigned long INTERVAL = 5000;    // 측정 주기 (교재 5000, 강의 2000)
byte lightSensorAddress = 0x23;  //7비트 조도센서 주소(ADD=GND)
byte lightSensorCmd = 0x10;      //continuously H-resolution mode 지정
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;      // millis() 함수가 리턴한 이전 시간을 저장하는 변수
byte numReadByte;                // 조도센서로부터 읽을 바이트 수를 저장하는 변수 선언
byte firstByte, secondByte;      // 조도센서로부터 읽을 2바이트를 저장할 변수 선언

// 시리얼, I2C, LCD 초기화
void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Wire.begin();          //I2C 객체 시작

  lcd.init();      // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcd.print(InitMessage); //초기메시지 문자열 출력
}

// INTERVAL 마다 조도를 읽어 시리얼·LCD 출력
void loop() {

  if (millis() - lastTime > INTERVAL) {  // 5초가 지났는지 확인
    lastTime = millis();                 // 현재시간을 이전시간에 저장

    //조도센서 주소 0x23에 0(쓰기)을 붙인 값을 슬레이브에 전달
    Wire.beginTransmission(lightSensorAddress);
    Wire.write(lightSensorCmd);  //"continuously H-resolution mode"을 나타내는 커맨드 전달
    Wire.endTransmission();      //write() 함수에 의해버퍼에 저장된 바이트를 전송

    numReadByte = 2;                                    // 슬레이브 장치로부터 읽을 바이트 수 설정
    Wire.requestFrom(lightSensorAddress, numReadByte);  //마스터가 슬레이브에 바이트 수 만큼의 데이터 요청
    while (Wire.available() < 2)
      ;                        //2바이트 수신대기
    firstByte = Wire.read();   // 첫 번째 바이트를 읽음
    secondByte = Wire.read();  // 두 번째 바이트를 읽음

    float lux = (firstByte * 256 + secondByte) / 1.2;  // 조도 값 계산
    String luxString = "lux : " + (String)lux;
    Serial.println(luxString);  // 시리얼 모니터에 조도 값 출력

    lcd.setCursor(0, 1);   // 커서를 2행 1열로 이동
    lcd.print(luxString);  // 조도값을 출력
  }
}   // ← 원본(강의)에서 누락된 loop() 닫는 괄호 추가
