// ==============================================================
// [CH10 기능 구성표]
// ┌──────────┬──────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                         │ 분리파일     │
// ├──────────┼──────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ 시리얼 "열 행 문자열" (0-based) → LCD 출력  │ _A/          │
// │ 패턴 B   │ DHT22 온습도 2초 주기 갱신 → LCD            │ _B/          │
// │ 패턴 C   │ BH1750 조도 raw Wire → LCD                   │ _C/          │
// │ 패턴 D   │ Ticker 1초 count++ → LCD (플래그 방식)       │ _D/          │
// │ 패턴 E   │ 시리얼 "문자열 행 열" (1-based) → LCD        │ _E/          │
// └──────────┴──────────────────────────────────────────────┴──────────────┘
// 시험 전략: LoRa 수신값 LCD 출력 → 패턴 A 또는 E 활성화
//            DHT+LCD 주기 갱신   → 패턴 B
//            Ticker 카운터 LCD   → 패턴 D
// ==============================================================

// CH10_I2C_LCD.ino — I2C LCD 제어 패턴 참조 (10장)
// 패턴 A~D: 코드 검토 완료 / 실제 하드웨어 검증 필요
// 패턴 E [추가]: 11주차 과제 기반 — "문자열 행 열" 1-based 파싱 + GetLight/GetTemp/GetHumi / 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [패턴 목록]
//   A  시리얼 입력 "열 행 문자열" → LCD 출력 (0-based, 활성)
//   B  DHT22 온습도 → LCD 2초 주기 갱신
//   C  BH1750 조도 → LCD 출력 (raw Wire)
//   D  Ticker 1초마다 count++ → LCD 갱신 (플래그 방식)
//   E  시리얼 입력 "문자열 행 열" → LCD 출력 (1-based, 11주 과제 형식)
//
// [시험 조건별 수정 요점]
//   LCD 주소 모를 때  → 0x27 먼저, 안 되면 0x3F 로 변경
//   온도 → 습도       → dht.readTemperature() → dht.readHumidity()
//   갱신 주기 변경    → interval 변수 수정 (패턴 B/D)
//   LCD에 센서값 표시 → lcd.print(String(value, 1)) 사용
//   Serial 출력 → LCD → lcd.setCursor() + lcd.print() 로 대체
//   열·행 순서 주의   → setCursor(col, row) 에서 col=0~15, row=0~1

// =====================================================================
// [필기 개념]
// ─ I2C 핀: SCL=D1(GPIO5), SDA=D2(GPIO4)
//   Wire.begin() 호출 시 위 핀이 기본값으로 사용됨
//
// ─ LCD I2C 주소: 0x27 (일반적) / 안 되면 0x3F 시도
//   모듈 크기: 16x2 (16컬럼, 2행)
//   라이브러리: LiquidCrystal_I2C
//     lcd.init()       — 초기화
//     lcd.backlight()  — 백라이트 ON
//     lcd.noBacklight()— 백라이트 OFF
//     lcd.setCursor(col, row)  — col 0~15, row 0~1
//     lcd.print("text")
//     lcd.clear()      — 화면 지우기
//
// ─ BH1750 조도 센서 I2C 주소: 0x23 (raw Wire, CH06 참조)
//
// ─ I2C 스캐너 (주소 모를 때):
//     Wire.beginTransmission(addr);
//     if (Wire.endTransmission() == 0) → 장치 발견
//     addr 0x01~0x7F 순서로 반복 스캔
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D1=5(SCL), D2=4(SDA), D7=13(DHT22)
// =====================================================================

// ============================================================
// [기능 조립 가이드: I2C LCD 기본 출력]
// 시험 키워드: "LCD에 출력", "setCursor", "lcd.print", "지정 위치에 표시"
//
// [1. INCLUDE]  #include <LiquidCrystal_I2C.h>
//               (DHT 함께: #include "DHT.h")
//               (BH1750 함께: #include <Wire.h>)
// [2. GLOBAL]   LiquidCrystal_I2C lcd(0x27, 16, 2);
//               // [수정] 주소 모를 때: 0x27 먼저, 안 되면 0x3F
// [3. FUNCTION] 없음 (패턴 A 기본) / DHT는 dht 객체 추가
// [4. SETUP]    lcd.init();
//               lcd.backlight();
//               lcd.setCursor(0, 0);
//               lcd.print("초기 메시지");
// [5. LOOP]     lcd.setCursor(col, row);  // col=0~15, row=0~1
//               lcd.print(value);
//               // [주의] 자리수 변할 때 잔상: lcd.print("    ") 으로 덮어씀
//
// [필수] lcd.init() + lcd.backlight() 는 setup() 에 반드시 포함
// [수정 조건] 주소 → 0x27 or 0x3F / DHT 핀 → DHTPin 수정
// [주의] I2C: SCL=D1(GPIO5), SDA=D2(GPIO4) — LoRa(D5/D6) 충돌 없음
//        LCD+LoRa+RGB 동시: RGB R=D7(GPIO13) G=D8(GPIO15) B=D3(GPIO0) 로 이동
// [결합] LoRa 수신값 LCD 출력: +RCV 처리 조건문 내부에
//        lcd.clear(); lcd.setCursor(0,0); lcd.print(loraData);
// ============================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 시리얼 입력 "열 행 문자열" 형식으로 LCD에 텍스트 표시
//       입력 예: "0 0 Hello World"  → (0,0)에 "Hello World"
//               "5 1 IoT"          → (5,1)에 "IoT"
//       시리얼 모니터: 115200, Newline
// ================================================================
// ================================================================
// [패턴 A 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "시리얼 입력을 받아 LCD 지정 위치에 출력하라"
//   2. "열 행 문자열 형식으로 LCD에 텍스트를 표시하라" (0-based)
//   3. LoRa/MQTT 수신 메시지를 LCD에 출력하는 기반 코드
// 활성화 방법: 현재 활성 상태. 다른 패턴 사용 시 이 setup/loop를 /* */ 로 감싸기
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] LoRa 수신 메시지 LCD 출력:
//            String rx = loraReceive();
//            if (rx.length() > 0) { lcd.clear(); lcd.setCursor(0,0); lcd.print(rx); }
// [수정 예시] 2행에 카운트 표시:
//            lcd.setCursor(0,1); lcd.print("Count: " + String(count));
// ================================================================

// ===== [시험 수정 구간] =====
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2); // 주소 0x27, 16컬럼 2행
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Serial LCD Ready");
  Serial.println("입력 형식: 열 행 문자열");
  Serial.println("예시: 0 0 Hello World");
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() == 0) return;

    // "열 행 문자열" 파싱
    int firstSpace  = input.indexOf(' ');
    if (firstSpace < 0) { Serial.println("형식 오류"); return; }

    int secondSpace = input.indexOf(' ', firstSpace + 1);
    if (secondSpace < 0) { Serial.println("형식 오류"); return; }

    int col  = input.substring(0, firstSpace).toInt();
    int row  = input.substring(firstSpace + 1, secondSpace).toInt();
    String text = input.substring(secondSpace + 1);

    // 범위 체크
    if (col < 0 || col > 15) col = 0;
    if (row < 0 || row > 1)  row = 0;

    lcd.setCursor(col, row);
    lcd.print(text);

    Serial.println("LCD (" + String(col) + "," + String(row) + "): " + text);
  }
}

// ============================================================
// [기능 조립 가이드: DHT22 + LCD 주기 갱신]
// 시험 키워드: "DHT22", "온습도 LCD", "2초마다 갱신", "센서값 LCD 출력"
//
// [1. INCLUDE]  #include <LiquidCrystal_I2C.h>
//               #include "DHT.h"
// [2. GLOBAL]   LiquidCrystal_I2C lcd(0x27, 16, 2);
//               const int DHTPin = 13;  // D7 — [수정] D6=12
//               #define DHTType DHT22
//               DHT dht(DHTPin, DHTType);
//               unsigned long prevMillis = 0;
//               const long interval = 2000;  // [수정] 주기 ms
// [3. FUNCTION] 없음
// [4. SETUP]    lcd.init(); lcd.backlight();
//               pinMode(DHTPin, INPUT); dht.begin();
// [5. LOOP]     unsigned long now = millis();
//               if (now - prevMillis >= interval) {
//                 prevMillis = now;
//                 float h = dht.readHumidity();
//                 float t = dht.readTemperature();
//                 if (isnan(h) || isnan(t)) return;
//                 lcd.clear();
//                 lcd.setCursor(0, 0); lcd.print("T:"); lcd.print(t,1);
//                 lcd.setCursor(0, 1); lcd.print("H:"); lcd.print(h,1);
//               }
//
// [수정 조건] 온도만: 습도 행 삭제 / 갱신주기: interval 변경
// [추가 예시] LoRa 송신 추가:
//   loraSend(PEER_ADDR, String(t,1) + "," + String(h,1));
// [주의] DHT22 최소 샘플링 2초 → interval < 2000 금지
// ============================================================

// ================================================================
// 패턴 B (비활성)
// 용도: DHT22 온습도 → LCD 표시 (2초 갱신)
//       DHT22 핀: D7 (GPIO13) [교재 기준]
//       LCD 0x27, 1행=온도, 2행=습도
// ================================================================
// ================================================================
// [패턴 B 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "DHT22 온도·습도를 LCD에 주기적으로 표시하라"
//   2. "일정 시간마다 센서값을 갱신해 LCD 출력"
//   3. LoRa B 보드에서 DHT22 값을 측정해 LCD + LoRa 송신하는 기반
// 활성화 방법:
//   1. 위의 패턴 A setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. DHTPin, interval 수정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] 갱신 주기 5초: const long interval = 5000
// [수정 예시] 온도만 표시: 습도 관련 코드 제거 / setCursor(0,1) 라인 삭제
// [수정 예시] DHT11 사용: #define DHTType DHT11
// [추가 예시] LoRa 송신 추가:
//            loraSend(PEER_ADDRESS, String(t,1) + "," + String(h,1));
// ================================================================
/*
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
const int DHTPin = 13; // D7 (GPIO13)
#define DHTType DHT22
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);
unsigned long prevMillis = 0;
const long    interval   = 2000;

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  pinMode(DHTPin, INPUT);
  dht.begin();
  lcd.setCursor(0, 0);
  lcd.print("DHT22 Init...");
}

void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Sensor Error!");
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(t, 1);
    lcd.print(" C");

    lcd.setCursor(0, 1);
    lcd.print("Humi: ");
    lcd.print(h, 1);
    lcd.print(" %");

    Serial.print("온도: "); Serial.print(t); Serial.print(" °C  습도: ");
    Serial.print(h); Serial.println(" %");
  }
}
*/

// ============================================================
// [기능 조립 가이드: BH1750 조도 + LCD]
// 시험 키워드: "BH1750", "조도 LCD", "raw Wire", "lux"
//
// [1. INCLUDE]  #include <Wire.h>
//               #include <LiquidCrystal_I2C.h>
// [2. GLOBAL]   LiquidCrystal_I2C lcd(0x27, 16, 2);
//               #define BH1750_ADDR 0x23  // [수정] ADDR핀 VCC → 0x5C
// [3. FUNCTION] 없음 (raw Wire 직접 호출)
// [4. SETUP]    Wire.begin();  // SCL=D1, SDA=D2
//               lcd.init(); lcd.backlight();
//               Wire.beginTransmission(BH1750_ADDR); Wire.write(0x01); Wire.endTransmission();
// [5. LOOP]     Wire.beginTransmission(BH1750_ADDR); Wire.write(0x10); Wire.endTransmission();
//               delay(180);
//               Wire.requestFrom(BH1750_ADDR, 2);
//               if (Wire.available() == 2) {
//                 float lux = (Wire.read()*256 + Wire.read()) / 1.2;
//                 lcd.setCursor(0, 1);
//                 lcd.print("Lux: "); lcd.print(lux,1); lcd.print("    ");
//               }
//
// [수정 조건] 주소: 0x23 → 0x5C (ADDR핀 HIGH)
// [추가 예시] 조도값 LoRa 송신: loraSend(PEER_ADDR, String(lux,1));
// [주의] Wire.begin() 호출하면 SCL=D1, SDA=D2 자동 사용
//        LiquidCrystal_I2C도 I2C → 같은 버스 공유 OK
// ============================================================

// ================================================================
// 패턴 C (비활성)
// 용도: BH1750 조도 → LCD 표시 (raw Wire, 라이브러리 없이)
//       I2C 주소 0x23, 약 1초 주기
// ================================================================
// ================================================================
// [패턴 C 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "BH1750 조도 센서 값을 LCD에 출력하라" (raw Wire 방식)
//   2. "BH1750 라이브러리 없이 I2C 직접 통신으로 조도를 읽어라"
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] 조도값 LoRa 전송: loraSend(PEER_ADDRESS, String(lux, 1))
// [주의] BH1750 주소 0x23 — ADDR 핀 LOW. ADDR 핀 HIGH면 0x5C
// ================================================================
/*
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
#define BH1750_ADDR 0x23
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  Wire.begin(); // SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();

  // BH1750 전원 ON
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x01);
  Wire.endTransmission();

  lcd.setCursor(0, 0);
  lcd.print("BH1750 Lux Meter");
}

void loop() {
  // 측정 명령
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10); // Continuously H-Resolution Mode
  Wire.endTransmission();
  delay(180);

  // 2바이트 읽기
  Wire.requestFrom(BH1750_ADDR, 2);
  if (Wire.available() == 2) {
    int   hi  = Wire.read();
    int   lo  = Wire.read();
    float lux = (hi * 256 + lo) / 1.2;

    lcd.setCursor(0, 1);
    lcd.print("Lux: ");
    lcd.print(lux, 1);
    lcd.print("    "); // 이전 자리수 지우기

    Serial.print("조도: "); Serial.print(lux, 1); Serial.println(" lx");
  }

  delay(820);
}
*/

// ============================================================
// [기능 조립 가이드: Ticker 카운터 + LCD]
// 시험 키워드: "Ticker", "1초마다", "플래그", "count LCD 출력"
//
// [1. INCLUDE]  #include <Ticker.h>
//               #include <LiquidCrystal_I2C.h>
// [2. GLOBAL]   LiquidCrystal_I2C lcd(0x27, 16, 2);
//               Ticker ticker;
//               volatile bool tickFlag = false;  // [필수] volatile
//               int count = 0;
// [3. FUNCTION] void onTick() { tickFlag = true; }
//               // [주의] Ticker 콜백 안에서 lcd.print 직접 금지
// [4. SETUP]    lcd.init(); lcd.backlight();
//               lcd.setCursor(0,0); lcd.print("Counter:");
//               ticker.attach(1.0, onTick);  // [수정] 주기 초 단위
// [5. LOOP]     if (tickFlag) {
//                 tickFlag = false;
//                 count++;
//                 lcd.setCursor(0,1);
//                 lcd.print("Count: "); lcd.print(count); lcd.print("   ");
//               }
//
// [수정 조건] 주기: ticker.attach(2.0, onTick) / ms 단위: attach_ms(500, onTick)
// [추가 예시] 센서값 LCD 주기 갱신:
//   count++ 대신 → float t = dht.readTemperature(); lcd.print(String(t,1));
// [주의] Ticker 콜백에서 lcd·Wire·Serial 직접 호출 금지 → 플래그 방식 필수
//        ISR은 짧게: 플래그만 세트하고 loop에서 처리
// ============================================================

// ================================================================
// 패턴 D (비활성)
// 용도: Ticker 1초마다 count++ → LCD 갱신 (인터럽트 기반 타이머)
//       Ticker 라이브러리 — ESP8266 코어 내장
//       ISR 안에서 LCD·Serial 직접 호출 금지 → 플래그 방식 사용
// ================================================================
// ================================================================
// [패턴 D 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "Ticker 타이머로 1초마다 카운터를 증가시켜 LCD에 표시하라"
//   2. "ISR 안에서 LCD 직접 호출이 아닌 플래그 방식으로 처리하라"
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] 2초 간격: ticker.attach(2.0, onTick)
// [수정 예시] 카운트 대신 센서값 출력: count++ 를 t=dht.readTemperature() 로 대체
// ================================================================
// (이미 아래 /*...*/ 블록에 포함됨 — 이 주석은 블록 헤더 역할)

// ============================================================
// [기능 조립 가이드: 1-based 파싱 + 센서 명령 LCD 출력]
// 시험 키워드: "문자열 행 열", "1-based", "GetTemp", "GetHumi", "GetLight"
//
// [1. INCLUDE]  #include <Wire.h>
//               #include <LiquidCrystal_I2C.h>
//               #include "DHT.h"
// [2. GLOBAL]   LiquidCrystal_I2C lcd(0x27, 16, 2);
//               const int DHTPin = 13;  // D7 — [수정] D6=12
//               DHT dht(DHTPin, DHT22);
//               #define BH1750_ADDR 0x23
// [3. FUNCTION] 없음 (인라인 처리)
// [4. SETUP]    Wire.begin(); lcd.init(); lcd.backlight();
//               dht.begin(); Serial.begin(115200);
// [5. LOOP]     input = Serial.readStringUntil('\n'); input.trim();
//               // "문자열 행 열" 파싱 (1-based → 0-based: -1 보정)
//               int f = input.indexOf(' '), s = input.indexOf(' ', f+1);
//               String cmd = input.substring(0, f);
//               int row = input.substring(f+1, s).toInt() - 1;  // 0-based
//               int col = input.substring(s+1).toInt() - 1;      // 0-based
//               lcd.clear(); lcd.setCursor(col, row);
//               if (cmd=="GetTemp") { ... } else lcd.print(cmd);
//
// [수정 조건] LoRa 수신으로 대체: input = loraReceive() 로 교체 → 같은 파싱 로직
// [주의] 패턴 A: "열 행 문자열" 0-based / 패턴 E: "문자열 행 열" 1-based — 순서 다름
//        1-based 보정 반드시: col1-1, row1-1 / 범위 초과 클리핑 필요
// ============================================================

// ================================================================
// 패턴 E (비활성) [11주차 과제 패턴]
// 용도: 시리얼 입력 "문자열 행 열" 형식으로 LCD에 텍스트 표시
//       행·열은 1-based (1~2행, 1~16열) → LCD setCursor에서 -1 보정
//       GetLight / GetTemp / GetHumi 명령 → 센서 읽어 출력
//       입력 예: "Hello 1 1"      → (0,0)에 "Hello"
//               "IoT 2 5"        → (4,1)에 "IoT"
//               "GetTemp 1 1"    → (0,0)에 온도값
//               "GetHumi 2 1"    → (0,1)에 습도값
//               "GetLight 1 8"   → (7,0)에 조도값
// 시리얼 모니터: 115200, Newline
// 인터넷 의존: 없음
// ─ 11주차 원본은 MQTT 토픽 수신으로 동작 → 시험장 불가
//   본 패턴은 동일 파싱 로직을 시리얼 입력으로 변환한 버전
// ─ 패턴 A와 차이:
//     패턴 A: "열 행 문자열" 0-based  (열·행 먼저)
//     패턴 E: "문자열 행 열" 1-based  (문자열 먼저, 1-based 보정)
// ================================================================
// ================================================================
// [패턴 E 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "11주 과제 형식: 문자열 행 열 (1-based)로 LCD에 표시하라"
//   2. "GetTemp / GetHumi / GetLight 명령어로 센서값을 LCD 특정 위치에 출력"
//   3. MQTT 수신 토픽 처리와 같은 파싱 로직이 필요한 경우
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] LoRa 수신으로 LCD 제어:
//            String rx = loraReceive(); 를 input 대신 사용
//            같은 파싱 로직("문자열 행 열") 그대로 적용 가능
// [주의] 패턴 A는 "열 행 문자열"(0-based), 패턴 E는 "문자열 행 열"(1-based) — 순서와 기준이 다름
// ================================================================
/*
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
const int DHTPin  = 13;   // D7 (GPIO13) — DHT22
#define DHTType DHT22
#define BH1750_ADDR 0x23
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

void setup() {
  Serial.begin(115200);
  Wire.begin();           // I2C SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();
  lcd.print("Serial LCD Ready");
  pinMode(DHTPin, INPUT);
  dht.begin();
  Serial.println("입력 형식: 문자열 행 열 (1-based)");
  Serial.println("예시: Hello 1 1  /  GetTemp 2 1  /  GetHumi 1 8  /  GetLight 2 1");
}

void loop() {
  if (!Serial.available()) return;
  String input = Serial.readStringUntil('\n');
  input.trim();
  if (input.length() == 0) return;

  // "문자열 행 열" 파싱
  int fstBlank = input.indexOf(' ');
  int sndBlank = input.indexOf(' ', fstBlank + 1);
  if (fstBlank < 0 || sndBlank < 0) { Serial.println("형식 오류: 문자열 행 열"); return; }

  String cmd  = input.substring(0, fstBlank);
  int row1    = input.substring(fstBlank + 1, sndBlank).toInt();  // 1-based
  int col1    = input.substring(sndBlank + 1).toInt();            // 1-based

  // 1-based → 0-based 보정
  int targetRow = (row1 >= 1) ? (row1 - 1) : 0;
  int targetCol = (col1 >= 1) ? (col1 - 1) : 0;
  if (targetRow > 1)  targetRow = 1;
  if (targetCol > 15) targetCol = 15;

  lcd.clear();
  lcd.setCursor(targetCol, targetRow);

  if (cmd == "GetLight") {
    // BH1750 조도 읽기 (raw Wire)
    Wire.beginTransmission(BH1750_ADDR);
    Wire.write(0x10);  // Continuously H-Resolution
    Wire.endTransmission();
    delay(180);
    Wire.requestFrom(BH1750_ADDR, 2);
    while (Wire.available() < 2);
    float lux = (Wire.read() * 256 + Wire.read()) / 1.2;
    lcd.print(String(lux, 1));
    Serial.println("조도: " + String(lux, 1) + " lx");

  } else if (cmd == "GetTemp") {
    float t = dht.readTemperature();
    if (isnan(t)) { lcd.print("Err"); Serial.println("DHT 오류"); return; }
    lcd.print(String(t, 1));
    Serial.println("온도: " + String(t, 1) + " C");

  } else if (cmd == "GetHumi") {
    float h = dht.readHumidity();
    if (isnan(h)) { lcd.print("Err"); Serial.println("DHT 오류"); return; }
    lcd.print(String(h, 1));
    Serial.println("습도: " + String(h, 1) + " %");

  } else {
    lcd.print(cmd);
    Serial.println("LCD(" + String(targetCol) + "," + String(targetRow) + "): " + cmd);
  }
}
*/


// ================================================================
// 패턴 D (비활성)
// 용도: Ticker 1초마다 count++ → LCD 갱신 (인터럽트 기반 타이머)
//       Ticker 라이브러리 — ESP8266 코어 내장
//       ISR 안에서 LCD·Serial 직접 호출 금지 → 플래그 방식 사용
// ================================================================
/*
#include <Ticker.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
// ===== [수정 구간 끝] =====

Ticker   ticker;
volatile bool tickFlag = false; // ISR → loop 신호 플래그
int count = 0;

void onTick() {
  tickFlag = true; // ISR: 플래그만 세움 (Serial·LCD 호출 금지)
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Counter:");

  ticker.attach(1.0, onTick); // 1초마다 onTick 호출
}

void loop() {
  if (tickFlag) {
    tickFlag = false;
    count++;

    lcd.setCursor(0, 1);
    lcd.print("Count: ");
    lcd.print(count);
    lcd.print("   "); // 자리수 변화 시 잔상 제거

    Serial.println("Count: " + String(count));
  }
}
*/
