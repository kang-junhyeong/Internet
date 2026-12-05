/*
 * ==================================================================
 * 코드명   : TPL_05_MultiChannel
 * 분류     : [자체] 기능별 교체 템플릿 (수업 자료에 없는 보충 코드)
 *            receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님
 * 구현 기능: 시리얼 모니터 + 두 번째 채널(CH2_TYPE: 1 UART / 2 BT / 3 LoRa) 두 곳의 명령을 같은 processFrame으로 처리, 답은 명령이 온 쪽으로
 *            시리얼에서 ">"로 시작하면 두 번째 채널(상대)로 전달 (예: >GET TEMP)
 * 장/주차  : 12·13·14장 통신 종합 + 4·6·7·10장 장치
 * 출처     : 자체 설계 — 프레임 처리는 교재 실험 12-5·13-3(@CMD#VAL!, catchFrame/FrameAnalysis) 구조 확장,
 *            장치 코드는 교재 4장(RGBLED_Display)·6장(DHT22/TMP36/가변저항)·7장(PWM/서보)·10장(LCD/BH1750) 원본 기반
 * 준비 부품: NodeMCU 1 + (CH2_TYPE에 따라) 상대 NodeMCU / HC-06 / RYLR896
 * 라이브러리: 켠 블록만 필요: USE_DHT → DHT sensor library + Adafruit Unified Sensor / USE_LCD → LiquidCrystal I2C
 *            Servo·Wire·SoftwareSerial은 코어 내장
 * 핀 연결  : 통신: CH2_TYPE 1 → D5(TX)·D6(RX) 교차+GND / 2 → HC-06 TXD-D6, RXD-D7 / 3 → LoRa TXD-D6, RXD-D5
 *            장치 기본값([시험 수정 구간: 핀·상수]): LED D4(온보드, 부논리) / RGB R=D7 G=D8 B=D3 / 서보 D7 / DHT22 D7
 *            터치 D0 / TMP36·가변저항 A0 / I2C LCD·BH1750 SCL=D1 SDA=D2
 *            (기본값끼리 겹치는 핀이 있음 → 켠 부품만 확인. 부팅 시 [핀]/[핀 경고] 출력. PIN_COMBINATIONS.md 참조)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" / UART 9600 / BT 9600 / LoRa 115200
 * 주소     : (CH2_TYPE 3) 이 보드 116 / 상대 115 / NETWORKID 6
 * 입력 예시: (시리얼) LED ON → 이 보드에서 처리, 답은 시리얼   /   >GET POT → 상대에게 전달
 *            (상대에서 온) @GET#POT! → 이 보드에서 처리, 답은 상대에게
 * 예상 출력: > LED ON → [LCD] LED | ON / [응답] @ACK#LED!
 *            > >GET POT → [송신] GET POT → (상대 응답) [수신] @POT#300! / [LCD] POT: | 300
 * 인터넷   : 불필요 (WiFi/MQTT/NTP 사용 안 함)
 * 수정할 곳: [시험 수정 구간] 검색 → ①기능 스위치(USE_) ②핀 ③프레임 문자 ④통신 ⑤명령 처리 표 ⑥응답/표시 처리
 * 원본 대비: 원본 코드 없음(자체 템플릿). 교재 변수명(sensorName, sensorValue, frameStr, rLedPin, myServo, dht, lcd, Serial2/Serial3, sendData) 재사용
 * 검수 수정: TOUCH_ON_RELEASE 주석 정정 — 1 = HIGH→LOW(하강) = 터치 순간(교재 5-2, IM120710023 터치=LOW). 동작 코드는 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, CH2_TYPE 1·2·3, 전부켜기·최소 변형) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간: 기능 스위치] =====  1=사용, 0=미사용 (미사용 부품은 코드·초기화가 통째로 빠짐 → 안 꽂은 부품은 0)
#define USE_LED     1   // 단색 LED ON/OFF          명령: LED 1 / LED 0 / LED ON / LED OFF / LED TOGGLE
#define USE_PWM     1   // LED 밝기(같은 LED_PIN)    명령: PWM 0~1023
#define USE_RGB     0   // 3색 LED(캐소드 공통)      명령: RGB RED / RGB 0~7 / RGB 255,0,128 / RGB 255000128
#define USE_SERVO   0   // 서보 SG90                명령: SERVO 0~180
#define USE_DHT     0   // DHT22 온습도             명령: GET TEMP / GET HUMI / GET DHT (또는 그냥 DHT)
#define USE_TMP36   0   // TMP36 온도(A0)           명령: GET TMP (USE_DHT=0이면 GET TEMP도 TMP36)
#define USE_POT     1   // 가변저항(A0)             명령: GET POT
#define USE_LIGHT   0   // BH1750 조도(I2C, raw Wire) 명령: GET LIGHT
#define USE_LCD     0   // I2C LCD 16x2 (0이면 showLCD 내용이 시리얼 모니터에 [LCD]로 출력)
#define USE_CALC    1   // 계산기                   명령: 12+34 / CALC -3.5*2 / ADD 12,34
#define USE_TOUCH   0   // 터치·버튼 입력 → 누를 때마다 횟수를 상대에게 전송 (@TOUCH#n!)
#define USE_AUTO    0   // 자동 보고: AUTO_MS마다 AUTO_ITEM 값을 상대에게 전송 (@DHT#24.5,40.1!)
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 핀·상수] =====  (켠 부품만 신경 쓰면 됨. 겹치면 부팅 때 [핀 경고] 출력)
#define LED_PIN          D4    // 온보드 LED(GPIO2). 외부 LED는 D7 등으로 바꾸고 LED_ACTIVE_LOW 0
#define LED_ACTIVE_LOW   1     // 1: 온보드 LED(LOW=켜짐, 부논리) / 0: 외부 LED(HIGH=켜짐)
#define RGB_R_PIN        D7    // 교재 원본 R=D1 G=D2 B=D3. I2C LCD와 같이 쓰면 D7/D8/D3 (LORA_PROTOCOL §5)
#define RGB_G_PIN        D8
#define RGB_B_PIN        D3
#define RGB_ANODE        0     // 0: 캐소드 공통(교재) / 1: 애노드 공통
#define SERVO_PIN        D7    // 교재 서보 D7, attach(13,500,2400)
#define DHT_PIN          D7    // 교재 D7(GPIO13), 14주 강의 D6
#define TOUCH_PIN        D0    // 교재는 D4(온보드 LED와 겹침) → 기본 D0(폴링)
#define TOUCH_MODE       INPUT // 터치센서 INPUT / 버튼(GND로 누름)은 INPUT_PULLUP (D0은 풀업 없음)
#define TOUCH_ON_RELEASE 1     // 1: 교재 5-2처럼 HIGH→LOW(하강)에서 1회 = 터치·풀업 버튼을 누르는 순간 / 0: LOW→HIGH(상승) = 손 뗄 때 (이름과 달리 1이 "누를 때")
#define ANALOG_PIN       A0    // TMP36 또는 가변저항 (A0는 하나뿐 → 둘 중 하나만)
#define LCD_ADDR         0x27  // I2C LCD 주소 (화면이 안 나오면 0x3F)
#define BH1750_ADDR      0x23  // 조도센서 주소 (ADDR 핀 HIGH면 0x5C)
#define AUTO_ITEM        "POT" // 자동 보고 항목: TEMP / HUMI / DHT / TMP / LIGHT / POT
#define AUTO_MS          5000  // 자동 보고 주기(ms)
#define CALC_DECIMALS    2     // 계산 결과 소수 자릿수 (정수 결과는 소수점 없이 출력)
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 프레임] =====  과제 13주 형식 !CMD@VAL# 로 바꾸려면 세 줄을 '!' '@' '#'
#define FRAME_START      '@'   // 시작 문자 (교재 12·13장)
#define FRAME_SEP        '#'   // 구분 문자
#define FRAME_END        '!'   // 끝 문자
#define ACCEPT_ALT_FRAME 1     // 1: 다른 형식(@CMD#VAL! ↔ !CMD@VAL#)도 받아 줌
#define ACCEPT_PLAIN     1     // 1: 프레임 문자 없는 평문도 받음 (LED ON, LED=1, GET TEMP, 12+34, 3, reset)
#define REPLY_FRAME      1     // 1: 응답을 프레임으로 @TEMP#24.5!  /  0: 평문 TEMP=24.5
#define REPLY_ACK        1     // 1: 제어 명령 실행 후 @ACK#LED! 회신 / 0: 회신 안 함
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 통신] =====  통신 = 시리얼 모니터 + 두 번째 채널 1개 (둘 다 같은 processFrame, 답은 명령이 온 쪽으로)
#define CH2_TYPE     3         // 두 번째 채널: 1 = UART(보드 간 SoftwareSerial)  2 = 블루투스 HC-06  3 = LoRa RYLR896
#define SEND_PREFIX  '>'       // 시리얼 모니터에서 '>'로 시작하면 두 번째 채널(상대)로 전달 (예: >@GET#TEMP!), 아니면 이 보드에서 처리
#define UART_BAUD    9600      // (CH2_TYPE 1) 두 보드 동일
#define BT_BAUD      9600      // (CH2_TYPE 2) HC-06 공장값 9600 / 교재 38400 / 과제 13주 57600
#define BT_TIMEOUT   300       // (CH2_TYPE 2) 줄바꿈 없는 앱 대비 300ms
#define MY_ADDRESS   116       // (CH2_TYPE 3) 내 LoRa 주소
#define PEER_ADDRESS 115       // (CH2_TYPE 3) 상대 LoRa 주소
#define NETWORK_ID   6         // (CH2_TYPE 3) 두 보드 동일
#define RxPin        12        // D6(GPIO12) ← 상대 TX / HC-06 TXD / LoRa TXD
#if CH2_TYPE == 2
#define TxPin        13        // D7(GPIO13) → HC-06 RXD (교재 13장)
#else
#define TxPin        14        // D5(GPIO14) → 상대 RX / LoRa RXD
#endif
// ===== [수정 구간 끝] =====

// ---------- 공통 전역 변수 (교재 실험 12-5 변수명 재사용) ----------
String frameStr;              // 수신한 한 줄 (원문)
String sensorName;            // 해석된 명령(CMD), 대문자
String sensorValue;           // 해석된 값(VAL)
#define TO_COMM   0           // 응답 보낼 곳: 통신 채널(상대 보드/폰)
#define TO_SERIAL 1           // 응답 보낼 곳: 시리얼 모니터
int replyTo = TO_COMM;        // 마지막 명령이 온 곳 → sendFrame()이 그쪽으로 회신
int touchCount = 0;           // 터치 횟수 (USE_TOUCH, RESET 명령)
unsigned long lastAutoTime = 0;  // 자동 보고 이전 시간 (millis)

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

// ----- [블록 시작: 공통 도구] -----
// CSV 문자열에서 index번째(0부터) 항목 반환, 없으면 ""   예) csvField("12,34", 1) → "34"
String csvField(String s, int index) {
  int start = 0;
  for (int i = 0; i < index; i++) {
    start = s.indexOf(',', start);
    if (start < 0) return "";
    start++;
  }
  int end = s.indexOf(',', start);
  if (end < 0) end = s.length();
  String f = s.substring(start, end);
  f.trim();
  return f;
}

// CSV 항목 개수   예) csvCount("1,2,3") → 3
int csvCount(String s) {
  if (s.length() == 0) return 0;
  int n = 1;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s.charAt(i) == ',') n++;
  }
  return n;
}

// 숫자 문자열인지 검사: 앞 부호(+/-) 1개, 숫자, 소수점 1개만 허용   예) "-3.5" → true, "12a" → false
bool isNumberText(String s) {
  s.trim();
  if (s.length() == 0) return false;
  int start = 0;
  if (s.charAt(0) == '-' || s.charAt(0) == '+') start = 1;
  bool hasDigit = false;
  int dots = 0;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9') hasDigit = true;
    else if (c == '.') {
      dots++;
      if (dots > 1) return false;
    }
    else return false;
  }
  return hasDigit;
}

// 숫자 → 문자열: 정수면 소수점 없이("46"), 아니면 CALC_DECIMALS 자리("3.50")
String numText(double r) {
  if (r == (double)(long)r && r < 2000000000.0 && r > -2000000000.0) return String((long)r);
  return String(r, (unsigned char)CALC_DECIMALS);
}
// ----- [블록 끝: 공통 도구] -----

#if USE_LED || USE_PWM
// ----- [블록 시작: 출력-LED·PWM] -----
int ledLevel = 0;             // 현재 밝기 0~1023 (켜짐=1023, 꺼짐=0)

// LED 핀 초기화 (꺼진 상태로 시작)
void initLED() {
  pinMode(LED_PIN, OUTPUT);
  analogWriteRange(1023);     // 코어 3.x 기본 0~255 → 교재처럼 0~1023으로 통일
  setLED(false);
  pinUse(LED_PIN, "LED");
}

// LED 켜기(true)/끄기(false) — 부논리(온보드 LED) 자동 처리
void setLED(bool on) {
  if (on) ledLevel = 1023;
  else ledLevel = 0;
  if (LED_ACTIVE_LOW) digitalWrite(LED_PIN, on ? LOW : HIGH);
  else digitalWrite(LED_PIN, on ? HIGH : LOW);
}

// LED 밝기 0~1023 (PWM). 부논리면 반전해서 출력
void setPWM(int duty) {
  duty = constrain(duty, 0, 1023);
  ledLevel = duty;
  if (LED_ACTIVE_LOW) analogWrite(LED_PIN, 1023 - duty);
  else analogWrite(LED_PIN, duty);
}
// ----- [블록 끝: 출력-LED·PWM] -----
#endif

#if USE_RGB
// ----- [블록 시작: 출력-RGB] -----
const int rLedPin = RGB_R_PIN;  // 빨강 (교재 변수명)
const int gLedPin = RGB_G_PIN;  // 초록
const int bLedPin = RGB_B_PIN;  // 파랑

// RGB 핀 초기화 (꺼진 상태로 시작)
void initRGB() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWriteRange(1023);     // PWM 범위 0~1023
  setRGB(0, 0, 0);
  pinUse(rLedPin, "RGB_R");
  pinUse(gLedPin, "RGB_G");
  pinUse(bLedPin, "RGB_B");
}

// 색 값 0~255 세 개로 출력 (내부에서 0~1023 PWM으로 변환, 애노드 공통이면 반전)
void setRGB(int r, int g, int b) {
  int R = map(constrain(r, 0, 255), 0, 255, 0, 1023);
  int G = map(constrain(g, 0, 255), 0, 255, 0, 1023);
  int B = map(constrain(b, 0, 255), 0, 255, 0, 1023);
  if (RGB_ANODE) {
    R = 1023 - R;
    G = 1023 - G;
    B = 1023 - B;
  }
  analogWrite(rLedPin, R);
  analogWrite(gLedPin, G);
  analogWrite(bLedPin, B);
}

// 교재 RGBLED_Display(Num) 확장: 0꺼짐 1빨강 2초록 3파랑 4흰색 (+5노랑 6청록 7보라)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: setRGB(0, 0, 0);       Serial.println("LED 끄기"); break;
    case 1: setRGB(255, 0, 0);     Serial.println("빨간색 LED ON"); break;
    case 2: setRGB(0, 255, 0);     Serial.println("초록색 LED ON"); break;
    case 3: setRGB(0, 0, 255);     Serial.println("파란색 LED ON"); break;
    case 4: setRGB(255, 255, 255); Serial.println("백색 LED ON"); break;
    case 5: setRGB(255, 255, 0);   Serial.println("노란색 LED ON"); break;
    case 6: setRGB(0, 255, 255);   Serial.println("청록색 LED ON"); break;
    case 7: setRGB(255, 0, 255);   Serial.println("보라색 LED ON"); break;
  }
}

// RGB 값 해석: 이름(RED) / 번호(0~7) / CSV(255,0,128) / 9자리(255000128, 교재 12-5). 성공하면 true
bool setRGBByText(String v) {
  v.trim();
  v.toUpperCase();
  if (v == "OFF" || v == "BLACK") { RGBLED_Display(0); return true; }
  if (v == "RED")    { RGBLED_Display(1); return true; }
  if (v == "GREEN")  { RGBLED_Display(2); return true; }
  if (v == "BLUE")   { RGBLED_Display(3); return true; }
  if (v == "WHITE" || v == "ON") { RGBLED_Display(4); return true; }
  if (v == "YELLOW") { RGBLED_Display(5); return true; }
  if (v == "CYAN")   { RGBLED_Display(6); return true; }
  if (v == "MAGENTA" || v == "PURPLE") { RGBLED_Display(7); return true; }
  if (csvCount(v) == 3) {
    setRGB(csvField(v, 0).toInt(), csvField(v, 1).toInt(), csvField(v, 2).toInt());
    return true;
  }
  if (v.length() == 9 && isNumberText(v)) {
    setRGB(v.substring(0, 3).toInt(), v.substring(3, 6).toInt(), v.substring(6).toInt());
    return true;
  }
  if (v.length() == 1 && v.charAt(0) >= '0' && v.charAt(0) <= '7') {
    RGBLED_Display(v.toInt());
    return true;
  }
  return false;
}
// ----- [블록 끝: 출력-RGB] -----
#endif

#if USE_SERVO
// ----- [블록 시작: 출력-서보] -----
#include <Servo.h>            // 서보 라이브러리 (코어 내장)
Servo myServo;                // 교재 변수명
int servoAngle = 90;          // 현재 각도

// 서보 초기화: 교재 attach(핀, 500, 2400), 90도로 시작
void initServo() {
  myServo.attach(SERVO_PIN, 500, 2400);
  setServo(90);
  pinUse(SERVO_PIN, "SERVO");
}

// 서보 각도 0~180
void setServo(int angle) {
  angle = constrain(angle, 0, 180);
  servoAngle = angle;
  myServo.write(angle);
}
// ----- [블록 끝: 출력-서보] -----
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

#if USE_LCD || USE_LIGHT
// ----- [블록 시작: I2C 시작] -----
#include <Wire.h>             // I2C 라이브러리 (코어 내장)
// I2C 시작: SDA=D2(GPIO4), SCL=D1(GPIO5) 고정
void initI2C() {
  Wire.begin();
  pinUse(D1, "I2C SCL");
  pinUse(D2, "I2C SDA");
}
// ----- [블록 끝: I2C 시작] -----
#endif

#if USE_LIGHT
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

// ----- [블록 시작: 출력-LCD showLCD] -----
#if USE_LCD
#include <LiquidCrystal_I2C.h>  // LiquidCrystal I2C (Frank de Brabander)
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);  // 16열 2행

// LCD 초기화 (교재 10장: init → backlight)
void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
}
#endif

// 16칸으로 자르고 남는 칸은 공백으로 채움. "°" → LCD 도 문자(223)
String lcdPad(String s) {
  s.replace("°", String((char)223));
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// LCD 2줄 출력 (clear 없이 덮어써서 깜박임 없음). 시리얼 모니터에도 [LCD]로 출력 ※ 한글은 LCD에 안 나옴
void showLCD(String line1, String line2) {
#if USE_LCD
  lcd.setCursor(0, 0);
  lcd.print(lcdPad(line1));
  lcd.setCursor(0, 1);
  lcd.print(lcdPad(line2));
#endif
  Serial.println("[LCD] " + line1 + " | " + line2);
}
// ----- [블록 끝: 출력-LCD showLCD] -----

#if USE_CALC
// ----- [블록 시작: 계산기 calculate] -----
// "a 연산자 b" 계산 (+ - * / %). 음수(-3.5*-2), 실수, 공백 허용
// 결과 문자열 "46" / 오류면 "ERR:DIV0"(0으로 나누기) 또는 "ERR:FORMAT"(형식 오류)
String calculate(String expr) {
  expr.replace(" ", "");
  int opPos = -1;                           // 연산자 위치 (첫 글자는 부호일 수 있어 1부터 검사)
  for (int i = 1; i < (int)expr.length(); i++) {
    char c = expr.charAt(i);
    char prev = expr.charAt(i - 1);
    bool isOp = (c == '+' || c == '-' || c == '*' || c == '/' || c == '%');
    bool prevOp = (prev == '+' || prev == '-' || prev == '*' || prev == '/' || prev == '%');
    if (isOp && !prevOp) {                  // 앞 글자가 연산자면 부호(-)로 보고 건너뜀
      opPos = i;
      break;
    }
  }
  if (opPos < 0) return "ERR:FORMAT";
  String aStr = expr.substring(0, opPos);
  String bStr = expr.substring(opPos + 1);
  char op = expr.charAt(opPos);
  if (!isNumberText(aStr) || !isNumberText(bStr)) return "ERR:FORMAT";
  double a = aStr.toDouble();
  double b = bStr.toDouble();
  double r = 0;
  if (op == '+') r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) return "ERR:DIV0";
    r = a / b;
  }
  else if (op == '%') {
    if ((long)b == 0) return "ERR:DIV0";
    r = (long)a % (long)b;
  }
  Serial.println("계산: " + aStr + " " + String(op) + " " + bStr + " = " + numText(r));
  return numText(r);
}
// ----- [블록 끝: 계산기 calculate] -----
#endif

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

// ----- [블록 시작: 통신-MultiChannel] -----
#if CH2_TYPE == 1
// ---- 두 번째 채널 = UART (TPL_02와 같은 코드) ----
#include <SoftwareSerial.h>   // 소프트웨어 시리얼 (코어 내장)
SoftwareSerial Serial2(RxPin, TxPin);       // 보드 간 UART용

// 통신 초기화: 보드 간 UART
void initComm() {
  Serial2.begin(UART_BAUD);
  pinUse(RxPin, "UART RX");
  pinUse(TxPin, "UART TX");
  Serial.println("통신: UART(SoftwareSerial) " + String(UART_BAUD) + "bps");
}

// 한 줄 송신: 상대 보드로 (줄 끝 \r\n)
void commSend(String msg) {
  Serial2.println(msg);
  Serial.println("[송신] " + msg);
}

// 한 줄 수신: 상대 보드에서 '\n'까지 읽어 반환, 없으면 ""
String commReceive() {
  if (!Serial2.available()) return "";
  String line = Serial2.readStringUntil('\n');
  line.trim();                              // '\r' 제거
  return line;
}
#elif CH2_TYPE == 2
// ---- 두 번째 채널 = 블루투스 HC-06 (TPL_03과 같은 코드) ----
#include <SoftwareSerial.h>   // 소프트웨어 시리얼 (코어 내장)
SoftwareSerial Serial3(RxPin, TxPin);       // HC-06용 (교재 변수명 Serial3)
String btBuffer = "";                       // 블루투스 수신 글자 모음
unsigned long btLastTime = 0;               // 마지막 글자 받은 시간

// 통신 초기화: HC-06
void initComm() {
  Serial3.begin(BT_BAUD);
  pinUse(RxPin, "BT RX");
  pinUse(TxPin, "BT TX");
  Serial.println("통신: 블루투스 HC-06 " + String(BT_BAUD) + "bps");
}

// 한 줄 송신: 폰(블루투스)으로
void commSend(String msg) {
  Serial3.println(msg);
  Serial.println("[송신] " + msg);
}

// 한 줄 수신: '\n' 또는 프레임 끝 문자(@...!) 또는 BT_TIMEOUT 경과 시 한 줄 반환, 없으면 ""
// (폰 앱은 줄바꿈 없이 보내는 경우가 많아 교재 13-3처럼 끝 문자로도 끊음)
String commReceive() {
  bool done = false;
  while (Serial3.available() && !done) {
    char c = Serial3.read();
    btLastTime = millis();
    if (c == '\r') continue;
    if (c == '\n') {
      if (btBuffer.length() > 0) done = true;
      continue;
    }
    btBuffer += c;
    if (c == FRAME_END && btBuffer.length() > 1 && btBuffer.charAt(0) == FRAME_START) done = true;  // 프레임 완성
  }
  if (btBuffer.length() > 0 && millis() - btLastTime > BT_TIMEOUT) done = true;  // 줄바꿈 없이 끝난 경우
  if (!done) return "";
  String line = btBuffer;
  btBuffer = "";
  line.trim();
  return line;
}
#elif CH2_TYPE == 3
// ---- 두 번째 채널 = LoRa (TPL_04와 같은 코드) ----
#include <SoftwareSerial.h>   // 소프트웨어 시리얼 (코어 내장)
SoftwareSerial Serial2(RxPin, TxPin);       // LoRa 모듈용 (교재 변수명 Serial2)
#define DEBUG true            // LoRa 응답 디버깅 용도
String rcvString = "";        // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;            // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;               // 마지막 수신 세기(dBm)
int rxSNR = 0;                // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// 통신 초기화: LoRa
void initComm() {
  pinUse(RxPin, "LoRa RX");
  pinUse(TxPin, "LoRa TX");
  loraSetup();
  Serial.println("통신: LoRa 주소 " + String(MY_ADDRESS) + " → 상대 " + String(PEER_ADDRESS) + ", NETWORKID " + String(NETWORK_ID));
}

// 한 줄 송신: 상대 LoRa(PEER_ADDRESS)로
void commSend(String msg) {
  loraSend(PEER_ADDRESS, msg);
}

// 한 줄 수신: +RCV의 데이터만 반환, 없으면 ""
String commReceive() {
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[LoRa] 보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + " dBm, SNR " + String(rxSNR));
  return rx;
}
#else
#error "CH2_TYPE은 1, 2, 3 중 하나"
#endif

// 시리얼 모니터 입력: '>'로 시작하면 두 번째 채널로 전달, 아니면 이 보드에서 처리하고 답은 시리얼로
void serialMonitorInput() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  Serial.println("> " + cmd);
  if (cmd.charAt(0) == SEND_PREFIX) {
    String out = cmd.substring(1);
    out.trim();
    commSend(out);                          // 두 번째 채널(상대)로
    return;
  }
  replyTo = TO_SERIAL;                      // 시리얼에서 온 명령 → 답도 시리얼로
  if (parseFrame(cmd)) processFrame(sensorName, sensorValue);
}
// ----- [블록 끝: 통신-MultiChannel] -----

// ----- [블록 시작: 프레임 해석 parseFrame] -----
// 한 줄을 sensorName(명령, 대문자) / sensorValue(값)로 분해. 해석되면 true
//  ① 프레임: FRAME_START 명령 FRAME_SEP 값 FRAME_END  (시작 문자는 맨 앞, 끝 문자는 없어도 됨)
//  ② ACCEPT_ALT_FRAME 1이면 다른 형식(@#! ↔ !@#)도 시도   ③ ACCEPT_PLAIN 1이면 평문
bool parseFrame(String line) {
  line.trim();
  frameStr = line;
  if (line.length() == 0) return false;
  if (parseWith(line, FRAME_START, FRAME_SEP, FRAME_END)) return true;
#if ACCEPT_ALT_FRAME
  if (FRAME_START == '@') {
    if (parseWith(line, '!', '@', '#')) return true;
  } else {
    if (parseWith(line, '@', '#', '!')) return true;
  }
#endif
#if ACCEPT_PLAIN
  return parsePlain(line);
#else
  Serial.println("[무시] 프레임 형식 아님: " + line);
  return false;
#endif
}

// 시작 s, 구분 p, 끝 e 문자로 분해 (교재 12-5: substring(indexOf('@')+1, indexOf('#')))
bool parseWith(String line, char s, char p, char e) {
  if (line.charAt(0) != s) return false;
  int sepPos = line.indexOf(p, 1);
  int endPos;
  if (sepPos < 0) {                         // 값 없는 프레임 @RESET!
    endPos = line.indexOf(e, 1);
    if (endPos < 0) endPos = line.length();
    sensorName = line.substring(1, endPos);
    sensorValue = "";
  } else {
    endPos = line.indexOf(e, sepPos + 1);
    if (endPos < 0) endPos = line.length();  // 끝 문자 없음 (readStringUntil('!')로 읽은 경우)
    sensorName = line.substring(1, sepPos);
    sensorValue = line.substring(sepPos + 1, endPos);
  }
  sensorName.trim();
  sensorName.toUpperCase();
  sensorValue.trim();
  return sensorName.length() > 0;
}

// 평문 해석: "LED ON"·"LED=1" → LED / ON·1,  "12+34" → CALC,  "3" → NUM,  "reset" → RESET
bool parsePlain(String line) {
  if (isNumberText(line)) {                 // 숫자만 → NUM (예: 과제 14주 터치 카운트)
    sensorName = "NUM";
    sensorValue = line;
    return true;
  }
  char c0 = line.charAt(0);
  if ((c0 >= '0' && c0 <= '9') || c0 == '-' || c0 == '+' || c0 == '.') {  // 숫자로 시작 → 계산식
    sensorName = "CALC";
    sensorValue = line;
    return true;
  }
  int cut = line.indexOf(' ');              // 첫 공백 또는 '=' 에서 자름
  int eq = line.indexOf('=');
  if (eq >= 0 && (cut < 0 || eq < cut)) cut = eq;
  if (cut < 0) {
    sensorName = line;
    sensorValue = "";
  } else {
    sensorName = line.substring(0, cut);
    sensorValue = line.substring(cut + 1);
  }
  sensorName.trim();
  sensorName.toUpperCase();
  sensorValue.trim();
  return sensorName.length() > 0;
}
// ----- [블록 끝: 프레임 해석 parseFrame] -----

// ----- [블록 시작: 뼈대 receiveFrame·sendFrame] -----
// 통신 채널에서 한 줄 받아 해석. 새 명령이면 true (sensorName/sensorValue 채워짐)
bool receiveFrame() {
  String line = commReceive();
  if (line.length() == 0) return false;
  Serial.println("[수신] " + line);
  replyTo = TO_COMM;                        // 답은 통신 채널로
  return parseFrame(line);
}

// 메시지 조립 → 명령이 온 곳(replyTo)으로 전송.  REPLY_FRAME 1: @CMD#VAL!  0: CMD=VAL
void sendFrame(String cmd, String val) {
  String msg;
  if (REPLY_FRAME) msg = String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
  else msg = cmd + "=" + val;
  if (replyTo == TO_SERIAL) Serial.println("[응답] " + msg);
  else commSend(msg);
}
// ----- [블록 끝: 뼈대 receiveFrame·sendFrame] -----

// 조회 항목 값 읽기: TEMP / HUMI / DHT / TMP / LIGHT / POT → 값 문자열. 장치가 없거나 실패면 ""
String readItem(String item) {
  item.toUpperCase();
#if USE_DHT
  if (item == "TEMP") return readTemp();
  if (item == "HUMI") return readHumi();
  if (item == "DHT") {
    String t = readTemp();
    String h = readHumi();
    if (t == "" || h == "") return "";
    return t + "," + h;                     // "24.5,40.1"
  }
#endif
#if USE_TMP36
  if (item == "TMP" || item == "TEMP") return readTMP36();
#endif
#if USE_LIGHT
  if (item == "LIGHT") return readLight();
#endif
#if USE_POT
  if (item == "POT") return String(readPot());
#endif
  return "";
}

// 명령 처리 표: [요청] 제어·조회 → 실행 후 회신  /  [응답] TEMP·RES·ACK 등 → 표시만 (회신 안 함 = 핑퐁 방지)
void processFrame(String cmd, String val) {
  Serial.println("[명령] " + cmd + "  [값] " + val);
  String V = val;
  V.toUpperCase();

  // ===== [시험 수정 구간: 명령 처리] =====  (if 블록 하나 = 명령 하나. 복사해서 이름만 바꾸면 새 명령)
#if USE_LED
  // ----- [블록 시작: 명령-LED] -----
  if (cmd == "LED") {                       // @LED#1!  LED ON  LED OFF  LED TOGGLE
    if (V == "1" || V == "ON") setLED(true);
    else if (V == "0" || V == "OFF") setLED(false);
    else if (V == "TOGGLE") setLED(ledLevel == 0);
    else { sendFrame("ERR", "LED_VAL"); return; }
    if (ledLevel > 0) showLCD("LED", "ON");
    else showLCD("LED", "OFF");
    if (REPLY_ACK) sendFrame("ACK", "LED");
    return;
  }
  // ----- [블록 끝: 명령-LED] -----
#endif
#if USE_PWM
  // ----- [블록 시작: 명령-PWM] -----
  if (cmd == "PWM") {                       // @PWM#512!  (0~1023)
    if (!isNumberText(val)) { sendFrame("ERR", "PWM_VAL"); return; }
    setPWM(val.toInt());
    showLCD("PWM", String(ledLevel) + "/1023");
    if (REPLY_ACK) sendFrame("ACK", "PWM");
    return;
  }
  // ----- [블록 끝: 명령-PWM] -----
#endif
#if USE_RGB
  // ----- [블록 시작: 명령-RGB] -----
  if (cmd == "RGB") {                       // @RGB#RED!  @RGB#2!  @RGB#255,0,128!  @RGB#255000128!
    if (!setRGBByText(val)) { sendFrame("ERR", "RGB_VAL"); return; }
    showLCD("RGB", val);
    if (REPLY_ACK) sendFrame("ACK", "RGB");
    return;
  }
  // ----- [블록 끝: 명령-RGB] -----
#endif
#if USE_SERVO
  // ----- [블록 시작: 명령-SERVO] -----
  if (cmd == "SERVO") {                     // @SERVO#90!  (0~180)
    if (!isNumberText(val)) { sendFrame("ERR", "SERVO_VAL"); return; }
    setServo(val.toInt());
    showLCD("SERVO", String(servoAngle) + "°");
    if (REPLY_ACK) sendFrame("ACK", "SERVO");
    return;
  }
  // ----- [블록 끝: 명령-SERVO] -----
#endif
  // ----- [블록 시작: 명령-GET] -----
  // @GET#TEMP!  GET HUMI  GET DHT  GET LIGHT  GET POT  /  값 없이 온 TEMP·DHT 등도 조회 요청으로 처리 (교재 14-3 "DHT")
  if (cmd == "GET" || ((cmd == "TEMP" || cmd == "HUMI" || cmd == "DHT" || cmd == "TMP" || cmd == "LIGHT" || cmd == "POT") && val.length() == 0)) {
    String item = V;
    if (cmd != "GET") item = cmd;
    String v = readItem(item);
    if (v == "") { sendFrame("ERR", "NO_" + item); return; }
    showLCD(item + ":", v);
    sendFrame(item, v);                     // 응답 예: @TEMP#24.5!  @DHT#24.5,40.1!
    return;
  }
  // ----- [블록 끝: 명령-GET] -----
#if USE_CALC
  // ----- [블록 시작: 명령-CALC] -----
  if (cmd == "CALC" || cmd == "ADD" || cmd == "SUB" || cmd == "MUL" || cmd == "DIV") {
    String expr = val;                      // CALC: "12+34"  /  ADD·SUB·MUL·DIV: CSV "12,34"
    if (cmd == "ADD") expr = csvField(val, 0) + "+" + csvField(val, 1);
    if (cmd == "SUB") expr = csvField(val, 0) + "-" + csvField(val, 1);
    if (cmd == "MUL") expr = csvField(val, 0) + "*" + csvField(val, 1);
    if (cmd == "DIV") expr = csvField(val, 0) + "/" + csvField(val, 1);
    String r = calculate(expr);
    if (r.startsWith("ERR:")) {
      showLCD(expr, "Error " + r.substring(4));
      sendFrame("ERR", r.substring(4));     // @ERR#DIV0!  @ERR#FORMAT!
    } else {
      showLCD(expr, "= " + r);
      sendFrame("RES", r);                  // @RES#46!
    }
    return;
  }
  // ----- [블록 끝: 명령-CALC] -----
#endif
  // ----- [블록 시작: 명령-LCD·RESET·HELP] -----
  if (cmd == "LCD") {                       // @LCD#Hello!  @LCD#Hello,World!  (CSV면 1줄,2줄)
    if (csvCount(val) >= 2) showLCD(csvField(val, 0), csvField(val, 1));
    else showLCD(val, "");
    if (REPLY_ACK) sendFrame("ACK", "LCD");
    return;
  }
  if (cmd == "RESET") {                     // reset  (과제 14주: 카운트 0, LED OFF, LCD 0)
    touchCount = 0;
#if USE_LED
    setLED(false);
#endif
#if USE_RGB
    RGBLED_Display(0);
#endif
    showLCD("Count:", "0");
    if (REPLY_ACK) sendFrame("ACK", "RESET");
    return;
  }
  if (cmd == "HELP" || cmd == "?") {
    printHelp();
    return;
  }
  // ----- [블록 끝: 명령-LCD·RESET·HELP] -----
  // ===== [수정 구간 끝] =====

  // ===== [시험 수정 구간: 응답/표시 처리] =====  (상대가 보낸 결과 → 화면에 표시만, 회신 금지)
  // ----- [블록 시작: 응답 표시] -----
  if (cmd == "TEMP")  { showLCD("Temp:", val + "°C"); return; }
  if (cmd == "TMP")   { showLCD("TMP36:", val + "°C"); return; }
  if (cmd == "HUMI")  { showLCD("Humi:", val + "%"); return; }
  if (cmd == "DHT")   { showLCD("T:" + csvField(val, 0) + "°C", "H:" + csvField(val, 1) + "%"); return; }
  if (cmd == "LIGHT") { showLCD("Light:", val + " lux"); return; }
  if (cmd == "POT")   { showLCD("POT:", val); return; }
  if (cmd == "RES")   { showLCD("Result:", val); return; }
  if (cmd == "ERR")   { showLCD("Error:", val); return; }
  if (cmd == "ACK")   { Serial.println("[확인] 상대가 " + val + " 실행 완료"); return; }
  if (cmd == "TOUCH" || cmd == "NUM") { showLCD("Count:", val); return; }
  // ----- [블록 끝: 응답 표시] -----
  // ===== [수정 구간 끝] =====

  Serial.println("[알 수 없는 명령] " + cmd + "  (HELP 입력 시 명령 목록)");
  sendFrame("ERR", "UNKNOWN");
}

// 켜져 있는 명령 목록 출력
void printHelp() {
  Serial.println("----- 사용 가능한 명령 (프레임 " + String(FRAME_START) + "CMD" + String(FRAME_SEP) + "VAL" + String(FRAME_END) + " 또는 평문) -----");
#if USE_LED
  Serial.println(" LED 1 / LED 0 / LED ON / LED OFF / LED TOGGLE");
#endif
#if USE_PWM
  Serial.println(" PWM 0~1023");
#endif
#if USE_RGB
  Serial.println(" RGB RED|GREEN|BLUE|WHITE|YELLOW|CYAN|PURPLE|OFF / RGB 0~7 / RGB 255,0,128 / RGB 255000128");
#endif
#if USE_SERVO
  Serial.println(" SERVO 0~180");
#endif
  Serial.println(" GET TEMP|HUMI|DHT|TMP|LIGHT|POT (켠 센서만)");
#if USE_CALC
  Serial.println(" 12+34 / -3.5*2 / 7/0 / CALC 1+2 / ADD 12,34 / SUB / MUL / DIV");
#endif
  Serial.println(" LCD 글자 / LCD 1줄,2줄 / RESET / HELP");
}

// 입력 이벤트·주기 작업: 터치 카운트 전송, 자동 보고
void checkEvents() {
#if USE_TOUCH
  if (touchPressed()) {
    touchCount++;
    Serial.println("터치 입력 횟수 : " + String(touchCount));
    showLCD("Touch count:", String(touchCount));
    replyTo = TO_COMM;
    sendFrame("TOUCH", String(touchCount));   // @TOUCH#3!
  }
#endif
#if USE_AUTO
  // ----- [블록 시작: 타이밍-millis 주기] -----
  if (millis() - lastAutoTime >= AUTO_MS) {   // AUTO_MS가 지났는지 확인 (교재 1-7 millis 방식)
    lastAutoTime = millis();
    String v = readItem(AUTO_ITEM);
    if (v != "") {
      replyTo = TO_COMM;
      sendFrame(AUTO_ITEM, v);                // 예: @DHT#24.5,40.1!
    }
  }
  // ----- [블록 끝: 타이밍-millis 주기] -----
#endif
}

// USE_ 스위치로 켠 장치만 초기화
void initDevices() {
#if USE_LCD || USE_LIGHT
  initI2C();
#endif
#if USE_LCD
  initLCD();
#endif
#if USE_LED || USE_PWM
  initLED();
#endif
#if USE_RGB
  initRGB();
#endif
#if USE_SERVO
  initServo();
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
  initLight();
#endif
#if USE_TOUCH
  initTouch();
#endif
}

void setup() {
  Serial.begin(115200);       // 시리얼 모니터 115200
  delay(200);
  Serial.println();
  Serial.println("=== TPL_05_MultiChannel 시작 ===");
  initComm();                 // 통신 블록
  initDevices();              // 장치 블록
  showLCD("Multi Ready", "");
  printHelp();
}

void loop() {
  if (receiveFrame()) {                       // ① 통신 채널에서 한 줄 수신·해석
    processFrame(sensorName, sensorValue);    // ② 명령 표 처리 → ③ sendFrame()으로 회신 → ④ showLCD()로 표시
  }
  serialMonitorInput();                       // 시리얼 모니터 입력 (통신 블록에 정의)
  checkEvents();                              // 터치·자동 보고
}
