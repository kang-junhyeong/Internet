/*
 * ==================================================================
 * 코드명   : TPL_06_IO_Blocks_Check
 * 분류     : [자체] 기능별 교체 템플릿 (수업 자료에 없는 보충 코드)
 *            receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님
 * 구현 기능: 부품 점검 + 입력·타이밍 블록 모음: 켠 부품(USE_)의 값을 주기적으로 출력하고 이벤트(터치/PIR/HW 인터럽트/Ticker/Timer1)를 표시
 *            BLOCKS.md의 입력·타이밍 블록(PIR 에지, HW 인터럽트 플래그, Ticker 플래그, Timer1 플래그, RC522 UID, DeepSleep)이 이 스케치에서 컴파일 검증됨
 * 장/주차  : 5장 디지털 입력 / 6장 아날로그 / 8장 HW 인터럽트 / 9장 Ticker·Timer1 / 10장 BH1750 / 11장 RC522 / 15장 수면
 * 출처     : 자체 설계 — 교재 5-2(터치 에지), 8-4(attachInterrupt RISING), 9-1(Ticker attach), 9-3(timer1_enable/TIM_DIV16/5000000=1초),
 *            11-2(UID 문자열), 15장(ESP.deepSleep) 원본 기반
 * 준비 부품: NodeMCU 1 (+ 켠 부품만)
 * 라이브러리: USE_DHT → DHT sensor library / USE_RFID → MFRC522(GithubCommunity) / Ticker·SPI·Wire 코어 내장
 * 핀 연결  : 기본값: 터치 D4 / PIR D4 / HW 인터럽트 D4 / DHT22 D7 / TMP36·가변저항 A0 / BH1750 SCL=D1 SDA=D2
 *            RC522 SS=D8 SCK=D5 MOSI=D7 MISO=D6 RST=D0 (RST를 3V3에 직접 연결하면 RFID_RST_PIN 255 → D0 비움)
 *            DeepSleep 타이머 깨우기: D0↔RST (업로드 후 연결)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (부품 동작) 터치·PIR·버튼 / 태그 대기 / 시리얼에 SLEEP 입력 시 DeepSleep (USE_SLEEP 1)
 * 예상 출력: [점검] POT=512  /  [터치] 횟수 3  /  [PIR] 움직임 시작  /  [인터럽트] 횟수 2  /  [Ticker] 1초  /  [RFID] UID=0A1B2C3D
 * 인터넷   : 불필요 (WiFi/MQTT/NTP 사용 안 함)
 * 수정할 곳: [시험 수정 구간] 검색 → 기능 스위치(USE_), 핀, 주기
 * 원본 대비: 원본 코드 없음(자체 템플릿). 교재 변수명(sensorName, sensorValue, frameStr, rLedPin, myServo, dht, lcd, Serial2/Serial3, sendData) 재사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 기본값·전부켜기 변형) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간: 기능 스위치] =====  1=사용, 0=미사용 (안 꽂은 부품은 0)
#define USE_TOUCH   0   // 터치·버튼 에지 (폴링 + 디바운스)
#define USE_PIR     0   // PIR 움직임 시작/끝 에지 (폴링)
#define USE_INT     0   // HW 인터럽트 플래그 (attachInterrupt, 교재 8장)
#define USE_TICKER  1   // Ticker 플래그 (교재 9장, TICKER_MS마다)
#define USE_TIMER1  0   // Timer1 플래그 (교재 9장, TIMER1_MS마다)
#define USE_DHT     0   // DHT22 온습도
#define USE_TMP36   0   // TMP36 온도 (A0)
#define USE_POT     1   // 가변저항 (A0)
#define USE_LIGHT   0   // BH1750 조도 (I2C raw Wire)
#define USE_RFID    1   // RC522 태그 UID
#define USE_SLEEP   0   // 시리얼에 SLEEP 입력 → DeepSleep SLEEP_SEC초 (D0↔RST 연결 시 타이머로 깨어남)
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 핀·상수] =====
#define TOUCH_PIN        D4    // 교재 터치 D4
#define TOUCH_MODE       INPUT // 터치센서 INPUT / 버튼(GND로 누름)은 INPUT_PULLUP
#define TOUCH_ON_RELEASE 1     // 1: HIGH→LOW에서 1회(교재 5-2) / 0: LOW→HIGH
#define PIR_PIN          D4    // 교재 PIR D4
#define INT_PIN          D4    // 인터럽트 입력 핀 (D0=GPIO16은 인터럽트 불가)
#define INT_MODE         RISING  // RISING / FALLING / CHANGE
#define INT_DEBOUNCE_MS  200   // 버튼 떨림 무시 시간 (터치·PIR은 0~50도 됨)
#define DHT_PIN          D7    // 교재 D7
#define ANALOG_PIN       A0    // TMP36 또는 가변저항
#define BH1750_ADDR      0x23  // 조도센서 주소
#define RFID_SS_PIN      D8    // RC522 SDA(SS) — 교재 D8(GPIO15)
#define RFID_RST_PIN     255    // RC522 RST — 교재 D0(GPIO16). RST를 3V3에 직접 연결하면 255 (핀 절약)
#define TICKER_MS        1000  // Ticker 주기(ms)
#define TIMER1_MS        1000  // Timer1 주기(ms), TIM_DIV16에서 최대 1677ms
#define REPORT_MS        2000  // 센서값 출력 주기(ms)
#define SLEEP_SEC        10    // DeepSleep 시간(초)
// ===== [수정 구간 끝] =====

int touchCount = 0;           // 터치 횟수
unsigned long lastReport = 0; // 센서 출력 이전 시간

// ----- [블록 시작: 핀 점검] -----
int usedPin[20];              // 등록된 GPIO 번호
String usedName[20];          // 등록한 장치 이름
int usedCount = 0;

// GPIO 번호 → "D7(GPIO13)" 표기
String pinLabel(int gpio) {
  if (gpio == 16) return "D0(GPIO16)";
  if (gpio == 5)  return "D1(GPIO5)";
  if (gpio == 4)  return "D2(GPIO4)";
  if (gpio == 0)  return "D3(GPIO0)";
  if (gpio == 2)  return "D4(GPIO2)";
  if (gpio == 14) return "D5(GPIO14)";
  if (gpio == 12) return "D6(GPIO12)";
  if (gpio == 13) return "D7(GPIO13)";
  if (gpio == 15) return "D8(GPIO15)";
  if (gpio == 3)  return "RX(GPIO3)";
  if (gpio == 1)  return "TX(GPIO1)";
  if (gpio == 17) return "A0";
  return "GPIO" + String(gpio);
}

// 핀 사용 등록: 다른 장치가 이미 쓰는 핀이면 [핀 경고] 출력, 부팅핀이면 주의 표시
void pinUse(int gpio, String name) {
  for (int i = 0; i < usedCount; i++) {
    if (usedPin[i] == gpio) {
      Serial.println("[핀 경고] " + pinLabel(gpio) + " : " + usedName[i] + " <-> " + name + " 중복! 한쪽 핀을 바꾸세요");
    }
  }
  if (usedCount < 20) {
    usedPin[usedCount] = gpio;
    usedName[usedCount] = name;
    usedCount++;
  }
  String note = "";
  if (gpio == 0 || gpio == 2) note = "  (부팅핀: 리셋 순간 HIGH 유지 필요)";
  if (gpio == 15) note = "  (부팅핀: 리셋 순간 LOW 유지 필요)";
  if (gpio == 1 || gpio == 3) note = "  (USB 시리얼 핀: 시리얼 모니터와 충돌)";
  Serial.println("[핀] " + pinLabel(gpio) + " = " + name + note);
}
// ----- [블록 끝: 핀 점검] -----

#if USE_TOUCH
// ----- [블록 시작: 입력-터치·버튼 에지] -----
boolean lastTouch = LOW;           // 이전 상태 (교재 5-2 변수명)
unsigned long lastTouchTime = 0;   // 마지막 상태 변화 시간 (디바운스)
#define DEBOUNCE_MS 50             // 50ms 안의 떨림은 무시

// 터치/버튼 핀 초기화
void initTouch() {
  pinMode(TOUCH_PIN, TOUCH_MODE);
  lastTouch = digitalRead(TOUCH_PIN);
  pinUse(TOUCH_PIN, "TOUCH");
}

// 한 번 입력되면 true (폴링 + 디바운스). TOUCH_ON_RELEASE 1: HIGH→LOW, 0: LOW→HIGH
bool touchPressed() {
  boolean currentTouch = digitalRead(TOUCH_PIN);
  bool event = false;
  if (currentTouch != lastTouch && millis() - lastTouchTime > DEBOUNCE_MS) {
    lastTouchTime = millis();
    if (TOUCH_ON_RELEASE && lastTouch == HIGH && currentTouch == LOW) event = true;
    if (!TOUCH_ON_RELEASE && lastTouch == LOW && currentTouch == HIGH) event = true;
    lastTouch = currentTouch;
  }
  return event;
}
// ----- [블록 끝: 입력-터치·버튼 에지] -----
#endif

#if USE_PIR
// ----- [블록 시작: 입력-PIR 에지] -----
int lastPir = LOW;            // 이전 PIR 상태

// PIR 핀 초기화 (교재 5-4: INPUT)
void initPIR() {
  pinMode(PIR_PIN, INPUT);
  lastPir = digitalRead(PIR_PIN);
  pinUse(PIR_PIN, "PIR");
}

// PIR 변화: 1 = 움직임 시작(LOW→HIGH, 상승 에지), -1 = 끝(HIGH→LOW), 0 = 변화 없음
int pirEdge() {
  int now = digitalRead(PIR_PIN);
  int edge = 0;
  if (lastPir == LOW && now == HIGH) edge = 1;
  if (lastPir == HIGH && now == LOW) edge = -1;
  lastPir = now;
  return edge;
}
// ----- [블록 끝: 입력-PIR 에지] -----
#endif

#if USE_INT
// ----- [블록 시작: 타이밍-HW 인터럽트 플래그] -----
volatile bool intFlag = false;          // ISR이 세우고 loop가 내림
volatile int intCount = 0;              // 인터럽트 횟수
volatile unsigned long lastIntTime = 0; // 마지막 인정 시간 (떨림 제거)

// ISR: IRAM_ATTR 필수, 짧게 — Serial·delay 금지 (교재 원본은 ISR 안에서 Serial을 쓰지만 권장 안 함)
void IRAM_ATTR onPinISR() {
  unsigned long now = millis();
  if (now - lastIntTime > INT_DEBOUNCE_MS) {
    lastIntTime = now;
    intCount++;
    intFlag = true;
  }
}

// 인터럽트 설정 (교재 8-4: attachInterrupt(digitalPinToInterrupt(핀), ISR, RISING))
void initInterrupt() {
  pinMode(INT_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INT_PIN), onPinISR, INT_MODE);
  pinUse(INT_PIN, "INT");
}
// ----- [블록 끝: 타이밍-HW 인터럽트 플래그] -----
#endif

#if USE_TICKER
// ----- [블록 시작: 타이밍-Ticker 플래그] -----
#include <Ticker.h>           // Ticker (코어 내장)
Ticker ticker;                // Ticker 객체
volatile bool tickerFlag = false;
int tickerCount = 0;

// Ticker 콜백: 플래그만 세움 (센서 읽기·송신은 loop에서)
void IRAM_ATTR onTicker() {
  tickerFlag = true;
}

// Ticker 시작 (교재 9-1: blinker.attach(초, 함수) / 여기선 attach_ms(밀리초, 함수)). 정지: ticker.detach()
void initTicker() {
  ticker.attach_ms(TICKER_MS, onTicker);
}
// ----- [블록 끝: 타이밍-Ticker 플래그] -----
#endif

#if USE_TIMER1
// ----- [블록 시작: 타이밍-Timer1 플래그] -----
volatile bool timer1Flag = false;
int timer1Count = 0;

// Timer1 ISR: 플래그만 세움
void IRAM_ATTR onTimer1() {
  timer1Flag = true;
}

// Timer1 시작 (교재 9-3): 80MHz/16 = 5MHz → timer1_write(5000000) = 1초. 정지: timer1_disable()
void initTimer1() {
  timer1_attachInterrupt(onTimer1);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
  timer1_write((uint32_t)TIMER1_MS * 5000);
}
// ----- [블록 끝: 타이밍-Timer1 플래그] -----
#endif

#if USE_DHT
// ----- [블록 시작: 입력-DHT22] -----
#include "DHT.h"              // DHT sensor library (Adafruit)
const int DHTPin = DHT_PIN;   // 교재 변수명
#define DHTType DHT22         // DHT 타입
DHT dht(DHTPin, DHTType);     // DHT 객체 생성

// DHT22 초기화
void initDHT() {
  dht.begin();
  pinUse(DHTPin, "DHT22");
}

// 온도(℃) 문자열 "24.5", 실패(NaN)면 ""   ※ DHT22는 2초에 한 번만 새 값
String readTemp() {
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println("DHT 센서 읽기 실패 !");
    return "";
  }
  return String(t, 1);
}

// 습도(%) 문자열 "40.1", 실패(NaN)면 ""
String readHumi() {
  float h = dht.readHumidity();
  if (isnan(h)) {
    Serial.println("DHT 센서 읽기 실패 !");
    return "";
  }
  return String(h, 1);
}
// ----- [블록 끝: 입력-DHT22] -----
#endif

#if USE_TMP36
// ----- [블록 시작: 입력-TMP36] -----
// TMP36 초기화 (A0는 설정 불필요, 핀 등록만)
void initTMP36() {
  pinUse(ANALOG_PIN, "TMP36");
}

// TMP36 온도(℃) 문자열 — 교재 6-1 공식: 전압 = AD*3.3/1023, 온도 = 전압*100 - 50
String readTMP36() {
  int getTempC = analogRead(ANALOG_PIN);
  float voltage = getTempC * 3.3 / 1023.0;
  float tempC = voltage * 100 - 50;
  return String(tempC, 1);
}
// ----- [블록 끝: 입력-TMP36] -----
#endif

#if USE_POT
// ----- [블록 시작: 입력-가변저항] -----
// 가변저항 초기화 (핀 등록만)
void initPot() {
  pinUse(ANALOG_PIN, "POT");
}

// 가변저항 AD값 0~1023  (전압 mV = 값 * 3300 / 1023)
int readPot() {
  int adcRValue = analogRead(ANALOG_PIN);
  adcRValue = constrain(adcRValue, 0, 1023);
  return adcRValue;
}
// ----- [블록 끝: 입력-가변저항] -----
#endif

#if USE_LIGHT
// ----- [블록 시작: I2C 시작] -----
#include <Wire.h>             // I2C 라이브러리 (코어 내장)
// I2C 시작: SDA=D2(GPIO4), SCL=D1(GPIO5) 고정
void initI2C() {
  Wire.begin();
  pinUse(D1, "I2C SCL");
  pinUse(D2, "I2C SDA");
}
// ----- [블록 끝: I2C 시작] -----

// ----- [블록 시작: 입력-BH1750] -----
byte lightSensorAddress = BH1750_ADDR;  // 7비트 조도센서 주소 (교재 변수명)
byte lightSensorCmd = 0x10;             // 연속 고해상도(H-resolution) 모드

// BH1750 시작: 측정 모드 명령을 한 번 보냄 (Wire.begin은 initI2C에서)
void initLight() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);
  byte err = Wire.endTransmission();
  if (err != 0) Serial.println("BH1750 응답 없음 (배선, 주소 0x23 확인)");
}

// 조도(lux) 문자열 "123.3", 실패면 ""  — 교재 10-4 공식: (첫바이트*256 + 둘째바이트) / 1.2
String readLight() {
  byte numReadByte = 2;
  Wire.requestFrom(lightSensorAddress, numReadByte);
  if (Wire.available() < 2) {             // 교재의 while 대기 대신 검사 (센서 없을 때 멈춤 방지)
    Serial.println("BH1750 읽기 실패 !");
    return "";
  }
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  float lux = (firstByte * 256 + secondByte) / 1.2;
  return String(lux, 1);
}
// ----- [블록 끝: 입력-BH1750] -----
#endif

#if USE_RFID
// ----- [블록 시작: 입력-RC522 UID] -----
#include <SPI.h>              // SPI (코어 내장)
#include <MFRC522.h>          // MFRC522 (GithubCommunity)
MFRC522 mfrc522(RFID_SS_PIN, RFID_RST_PIN);  // 교재 변수명

// RC522 시작: SPI 핀 고정 SCK=D5 MISO=D6 MOSI=D7 (LoRa D5/D6과 충돌 → LoRa를 D3/D4로)
void initRFID() {
  SPI.begin();
  mfrc522.PCD_Init();
  pinUse(D5, "SPI SCK");
  pinUse(D6, "SPI MISO");
  pinUse(D7, "SPI MOSI");
  pinUse(RFID_SS_PIN, "RC522 SS");
  if (RFID_RST_PIN != 255) pinUse(RFID_RST_PIN, "RC522 RST");
}

// 새 태그 UID를 "0A1B2C3D" 문자열로 반환, 태그 없으면 ""
// (교재 11-2는 String(바이트, HEX)만 써서 0x0A → "a"처럼 앞 0이 빠짐. 교재 UID와 비교할 땐 '0' 보충 줄 삭제)
String readUID() {
  if (!mfrc522.PICC_IsNewCardPresent()) return "";
  if (!mfrc522.PICC_ReadCardSerial()) return "";
  String tagID = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
    tagID += String(mfrc522.uid.uidByte[i], HEX);
  }
  tagID.toUpperCase();
  mfrc522.PICC_HaltA();       // 같은 태그 반복 읽기 방지
  return tagID;
}
// ----- [블록 끝: 입력-RC522 UID] -----
#endif

#if USE_SLEEP
// ----- [블록 시작: 수면-DeepSleep] -----
// 깊은 수면 sec초 → D0(GPIO16)↔RST 연결돼 있으면 깨어나 setup()부터 다시 시작 (업로드 때는 D0-RST 분리)
void goDeepSleep(int sec) {
  Serial.println("DeepSleep " + String(sec) + "초");
  delay(100);                 // 시리얼 출력 마무리
  ESP.deepSleep((uint64_t)sec * 1000000ULL);
}
// ----- [블록 끝: 수면-DeepSleep] -----
#endif

// 켠 센서 값을 한 줄로 출력
void reportSensors() {
  String s = "[점검]";
#if USE_DHT
  s += " TEMP=" + readTemp() + " HUMI=" + readHumi();
#endif
#if USE_TMP36
  s += " TMP36=" + readTMP36();
#endif
#if USE_POT
  s += " POT=" + String(readPot());
#endif
#if USE_LIGHT
  s += " LIGHT=" + readLight();
#endif
  s += "  (" + String(millis() / 1000) + "s)";
  Serial.println(s);
}

void setup() {
  Serial.begin(115200);       // 시리얼 모니터 115200
  delay(200);
  Serial.println();
  Serial.println("=== TPL_06_IO_Blocks_Check 시작 ===");
#if USE_TOUCH
  initTouch();
#endif
#if USE_PIR
  initPIR();
#endif
#if USE_INT
  initInterrupt();
#endif
#if USE_TICKER
  initTicker();
#endif
#if USE_TIMER1
  initTimer1();
#endif
#if USE_DHT
  initDHT();
#endif
#if USE_TMP36
  initTMP36();
#endif
#if USE_POT
  initPot();
#endif
#if USE_LIGHT
  initI2C();
  initLight();
#endif
#if USE_RFID
  initRFID();
#endif
}

void loop() {
#if USE_TOUCH
  if (touchPressed()) {
    touchCount++;
    Serial.println("[터치] 횟수 " + String(touchCount));
  }
#endif
#if USE_PIR
  int edge = pirEdge();
  if (edge == 1) Serial.println("[PIR] 움직임 시작");
  if (edge == -1) Serial.println("[PIR] 움직임 끝");
#endif
#if USE_INT
  if (intFlag) {
    intFlag = false;
    Serial.println("[인터럽트] 횟수 " + String(intCount));
  }
#endif
#if USE_TICKER
  if (tickerFlag) {
    tickerFlag = false;
    tickerCount++;
    Serial.println("[Ticker] " + String(tickerCount));
  }
#endif
#if USE_TIMER1
  if (timer1Flag) {
    timer1Flag = false;
    timer1Count++;
    Serial.println("[Timer1] " + String(timer1Count));
  }
#endif
#if USE_RFID
  String uid = readUID();
  if (uid != "") Serial.println("[RFID] UID=" + uid);
#endif
  if (millis() - lastReport >= REPORT_MS) {
    lastReport = millis();
    reportSensors();
  }
#if USE_SLEEP
  if (Serial.available()) {
    String c = Serial.readStringUntil('\n');
    c.trim();
    c.toUpperCase();
    if (c == "SLEEP") goDeepSleep(SLEEP_SEC);
  }
#endif
}
