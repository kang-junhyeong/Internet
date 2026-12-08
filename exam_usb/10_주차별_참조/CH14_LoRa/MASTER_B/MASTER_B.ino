// ============================================================
// [파일명] MASTER_B.ino
// [역할]  엔드노드 — LoRa 수신·명령 처리 / 센서·LCD·RGB·계산·터치·타이머·절전
// [보드]  ESP8266 NodeMCU (esp8266:esp8266:nodemcuv2)
// [배선 기본 구성]
//   LoRa  : VDD→3.3V / RXD→D5(GPIO14) / TXD→D6(GPIO12) / GND→GND
//   LCD   : VCC→5V / GND→GND / SDA→D2(GPIO4) / SCL→D1(GPIO5)
//   DHT22 : VCC→3.3V+10kΩ풀업 / DATA→D4(GPIO2) / GND→GND
//   RGB   : R→220Ω→D7(GPIO13) / G→220Ω→D8(GPIO15) / B→220Ω→D0(GPIO16)
//   터치  : VCC→3.3V / GND→GND / OUT→D4(GPIO2)   ← DHT와 D4 충돌!
//   BH1750: VCC→3.3V / GND→GND / SCL→D1 / SDA→D2 / ADDR→GND(0x23)
//   PIR   : VCC→5V / GND→GND / OUT→D4(GPIO2)     ← DHT/터치와 충돌!
//   서보  : GND→GND / VCC→5V / 신호→D7(GPIO13)   ← RGB R과 충돌!
//   단색LED: 양극→220Ω→D3(GPIO0) / 음극→GND  (D5는 LoRa TxPin과 충돌)
// [절전 사용 시] D0(GPIO16)→RST 연결 (업로드 완료 후) / RGB B LED 분리
// [시리얼] 115200 (B 모니터 디버그 출력용)
// [인터넷] 불필요
// [검증]  코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================


// ============================================================
// [0. 시험장 설정 — 섹션 0] — 여기부터 수정! 0=비활성화, 1=활성화
// ============================================================

// --- 타이머 방식 (INCLUDE보다 반드시 먼저 선언) ---
// 1=millis 폴링, 2=Ticker 소프트웨어, 3=Timer1 하드웨어 인터럽트
#define TIMER_METHOD      1

// --- 기능 On/Off (0/1 변경만으로 라이브러리·코드 전체 포함/제외) ---
#define USE_LCD     1   // [수정] I2C LCD 16×2
#define USE_DHT     1   // [수정] DHT22 온습도  ※TOUCH/PIR과 D4 공유!
#define USE_TOUCH   0   // [수정] 터치 + 하드웨어 인터럽트  ※DHT/PIR과 D4 충돌!
#define USE_RGB     1   // [수정] RGB LED (D7·D8·D0)
#define USE_PWM     0   // [수정] RGB analogWrite PWM 밝기
#define USE_BH1750  0   // [수정] BH1750 조도 (I2C, Wire.h만 사용)
#define USE_SERVO   0   // [수정] SG90 서보  ※RGB R(D7)과 충돌! R_PIN 변경 필요
#define USE_SLEEP   0   // [수정] Deep Sleep  ※D0→RST 연결 / RGB B LED 분리 필요
#define USE_PIR     0   // [수정] PIR 모션  ※DHT/터치와 D4 충돌!

// --- 편의 플래그 ---
#define USE_ACK     1   // [수정] 1=명령 수행 완료 ACK 회신, 0=회신 안 함
#define USE_DEBUG   1   // [수정] 1=디버그 시리얼 출력, 0=제거

// --- LoRa 주소 ---
#define MY_ADDRESS    115    // [수정] 이 보드 주소 (1~65535)
#define PEER_ADDRESS  116    // [수정] 게이트웨이 A 주소
#define NETWORK_ID    6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define LCD_ADDRESS   0x27   // [수정] LCD I2C 주소: 0x27 또는 0x3F

// --- 출력 대상 (센서별 독립 설정) ---
// 온도
#define TEMP_SHOW_SERIAL  1  // [수정] B 시리얼 출력
#define TEMP_SHOW_LCD     1  // [수정] B LCD 출력
#define TEMP_SEND_REPLY   1  // [수정] A로 회신
#define TEMP_DIGITS       1  // [수정] 소수점 자릿수 (0=정수, 1=0.1, 2=0.01)
#define TEMP_ROUND_MODE   0  // [수정] 0=소수점, 1=round, 2=floor, 3=ceil, 4=(int)버림
// 습도
#define HUMI_SHOW_SERIAL  1
#define HUMI_SHOW_LCD     1
#define HUMI_SEND_REPLY   1
#define HUMI_DIGITS       1
#define HUMI_ROUND_MODE   0  // [수정] 위와 동일
// 조도
#define LIGHT_SHOW_SERIAL 1
#define LIGHT_SHOW_LCD    1
#define LIGHT_SEND_REPLY  1
// 계산기
#define CALC_SHOW_SERIAL  1
#define CALC_SHOW_LCD     1
#define CALC_SEND_REPLY   1  // [수정] 1=계산 결과를 A로 회신
#define CALC_DIGITS       2  // [수정] 계산 결과 소수점 자릿수
#define CALC_FORCE_DECIMAL 0 // [수정] 1=정수도 소수점 표시, 0=정수는 정수형

// --- 핀 번호 ---
#define TOUCH_PIN   2    // [수정] D4(GPIO2). DHT/PIR 충돌 시 변경
#define DHT_PIN     2    // [수정] D4(GPIO2). 터치/PIR 충돌 시 변경
#define PIR_PIN     2    // [수정] D4(GPIO2). DHT/터치 충돌 시 변경
#define LED_PIN     0    // [수정] D3(GPIO0) — 단색 외부 LED
//   [경고] D3(GPIO0)=부팅 스트랩 핀. LED_PIN=0 사용 시 부팅에 영향 가능.
//          가능하면 D3은 LED_PIN으로 사용하지 말고 다른 핀을 사용할 것.
#define R_PIN       13   // D7(GPIO13) — RGB R  [수정 불필요]
#define G_PIN       15   // D8(GPIO15) — RGB G  [수정 불필요]
#define B_PIN       16   // D0(GPIO16) — RGB B  [수정 불필요]
//   [주의] B_PIN=D0(GPIO16): Deep Sleep RST 연결 시 분리 필요 (USE_SLEEP=1 시)
#define SERVO_PIN   13   // D7(GPIO13) — 서보   ※RGB R과 충돌
#define ANALOG_PIN  A0   // 가변저항/TMP36

// --- RGB 색상 순환 배열 ---
// 값: 0=꺼짐, 1=빨강, 2=초록, 3=파랑, 4=흰색(R+G+B)
// [수정] 순서·개수 변경 가능. COLOR_COUNT도 함께 변경할 것
#define COLOR_COUNT 4
int colorOrder[COLOR_COUNT] = {0, 1, 2, 3};  // 꺼짐→빨강→초록→파랑

#define TOUCH_ACTIVE      HIGH   // [수정] 터치=HIGH (일반 모듈)
#define TOUCH_INCLUDE_OFF 1      // [수정] 1=순환에 꺼짐 포함, 0=색상만 순환
#define TOUCH_START_COLOR 0      // [수정] 첫 터치 시 나타날 colorOrder 인덱스
#define TOUCH_RELEASE_OFF 1      // [수정] 1=touch3 해제 시 OFF, 0=마지막 색 유지
#define TOUCH_COUNT_EDGE  RISING // [수정] touch4 카운트 에지: RISING 또는 FALLING
#define RGB_COMMON_ANODE  0      // [수정] 0=공통음극, 1=공통양극
#define DEBOUNCE_MS       50     // [수정] 디바운싱 ms

// --- 타이머 ---
#define TIMER_DEFAULT_MS  200   // [수정] @timer 명령 기본 주기 ms
//   Timer1: TIM_DIV16=5MHz, 200ms = 200*5000 = 1000000 tick

// --- 센서 임계값 ---
#define TEMP_THRESHOLD  30.0    // [수정] 온도 임계값 — 이 이상이면 RGB 빨강
#define LIGHT_THRESHOLD 100     // [수정] 조도 임계값 (lux)

// --- PWM ---
#define PWM_MAX         255     // [수정] 255 또는 1023 (코어 버전에 따라)
//   코어 2.x 기본 0~1023 / 코어 3.x 기본 0~255
//   setup()에서 analogWriteRange(PWM_MAX) 호출로 통일

// --- 절전 ---
#define SLEEP_SEC     5         // [수정] Deep Sleep 기본 시간 (초)
#define WAKE_LED      1         // [수정] 복귀 후 LED: 1=빨강, 2=초록, 3=파랑

// ============================================================
// [배선 프리셋 주석]
// 부팅 스트랩 주의: D3(GPIO0) HIGH, D4(GPIO2) HIGH, D8(GPIO15) LOW 조건 필수
//
// [프리셋 1] LoRa + DHT + LCD + RGB (기본)
//   USE_LCD=1, USE_DHT=1, USE_TOUCH=0, USE_RGB=1, USE_PWM=0
//   DHT_PIN=2(D4), LCD SDA→D2, SCL→D1, RGB R→D7, G→D8, B→D0
//
// [프리셋 2] LoRa + 터치 + LCD + RGB
//   USE_LCD=1, USE_DHT=0, USE_TOUCH=1, USE_RGB=1
//   TOUCH_PIN=2(D4), LCD SDA→D2, SCL→D1, RGB R→D7, G→D8, B→D0
//
// [프리셋 3] LoRa + DHT + 터치 + RGB + LCD (D4 충돌 — 핀 변경 필요)
//   USE_LCD=1, USE_DHT=1, USE_TOUCH=1, USE_RGB=1
//   [주의] DHT_PIN != TOUCH_PIN 필수! 예: DHT_PIN=13(D7), TOUCH_PIN=2(D4)
//   단, D7=GPIO13은 RGB R(D7)과도 충돌 → R_PIN 변경 필요
//
// [프리셋 4] LoRa + Timer1 (TIMER_METHOD=3)
//   TIMER_METHOD=3, USE_TOUCH=1 또는 USE_RGB=1
//   [주의] Timer1과 analogWrite(PWM) 동시 사용 주의 → USE_PWM=0 권장
//
// [프리셋 5] LoRa + Deep Sleep (D0→RST / RGB B 분리)
//   USE_SLEEP=1, SLEEP_SEC=5, WAKE_LED=2
//   [배선] 업로드 완료 후 D0(GPIO16) → RST 점퍼선 연결
//   [배선] B_PIN(D0) RGB B LED 분리 (D0→RST 연결 시 충돌)
//
// [프리셋 6] LoRa + RGB PWM (USE_PWM=1)
//   USE_PWM=1, PWM_MAX=255
//   setup()에서 analogWriteRange(PWM_MAX) 자동 호출됨
//   D0(GPIO16)은 USE_SLEEP=0 시 analogWrite 지원됨
//
// [프리셋 7] LoRa + Servo (SERVO_PIN 변경 or RGB R 분리)
//   USE_SERVO=1, SERVO_PIN=13(D7) → RGB R과 충돌!
//   해결: R_PIN을 다른 핀으로 변경 또는 USE_RGB=0
// ============================================================


// ============================================================
// [충돌 체크] 아래 오류가 뜨면 위 설정·핀을 수정
// ============================================================
#if USE_DHT && USE_TOUCH && (DHT_PIN == TOUCH_PIN)
  #error "[충돌] DHT22와 터치센서가 같은 핀입니다. DHT_PIN 또는 TOUCH_PIN을 변경하거나 하나를 비활성화하세요."
#endif
#if USE_DHT && USE_PIR && (DHT_PIN == PIR_PIN)
  #error "[충돌] DHT22와 PIR이 같은 핀입니다. DHT_PIN 또는 PIR_PIN을 변경하거나 하나를 비활성화하세요."
#endif
#if USE_TOUCH && USE_PIR && (TOUCH_PIN == PIR_PIN)
  #error "[충돌] 터치센서와 PIR이 같은 핀입니다. 하나를 비활성화하세요."
#endif
#if USE_SERVO && USE_RGB && (SERVO_PIN == R_PIN)
  #warning "[경고] 서보와 RGB R이 같은 핀(D7)입니다. R_PIN을 변경하거나 USE_RGB=0으로 설정하세요."
#endif
#if (TIMER_METHOD == 3) && USE_PWM
  #warning "[경고] Timer1 하드웨어 인터럽트와 analogWrite(PWM)를 동시에 사용하면 충돌 가능. USE_PWM=0 권장."
#endif
// USE_SLEEP + USE_RGB: B_PIN 조건부 처리로 대응 (경고 대신 코드 수준 처리)
// ============================================================


// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>
#include <Wire.h>
#if USE_LCD
  #include <LiquidCrystal_I2C.h>
#endif
#if USE_DHT
  #include <DHT.h>
#endif
#if USE_SERVO
  #include <Servo.h>
#endif
#if TIMER_METHOD == 2
  #include <Ticker.h>
#endif


// ===== [2. GLOBAL] =====

// LoRa 공통 변수
#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int    rxAddress = 0;
int    rxRSSI    = 0;
int    rxSNR     = 0;

// 동작 모드
#define MODE_IDLE    0
#define MODE_TOUCH1  1   // 상승에지 RGB 순방향
#define MODE_TOUCH2  2   // 하강에지 RGB 역방향
#define MODE_TOUCH3  3   // 터치 유지+타이머 색상 변경
#define MODE_TOUCH4  4   // 터치 횟수 카운트
#define MODE_TIMER   5   // LoRa @timer 명령 색상 순환
int currentMode = MODE_IDLE;

// RGB 상태
int rgbRed   = 0;
int rgbGreen = 0;
int rgbBlue  = 0;
int colorIdx = 0;

// 터치 관련
volatile bool touchFlag   = false;   // ISR set → loop 처리
volatile unsigned long lastISRms = 0; // 디바운싱용 ISR 시각
bool lastTouchState       = !TOUCH_ACTIVE;
int  touchCount           = 0;
bool touchHeld            = false;   // touch3 용

// 타이머 관련
unsigned long lastTimerMs     = 0;
unsigned long timerIntervalMs = TIMER_DEFAULT_MS;

// Timer1 / Ticker 전역 선언
#if TIMER_METHOD == 3
  volatile bool timer1Flag = false;
  void IRAM_ATTR timer1ISR() { timer1Flag = true; }
#elif TIMER_METHOD == 2
  Ticker touchTicker;
  volatile bool timerTickFlag = false;
#endif

// 계산기
String calcError  = "";
String calcText   = "";
double calcResult = 0.0;  // 외부 활용용 (변형12 등)

// RTC 메모리 (절전 복귀 판별)
struct RtcData { uint32_t magic; int wakeCount; };
RtcData rtcData;
#define RTC_MAGIC 0xDEADBEEF

// 객체 선언 (조건부)
#if USE_LCD
  LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
#endif
#if USE_DHT
  DHT dht(DHT_PIN, DHT22);
#endif
#if USE_SERVO
  Servo myServo;
#endif


// ===== [3. FUNCTION] =====

// ──────────────────────────────────────────────
// [LoRa 공통]
// ──────────────────────────────────────────────
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) { char c = Serial2.read(); response += c; }
  }
  if (debug) Serial.print(response);
  return response;
}

void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return "";
  rxAddress = rcvString.substring(5, c1).toInt();
  int len   = rcvString.substring(c1 + 1, c2).toInt();
  if (c2 + 1 + len > (int)rcvString.length()) return "";
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = (c4 > 0) ? rcvString.substring(c3 + 1, c4).toInt() : 0;
  rxSNR  = (c4 > 0) ? rcvString.substring(c4 + 1).toInt()     : 0;
  data.trim();
  return data;
}

// ──────────────────────────────────────────────
// [명령어 파싱]
// ──────────────────────────────────────────────
String parseCmd(String raw) {
  raw.trim();
  if (raw.startsWith("@") && raw.endsWith("!")) {
    int hash = raw.indexOf('#');
    int endp = raw.length() - 1;
    if (hash > 0) return raw.substring(1, hash);
    return raw.substring(1, endp);
  }
  if (raw.startsWith("!")) {
    int at = raw.indexOf('@');
    if (at > 1) return raw.substring(1, at);
  }
  int sp = raw.indexOf(' ');
  if (sp > 0) return raw.substring(0, sp);
  return raw;
}

String parseVal(String raw) {
  raw.trim();
  if (raw.startsWith("@") && raw.endsWith("!")) {
    int hash = raw.indexOf('#');
    int endp = raw.length() - 1;
    if (hash > 0 && endp > hash) return raw.substring(hash + 1, endp);
    return "";
  }
  if (raw.startsWith("!")) {
    int at   = raw.indexOf('@');
    int hash = raw.lastIndexOf('#');
    if (at > 0 && hash > at) return raw.substring(at + 1, hash);
    return "";
  }
  int sp = raw.indexOf(' ');
  if (sp > 0) return raw.substring(sp + 1);
  return "";
}

// ──────────────────────────────────────────────
// [LCD 헬퍼]
// ──────────────────────────────────────────────
#if USE_LCD
void lcdPrint2(String line0, String line1) {
  lcd.clear();
  lcd.setCursor(0, 0);  lcd.print(line0.substring(0, 16));
  lcd.setCursor(0, 1);  lcd.print(line1.substring(0, 16));
}
void lcdPrintAt(String val) {
  int c1 = val.indexOf(',');
  int c2 = val.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) { lcdPrint2(val, ""); return; }
  int col  = val.substring(0, c1).toInt();
  int row  = val.substring(c1 + 1, c2).toInt();
  String s = val.substring(c2 + 1);
  col = constrain(col, 0, 15);
  row = constrain(row, 0, 1);
  lcd.setCursor(col, row);
  lcd.print(s.substring(0, 16 - col));
}
#endif

// ──────────────────────────────────────────────
// [RGB LED 헬퍼]
// ──────────────────────────────────────────────
#if USE_RGB
// r,g,b: 0~255
void rgbSet(int r, int g, int b) {
  rgbRed = r;  rgbGreen = g;  rgbBlue = b;
  #if USE_PWM
    analogWrite(R_PIN, r * PWM_MAX / 255);
    analogWrite(G_PIN, g * PWM_MAX / 255);
    #if !USE_SLEEP
      analogWrite(B_PIN, b * PWM_MAX / 255);  // USE_SLEEP=1 시 D0 사용 금지
    #endif
  #else
    #if RGB_COMMON_ANODE
      digitalWrite(R_PIN, (r > 0) ? LOW : HIGH);
      digitalWrite(G_PIN, (g > 0) ? LOW : HIGH);
      #if !USE_SLEEP
        digitalWrite(B_PIN, (b > 0) ? LOW : HIGH);
      #endif
    #else
      digitalWrite(R_PIN, (r > 0) ? HIGH : LOW);
      digitalWrite(G_PIN, (g > 0) ? HIGH : LOW);
      #if !USE_SLEEP
        digitalWrite(B_PIN, (b > 0) ? HIGH : LOW);
      #endif
    #endif
  #endif
}
void rgbOff()    { rgbSet(0,   0,   0);   }
void rgbRed_()   { rgbSet(255, 0,   0);   }
void rgbGreen_() { rgbSet(0,   255, 0);   }
void rgbBlue_()  { rgbSet(0,   0,   255); }
void rgbWhite()  { rgbSet(255, 255, 255); }

// colorOrder 배열 인덱스 → RGB 출력
void applyColor(int idx) {
  int c = colorOrder[idx % COLOR_COUNT];
  #if !TOUCH_INCLUDE_OFF
    // 꺼짐(0) 건너뜀
    if (c == 0) c = colorOrder[(idx + 1) % COLOR_COUNT];
  #endif
  switch (c) {
    case 0: rgbOff();    break;
    case 1: rgbRed_();   break;
    case 2: rgbGreen_(); break;
    case 3: rgbBlue_();  break;
    case 4: rgbWhite();  break;
    default: rgbOff();   break;
  }
}
#endif  // USE_RGB

// ──────────────────────────────────────────────
// [fmtFloat] ROUND_MODE에 따라 float를 String으로 변환
//   mode: 0=소수점, 1=round, 2=floor, 3=ceil, 4=(int)버림
// ──────────────────────────────────────────────
String fmtFloat(float v, int digits, int mode) {
  if (isnan(v)) return "ERR";
  switch (mode) {
    case 1: return String((int)round(v));
    case 2: return String((int)floor(v));
    case 3: return String((int)ceil(v));
    case 4: return String((int)v);
    default: // mode 0: 소수점 표시
      if (digits <= 0) return String((int)round(v));
      return String(v, digits);
  }
}
// 하위 호환 오버로드 (digits만 지정, mode=0)
String fmtFloat(float v, int digits) {
  return fmtFloat(v, digits, 0);
}

// ──────────────────────────────────────────────
// [센서 — DHT22]
// ──────────────────────────────────────────────
#if USE_DHT
void cmdGetTemp() {
  float t = dht.readTemperature();
  String s = fmtFloat(t, TEMP_DIGITS, TEMP_ROUND_MODE);
  if (TEMP_SHOW_SERIAL) Serial.println("Temp: " + s + " C");
  #if USE_LCD
    if (TEMP_SHOW_LCD) lcdPrint2("Temp:", s + " C");
  #endif
  if (TEMP_SEND_REPLY) loraSend(PEER_ADDRESS, "Temp=" + s);
  // [추가] 임계값 초과 시 RGB 빨강:
  // #if USE_RGB
  //   if (!isnan(t) && t >= TEMP_THRESHOLD) rgbRed_(); else rgbOff();
  // #endif
}
void cmdGetHumi() {
  float h = dht.readHumidity();
  String s = fmtFloat(h, HUMI_DIGITS, HUMI_ROUND_MODE);
  if (HUMI_SHOW_SERIAL) Serial.println("Humi: " + s + " %");
  #if USE_LCD
    if (HUMI_SHOW_LCD) lcdPrint2("Humi:", s + " %");
  #endif
  if (HUMI_SEND_REPLY) loraSend(PEER_ADDRESS, "Humi=" + s);
}
void cmdGetTH() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  String st = fmtFloat(t, TEMP_DIGITS, TEMP_ROUND_MODE);
  String sh = fmtFloat(h, HUMI_DIGITS, HUMI_ROUND_MODE);
  Serial.println("T=" + st + "C H=" + sh + "%");
  #if USE_LCD
    lcdPrint2("T:" + st + "C", "H:" + sh + "%");
  #endif
  loraSend(PEER_ADDRESS, "T=" + st + ",H=" + sh);
}
#else
void cmdGetTemp() { loraSend(PEER_ADDRESS, "ERR=NO_DHT"); }
void cmdGetHumi() { loraSend(PEER_ADDRESS, "ERR=NO_DHT"); }
void cmdGetTH()   { loraSend(PEER_ADDRESS, "ERR=NO_DHT"); }
#endif

// ──────────────────────────────────────────────
// [센서 — BH1750 조도 (Wire 직접)]
// ──────────────────────────────────────────────
#if USE_BH1750
uint16_t bh1750Read() {
  Wire.beginTransmission(0x23);
  Wire.write(0x20);  // One Time H-Resolution Mode
  Wire.endTransmission();
  delay(180);
  Wire.requestFrom(0x23, 2);
  if (Wire.available() != 2) return 0xFFFF;  // 측정 실패
  uint16_t lux = (uint16_t)(Wire.read() << 8 | Wire.read()) * 10 / 12;
  return lux;
}
void cmdGetLight() {
  uint16_t lux = bh1750Read();
  if (lux == 0xFFFF) {
    Serial.println("[BH1750] 측정 실패");
    loraSend(PEER_ADDRESS, "ERR=BH_FAIL");
    return;
  }
  String s = String(lux);
  if (LIGHT_SHOW_SERIAL) Serial.println("Light: " + s + " lx");
  #if USE_LCD
    if (LIGHT_SHOW_LCD) lcdPrint2("Light:", s + " lx");
  #endif
  if (LIGHT_SEND_REPLY) loraSend(PEER_ADDRESS, "Light=" + s);
}
#else
void cmdGetLight() { loraSend(PEER_ADDRESS, "ERR=NO_BH1750"); }
#endif

// ──────────────────────────────────────────────
// [센서 — 아날로그 (TMP36 / 가변저항)]
// ──────────────────────────────────────────────
void cmdGetAnalog() {
  int raw = analogRead(ANALOG_PIN);
  float voltage   = raw / 1023.0 * 3.3;
  float tempTMP36 = (voltage * 1000.0 - 500.0) / 10.0;
  Serial.println("ADC=" + String(raw) + " V=" + String(voltage, 2) + " T=" + String(tempTMP36, 1));
  #if USE_LCD
    lcdPrint2("ADC:" + String(raw), "T:" + String(tempTMP36, 1) + "C");
  #endif
  loraSend(PEER_ADDRESS, "ADC=" + String(raw) + ",T=" + String(tempTMP36, 1));
}

// ──────────────────────────────────────────────
// [PIR 모션 센서]
// ──────────────────────────────────────────────
#if USE_PIR
void cmdGetPIR() {
  int state = digitalRead(PIR_PIN);
  String msg = (state == HIGH) ? "PIR=DETECTED" : "PIR=CLEAR";
  Serial.println(msg);
  #if USE_LCD
    lcdPrint2("PIR:", (state == HIGH) ? "Motion!" : "Clear");
  #endif
  loraSend(PEER_ADDRESS, msg);
}
#else
void cmdGetPIR() { loraSend(PEER_ADDRESS, "ERR=NO_PIR"); }
#endif

// ──────────────────────────────────────────────
// [계산기] 사칙연산 + 나머지(%)
// ──────────────────────────────────────────────
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/' || c=='%'; }

bool isNumber(String s) {
  if (s.length() == 0) return false;
  int start = 0;
  if (s.charAt(0) == '+' || s.charAt(0) == '-') start = 1;
  int digits = 0, dots = 0;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9') digits++;
    else if (c == '.') dots++;
    else return false;
  }
  return digits > 0 && dots <= 1;
}

int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError = "";  calcText = "";
  expr.trim();  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  if (!isNumber(left) || !isNumber(right)) { calcError = "FORMAT"; return ""; }
  double a = left.toDouble(), b = right.toDouble(), r = 0;
  if      (op == '+') r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  else if (op == '%') {
    // 나머지 연산: 양쪽 모두 정수이어야 의미 있음
    if (left.indexOf('.') >= 0 || right.indexOf('.') >= 0) {
      calcError = "FORMAT"; return "";  // 소수점 입력 거부
    }
    long lb = (long)b;
    if (lb == 0) { calcError = "DIV0"; return ""; }
    r = (double)((long)a % lb);
  }
  calcResult = r;  // 외부 활용용 전역 저장
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  String res;
  if (CALC_FORCE_DECIMAL) {
    res = String(r, CALC_DIGITS);
  } else if (asInt && r == floor(r)) {
    res = String((long)r);
  } else {
    res = String(r, CALC_DIGITS);
  }
  calcText = left + String(op) + right;
  return res;
}

void cmdCalc(String expr) {
  String result = calculate(expr);
  if (calcError == "") {
    if (CALC_SHOW_SERIAL) Serial.println("계산: " + calcText + " = " + result);
    #if USE_LCD
      if (CALC_SHOW_LCD) lcdPrint2(expr.substring(0, 16), "= " + result.substring(0, 14));
    #endif
    if (CALC_SEND_REPLY) loraSend(PEER_ADDRESS, "RES=" + result);
    // [추가] 계산 결과로 RGB 제어 (calcResult 사용):
    // #if USE_RGB
    //   if (calcResult < 0) rgbRed_(); else if (calcResult == 0) rgbGreen_(); else rgbBlue_();
    // #endif
    // [추가] 계산 결과로 서보 제어:
    // #if USE_SERVO
    //   myServo.write(constrain((int)calcResult, 0, 180));
    // #endif
    // [추가] 계산 결과로 PWM 밝기 제어:
    // #if USE_RGB && USE_PWM
    //   int bri = constrain((int)calcResult, 0, 255);
    //   rgbSet(bri, bri, bri);
    // #endif
  } else {
    Serial.println("오류: " + calcError + " (" + expr + ")");
    #if USE_LCD
      if (CALC_SHOW_LCD) lcdPrint2(expr.substring(0, 16), "ERR:" + calcError);
    #endif
    if (CALC_SEND_REPLY) loraSend(PEER_ADDRESS, "ERR=" + calcError);
  }
}

// ──────────────────────────────────────────────
// [정지·초기화] — 모든 모드 종료
// ──────────────────────────────────────────────
void stopAllModes() {
  #if USE_TOUCH
    detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  #endif
  // 타이머 정지
  #if TIMER_METHOD == 3
    timer1_disable();
  #elif TIMER_METHOD == 2
    touchTicker.detach();
  #endif
  currentMode     = MODE_IDLE;
  timerIntervalMs = TIMER_DEFAULT_MS;
  touchFlag       = false;
  touchCount      = 0;
  colorIdx        = 0;
  touchHeld       = false;
}

// ──────────────────────────────────────────────
// [터치 + 하드웨어 인터럽트]
// ──────────────────────────────────────────────
#if USE_TOUCH
void IRAM_ATTR touchISR() { touchFlag = true; }

// touch1: RISING마다 순방향 색상 순환
void startTouch1() {
  stopAllModes();
  currentMode = MODE_TOUCH1;
  // 순방향: 첫 +1 후 TOUCH_START_COLOR가 되도록 초기화
  colorIdx = (TOUCH_START_COLOR - 1 + COLOR_COUNT) % COLOR_COUNT;
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, RISING);
  Serial.println("[touch1] RISING(LOW->HIGH) 에지마다 순방향 순환");
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=touch1");
  #endif
}
// touch2: FALLING마다 역방향 색상 순환
void startTouch2() {
  stopAllModes();
  currentMode = MODE_TOUCH2;
  // 역방향: 첫 -1 후 TOUCH_START_COLOR가 되도록 초기화
  colorIdx = (TOUCH_START_COLOR + 1) % COLOR_COUNT;
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);
  Serial.println("[touch2] FALLING(HIGH->LOW) 에지마다 역방향 순환");
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=touch2");
  #endif
}
// touch3: 터치 유지 중 타이머 색상 변경
void startTouch3() {
  stopAllModes();
  currentMode = MODE_TOUCH3;
  colorIdx    = 0;
  touchHeld   = false;
  #if TIMER_METHOD == 3
    Serial.println("[touch3] 터치 유지 중 Timer1 " + String(TIMER_DEFAULT_MS) + "ms마다 색상 변경");
  #elif TIMER_METHOD == 2
    Serial.println("[touch3] 터치 유지 중 Ticker " + String(TIMER_DEFAULT_MS) + "ms마다 색상 변경");
  #else
    Serial.println("[touch3] 터치 유지 중 millis " + String(TIMER_DEFAULT_MS) + "ms마다 색상 변경");
  #endif
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=touch3");
  #endif
}
// touch4: 터치 횟수 카운트
void startTouch4() {
  stopAllModes();
  currentMode = MODE_TOUCH4;
  touchCount  = 0;
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, TOUCH_COUNT_EDGE);
  Serial.println("[touch4] 터치 횟수 카운트");
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=touch4");
  #endif
}
#else
void startTouch1() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
void startTouch2() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
void startTouch3() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
void startTouch4() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
#endif  // USE_TOUCH

// ──────────────────────────────────────────────
// [타이머 — @timer 명령]
// ──────────────────────────────────────────────
void cmdTimer(unsigned long ms) {
  ms = (ms > 0) ? ms : (unsigned long)TIMER_DEFAULT_MS;
  stopAllModes();
  timerIntervalMs = ms;
  lastTimerMs     = millis();
  currentMode     = MODE_TIMER;
  colorIdx        = 0;
  Serial.println("[timer] " + String(ms) + "ms마다 색상 순환");
  // 타이머 시작
  #if TIMER_METHOD == 3
    timer1_isr_init();
    timer1_attachInterrupt(timer1ISR);
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
    // TIM_DIV16=5MHz, ms*5000 tick
    timer1_write((uint32_t)ms * 5000UL);
  #elif TIMER_METHOD == 2
    touchTicker.attach_ms(ms, []() { timerTickFlag = true; });
  #endif
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=timer");
  #endif
}

// ──────────────────────────────────────────────
// [서보모터]
// ──────────────────────────────────────────────
#if USE_SERVO
void cmdServo(int angle) {
  if (currentMode != MODE_IDLE) stopAllModes();
  angle = constrain(angle, 0, 180);
  myServo.write(angle);
  Serial.println("[서보] " + String(angle) + "도");
  #if USE_LCD
    lcdPrint2("Servo:", String(angle) + " deg");
  #endif
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=Servo=" + String(angle));
  #endif
}
#else
void cmdServo(int angle) { (void)angle; loraSend(PEER_ADDRESS, "ERR=NO_SERVO"); }
#endif

// ──────────────────────────────────────────────
// [LCD 명령]
// ──────────────────────────────────────────────
void cmdLCD(String val) {
  #if USE_LCD
    int c1 = val.indexOf(',');
    int c2 = (c1 >= 0) ? val.indexOf(',', c1 + 1) : -1;
    if (c1 >= 0 && c2 >= 0) {
      lcdPrintAt(val);
    } else {
      lcdPrint2(val, "");
    }
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=LCD");
    #endif
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_LCD");
  #endif
}

// ──────────────────────────────────────────────
// [RGB 명령]
// ──────────────────────────────────────────────
void cmdSetRed(int v) {
  if (currentMode != MODE_IDLE) stopAllModes();
  #if USE_RGB
    rgbSet(constrain(v, 0, 255), rgbGreen, rgbBlue);
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=Red=" + String(v));
    #endif
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_RGB");
  #endif
}
void cmdSetGreen(int v) {
  if (currentMode != MODE_IDLE) stopAllModes();
  #if USE_RGB
    rgbSet(rgbRed, constrain(v, 0, 255), rgbBlue);
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=Green=" + String(v));
    #endif
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_RGB");
  #endif
}
void cmdSetBlue(int v) {
  if (currentMode != MODE_IDLE) stopAllModes();
  #if USE_RGB
    rgbSet(rgbRed, rgbGreen, constrain(v, 0, 255));
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=Blue=" + String(v));
    #endif
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_RGB");
  #endif
}
void cmdSetRGB(String val) {
  if (currentMode != MODE_IDLE) stopAllModes();
  #if USE_RGB
    int c1 = val.indexOf(',');
    int c2 = val.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) { loraSend(PEER_ADDRESS, "ERR=RGB_FMT"); return; }
    int r = constrain(val.substring(0, c1).toInt(), 0, 255);
    int g = constrain(val.substring(c1 + 1, c2).toInt(), 0, 255);
    int b = constrain(val.substring(c2 + 1).toInt(), 0, 255);
    rgbSet(r, g, b);
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=RGB");
    #endif
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_RGB");
  #endif
}
void cmdSetLED(String val) {
  if (currentMode != MODE_IDLE) stopAllModes();
  if (val == "ON" || val == "1") {
    digitalWrite(LED_PIN, HIGH);
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=LED=ON");
    #endif
  } else {
    digitalWrite(LED_PIN, LOW);
    #if USE_ACK
      loraSend(PEER_ADDRESS, "ACK=LED=OFF");
    #endif
  }
}

// ──────────────────────────────────────────────
// [초기화·상태·도움말]
// ──────────────────────────────────────────────
void cmdStop() {
  stopAllModes();
  #if USE_RGB
    rgbOff();
  #endif
  Serial.println("[stop] 모든 모드 정지");
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=stop");
  #endif
}

void cmdReset() {
  stopAllModes();
  calcError = "";  calcText = "";
  #if USE_RGB
    rgbOff();
  #endif
  #if USE_LCD
    lcd.clear();
    lcd.setCursor(0, 0);  lcd.print("RESET OK");
  #endif
  digitalWrite(LED_PIN, LOW);
  Serial.println("[reset] 초기화 완료");
  #if USE_ACK
    loraSend(PEER_ADDRESS, "ACK=reset");
  #endif
}

void cmdStatus() {
  String s = "mode=" + String(currentMode);
  #if USE_RGB
    s += " R=" + String(rgbRed) + " G=" + String(rgbGreen) + " B=" + String(rgbBlue);
  #endif
  #if USE_TOUCH
    s += " touch=" + String(touchCount) + " held=" + String(touchHeld);
  #endif
  Serial.println("[status] " + s);
  loraSend(PEER_ADDRESS, "STATUS:" + s);
}

void cmdHelp() {
  Serial.println("[help] @GetTemp! @GetHumi! @GetTH! @GetLight! @GetAnalog! @GetPIR!");
  Serial.println("       @touch1! @touch2! @touch3! @touch4!");
  Serial.println("       @Red#N! @Green#N! @Blue#N! @RGB#R,G,B! @LED#ON/OFF!");
  Serial.println("       @LCD#text! @LCD#col,row,text! @CALC#expr! @Servo#deg!");
  Serial.println("       @timer#ms! @stop! @sleep! @sleep#N! @reset! @status!");
  loraSend(PEER_ADDRESS, "HELP:OK");
}

// ──────────────────────────────────────────────
// [Deep Sleep]
// ──────────────────────────────────────────────
#if USE_SLEEP
void cmdSleep(String val) {
  unsigned long sec = (val.length() > 0 && val.toInt() > 0)
                      ? (unsigned long)val.toInt()
                      : (unsigned long)SLEEP_SEC;
  Serial.println("[sleep] " + String(sec) + "초 Deep Sleep 진입...");
  loraSend(PEER_ADDRESS, "SLEEP=" + String(sec));
  delay(500);
  #if USE_RGB
    rgbOff();
  #endif
  #if USE_LCD
    lcd.clear();  lcd.print("Sleep " + String(sec) + "s...");
  #endif
  rtcData.magic = RTC_MAGIC;
  rtcData.wakeCount++;
  ESP.rtcUserMemoryWrite(0, (uint32_t*)&rtcData, sizeof(rtcData));
  delay(100);
  ESP.deepSleep(sec * 1000000UL);
}
#else
void cmdSleep(String val) { (void)val; loraSend(PEER_ADDRESS, "ERR=NO_SLEEP"); }
#endif

// ──────────────────────────────────────────────
// [명령 디스패처]
// ──────────────────────────────────────────────
void handleCommand(String raw) {
  if (raw.length() == 0) return;
  Serial.println("[수신] " + raw
                 + "  from:" + String(rxAddress)
                 + " RSSI:" + String(rxRSSI)
                 + " SNR:" + String(rxSNR));

  // reset / stop 먼저 처리
  if (raw == "reset" || raw == "@reset!") { cmdReset(); return; }
  if (raw == "stop"  || raw == "@stop!")  { cmdStop();  return; }

  // 대소문자 무시 별칭
  if (raw.equalsIgnoreCase("Get TEMP") || raw.equalsIgnoreCase("GetTemp")) { cmdGetTemp(); return; }
  if (raw.equalsIgnoreCase("Get HUMI") || raw.equalsIgnoreCase("GetHumi")) { cmdGetHumi(); return; }
  // @sleep (느낌표 없는 형식)
  if (raw == "@sleep") { cmdSleep(""); return; }

  String cmd = parseCmd(raw);
  String val = parseVal(raw);

  // 센서
  if      (cmd == "GetTemp")   cmdGetTemp();
  else if (cmd == "GetHumi")   cmdGetHumi();
  else if (cmd == "GetTH")     cmdGetTH();
  else if (cmd == "GetLight")  cmdGetLight();
  else if (cmd == "GetAnalog") cmdGetAnalog();
  else if (cmd == "GetPIR")    cmdGetPIR();

  // 터치 모드 진입
  else if (cmd == "touch1")  startTouch1();
  else if (cmd == "touch2")  startTouch2();
  else if (cmd == "touch3")  startTouch3();
  else if (cmd == "touch4")  startTouch4();

  // RGB·LED
  else if (cmd == "Red") {
    int v = (val.length() > 0) ? val.toInt() : 0;
    cmdSetRed(v);
  }
  else if (cmd == "Green") {
    int v = (val.length() > 0) ? val.toInt() : 0;
    cmdSetGreen(v);
  }
  else if (cmd == "Blue") {
    int v = (val.length() > 0) ? val.toInt() : 0;
    cmdSetBlue(v);
  }
  else if (cmd == "RGB")     cmdSetRGB(val);
  else if (cmd == "LED")     cmdSetLED(val);

  // LCD
  else if (cmd == "LCD")     cmdLCD(val);

  // 계산기
  else if (cmd == "CALC")    cmdCalc(val);

  // 서보
  else if (cmd == "Servo") {
    int angle = (val.length() > 0) ? val.toInt() : 90;
    cmdServo(angle);
  }

  // 타이머
  else if (cmd == "timer") {
    unsigned long ms = (val.length() > 0 && val.toInt() > 0) ? (unsigned long)val.toInt() : (unsigned long)TIMER_DEFAULT_MS;
    cmdTimer(ms);
  }
  else if (cmd == "stop")    cmdStop();

  // 절전
  else if (cmd == "sleep")   cmdSleep(val);

  // 시스템
  else if (cmd == "reset")   cmdReset();
  else if (cmd == "status")  cmdStatus();
  else if (cmd == "help")    cmdHelp();

  // 호환: 프레임 없는 계산식
  else if (findOperator(raw) >= 0)  cmdCalc(raw);

  // 미인식
  else {
    Serial.println("[?] 미인식: " + raw);
    loraSend(PEER_ADDRESS, "ERR=UNKNOWN:" + cmd.substring(0, 8));
  }
}

// ──────────────────────────────────────────────
// [지속 동작 처리]
// ──────────────────────────────────────────────
void handleContinuous() {
  // --- touch1/2: 인터럽트 플래그 → 디바운스 → 색상 변경 ---
  if ((currentMode == MODE_TOUCH1 || currentMode == MODE_TOUCH2) && touchFlag) {
    unsigned long now = millis();
    if (now - lastISRms >= (unsigned long)DEBOUNCE_MS) {
      lastISRms = now;
      touchFlag = false;
      if (currentMode == MODE_TOUCH1) colorIdx = (colorIdx + 1) % COLOR_COUNT;
      else                            colorIdx = (colorIdx - 1 + COLOR_COUNT) % COLOR_COUNT;
      #if USE_RGB
        applyColor(colorIdx);
      #endif
      #if USE_DEBUG
        Serial.println("[touch] idx=" + String(colorIdx));
      #endif
    } else {
      touchFlag = false;  // 디바운스 기간 내 무시
    }
  }

  // --- touch3: 터치 유지 감지 + 타이머 ---
  if (currentMode == MODE_TOUCH3) {
    #if USE_TOUCH
      bool nowHeld = (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE);
      if (nowHeld && !touchHeld) {
        touchHeld = true;
        colorIdx  = TOUCH_START_COLOR % COLOR_COUNT;
        #if USE_RGB
          applyColor(colorIdx);
        #endif
        // 타이머 시작
        #if TIMER_METHOD == 3
          timer1_isr_init();
          timer1_attachInterrupt(timer1ISR);
          timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
          timer1_write((uint32_t)(TIMER_DEFAULT_MS) * 5000UL);
        #elif TIMER_METHOD == 2
          touchTicker.attach_ms(TIMER_DEFAULT_MS, []() { timerTickFlag = true; });
        #else
          lastTimerMs = millis();
        #endif
      } else if (!nowHeld && touchHeld) {
        touchHeld = false;
        // 타이머 정지
        #if TIMER_METHOD == 3
          timer1_disable();
        #elif TIMER_METHOD == 2
          touchTicker.detach();
        #endif
        #if USE_RGB && TOUCH_RELEASE_OFF
          rgbOff();
        #endif
      }
      // 타이머 플래그 처리
      bool doStep = false;
      #if TIMER_METHOD == 3
        if (touchHeld && timer1Flag) { timer1Flag = false; doStep = true; }
      #elif TIMER_METHOD == 2
        if (touchHeld && timerTickFlag) { timerTickFlag = false; doStep = true; }
      #else
        if (touchHeld && millis() - lastTimerMs >= timerIntervalMs) { lastTimerMs = millis(); doStep = true; }
      #endif
      if (doStep) {
        colorIdx = (colorIdx + 1) % COLOR_COUNT;
        #if USE_RGB
          applyColor(colorIdx);
        #endif
      }
    #endif
  }

  // --- touch4: 카운트 플래그 처리 ---
  if (currentMode == MODE_TOUCH4 && touchFlag) {
    unsigned long now = millis();
    if (now - lastISRms >= (unsigned long)DEBOUNCE_MS) {
      lastISRms = now;
      touchFlag = false;
      touchCount++;
      Serial.println("[touch4] 횟수=" + String(touchCount));
      #if USE_LCD
        lcdPrint2("Touch cnt:", String(touchCount));
      #endif
      loraSend(PEER_ADDRESS, "CNT=" + String(touchCount));
    } else {
      touchFlag = false;
    }
  }

  // --- MODE_TIMER: 타이머 색상 순환 ---
  if (currentMode == MODE_TIMER) {
    bool doStep = false;
    #if TIMER_METHOD == 3
      if (timer1Flag) { timer1Flag = false; doStep = true; }
    #elif TIMER_METHOD == 2
      if (timerTickFlag) { timerTickFlag = false; doStep = true; }
    #else
      if (millis() - lastTimerMs >= timerIntervalMs) { lastTimerMs = millis(); doStep = true; }
    #endif
    if (doStep) {
      colorIdx = (colorIdx + 1) % COLOR_COUNT;
      #if USE_RGB
        applyColor(colorIdx);
      #endif
    }
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);

  // PWM 범위 설정 (코어 2.x/3.x 통일)
  #if USE_PWM
    analogWriteRange(PWM_MAX);
  #endif

  // 핀 초기화
  #if USE_RGB
    pinMode(R_PIN, OUTPUT);  digitalWrite(R_PIN, LOW);
    pinMode(G_PIN, OUTPUT);  digitalWrite(G_PIN, LOW);
    #if !USE_SLEEP
      pinMode(B_PIN, OUTPUT);  digitalWrite(B_PIN, LOW);
    #endif
  #endif
  pinMode(LED_PIN, OUTPUT);  digitalWrite(LED_PIN, LOW);

  // I2C 초기화 (LCD 또는 BH1750 중 하나라도 사용 시)
  #if USE_LCD || USE_BH1750
    Wire.begin();
  #endif

  // LCD
  #if USE_LCD
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.print("MASTER_B Ready");
  #endif

  // DHT
  #if USE_DHT
    dht.begin();
  #endif

  // 서보
  #if USE_SERVO
    myServo.attach(SERVO_PIN, 500, 2400);
    myServo.write(90);
  #endif

  // PIR
  #if USE_PIR
    pinMode(PIR_PIN, INPUT);
  #endif

  // 터치
  #if USE_TOUCH
    pinMode(TOUCH_PIN, INPUT);
  #endif

  // LoRa
  loraSetup();

  // Deep Sleep 복귀 처리
  #if USE_SLEEP
    String resetReason = ESP.getResetReason();
    bool isDeepSleepWake = (resetReason == "Deep-Sleep Wake");

    if (isDeepSleepWake) {
      bool rtcOk = ESP.rtcUserMemoryRead(0, (uint32_t*)&rtcData, sizeof(rtcData));
      if (rtcOk && rtcData.magic == RTC_MAGIC) {
        rtcData.wakeCount++;
        ESP.rtcUserMemoryWrite(0, (uint32_t*)&rtcData, sizeof(rtcData));
        Serial.println("=== Deep Sleep 복귀 (타이머 깨우기 " + String(rtcData.wakeCount) + "회) ===");
        #if USE_RGB
          if      (WAKE_LED == 1) rgbRed_();
          else if (WAKE_LED == 2) rgbGreen_();
          else if (WAKE_LED == 3) rgbBlue_();
        #endif
        #if USE_ACK
          loraSend(PEER_ADDRESS, "WAKE=" + String(rtcData.wakeCount));
        #endif
      } else {
        Serial.println("=== Deep Sleep 복귀 (RTC 데이터 없음) ===");
      }
      return;  // setup() 나머지 건너뜀
    }
    rtcData.magic = 0;  rtcData.wakeCount = 0;
  #endif

  Serial.println("\n=== MASTER_B 엔드노드 준비 ===");
  Serial.println("내 주소: " + String(MY_ADDRESS) + " / A 주소: " + String(PEER_ADDRESS));
  Serial.println("A에서 명령어 전송 대기 중...\n");
}


// ===== [5. LOOP] =====
void loop() {
  // --- (1) LoRa 수신 → 명령 처리 ---
  String rx = loraReceive();
  if (rx.length() > 0) {
    handleCommand(rx);
  }

  // --- (2) 지속 동작 처리 (터치/타이머 모드) ---
  handleContinuous();
}


/*
==============================================================
시험 변형 매뉴얼  (Ctrl+F 로 검색)
==============================================================

──────────────────────────────────────────────────────────────
[변형01] 온도를 LCD에만 출력 (시리얼·회신 비활성화)
  #define TEMP_SHOW_SERIAL  0
  #define TEMP_SHOW_LCD     1
  #define TEMP_SEND_REPLY   0

[변형02] 온도 소수점 둘째 자리
  #define TEMP_DIGITS  2

[변형03] 온도 반올림/버림/올림 처리
  TEMP_ROUND_MODE=1  → round()  → 정수
  TEMP_ROUND_MODE=2  → floor()  → 내림
  TEMP_ROUND_MODE=3  → ceil()   → 올림
  TEMP_ROUND_MODE=4  → (int)    → 버림
  TEMP_ROUND_MODE=0  → 소수점 (TEMP_DIGITS자리)
  단위변환:  float tf = t * 9.0/5.0 + 32;  // 섭씨→화씨 (cmdGetTemp 내 수정)

[변형04] 습도를 A로 회신, 온도는 LCD만
  #define TEMP_SEND_REPLY  0
  #define HUMI_SEND_REPLY  1
  #define HUMI_SHOW_LCD    0

[변형05] 온도 임계값 초과 시 RGB 빨강 점등
  — cmdGetTemp() 내 주석 해제:
  if (!isnan(t) && t >= TEMP_THRESHOLD) rgbRed_(); else rgbOff();
  — 임계값 변경: #define TEMP_THRESHOLD 25.0

[변형06] 하강에지 인터럽트로 색상 역순환
  startTouch2() 사용: A에서 @touch2! 전송

[변형07] 터치 순환에서 꺼짐 제외 (빨강→초록→파랑)
  방법1: colorOrder 배열 직접 변경
    #define COLOR_COUNT 3
    int colorOrder[COLOR_COUNT] = {1, 2, 3};
  방법2: TOUCH_INCLUDE_OFF 설정
    #define TOUCH_INCLUDE_OFF 0  // applyColor()에서 꺼짐 자동 건너뜀

[변형08] 색상 순서 변경 (파랑→빨강→초록)
  int colorOrder[COLOR_COUNT] = {0, 3, 1, 2};

[변형09] touch3 타이머 주기 변경 (1초마다)
  #define TIMER_DEFAULT_MS 1000

[변형10] 0.2초 타이머를 Timer1 하드웨어 인터럽트로 구현
  #define TIMER_METHOD 3   ← 이것만 변경하면 됨 (조립 불필요)
  #define TIMER_DEFAULT_MS 200
  — Timer1 ISR·enable·write가 이미 코드에 구현되어 있음
  — [주의] analogWrite(PWM)과 Timer1 동시 사용 주의 → USE_PWM=0 권장

[변형11] 계산 결과 소수점 1자리
  #define CALC_DIGITS 1

[변형12] 계산 결과 음수=빨강, 0=초록, 양수=파랑
  — cmdCalc() 내 주석 해제:
    if (calcResult < 0) rgbRed_(); else if (calcResult == 0) rgbGreen_(); else rgbBlue_();
  — calcResult 전역 변수에 계산 결과 double값이 저장되어 있음

[변형13] 나머지 연산자(%) 이미 구현됨
  — 입력 예: @CALC#10%3! → "RES=1"
  — 소수 입력 시 FORMAT 오류 반환

[변형14] 쉼표 구분 여러 계산식 처리
  — handleCommand() 에서 "CALC" 처리 블록:
    int comma = val.indexOf(',');
    String first = (comma<0) ? val : val.substring(0, comma);
    cmdCalc(first);

[변형15] 5초 Deep Sleep
  #define USE_SLEEP  1  // D0→RST 연결 필수!
  #define SLEEP_SEC  5

[변형16] 절전 복귀 판별 — RTC 메모리 활용
  — setup()의 USE_SLEEP 블록: ESP.getResetReason()=="Deep-Sleep Wake" 판별
  — wakeCount로 몇 번째 복귀인지 확인
  — 복귀 후 loraSend("WAKE=...") 자동 전송됨

[변형17] 서보 각도 제어
  #define USE_SERVO 1
  — RGB R(D7)과 충돌: R_PIN을 다른 핀으로 변경하거나 USE_RGB=0
  — cmdCalc() 내 주석 해제:
    myServo.write(constrain((int)calcResult, 0, 180));

[변형18] PWM 밝기 제어
  #define USE_PWM  1
  #define PWM_MAX  255
  — setup()에서 analogWriteRange(PWM_MAX) 자동 호출됨
  — USE_SLEEP=0이면 D0(GPIO16) analogWrite 지원됨
  — cmdCalc() 내 주석 해제:
    int bri = constrain((int)calcResult, 0, 255);
    rgbSet(bri, bri, bri);

[변형19] 터치 카운트를 LCD와 A 모두 출력
  — handleContinuous() touch4 블록에 loraSend·LCD 모두 포함됨

[변형20] @LCD#2,1,Hi! — 열2 행1에 Hi 표시
  — cmdLCD("2,1,Hi") → lcdPrintAt() 호출됨
  — setCursor(col, row): col=0~15, row=0(첫줄)~1(둘째줄)

==============================================================
배선 메모 (GPIO 번호 ↔ D핀 대응)
  D0=GPIO16  D1=GPIO5  D2=GPIO4  D3=GPIO0
  D4=GPIO2   D5=GPIO14 D6=GPIO12 D7=GPIO13 D8=GPIO15
  A0=ADC(0~3.3V)
==============================================================
끝
==============================================================
*/
