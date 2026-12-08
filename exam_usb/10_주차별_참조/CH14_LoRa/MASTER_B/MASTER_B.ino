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
// [절전 사용 시] D0(GPIO16)→RST 연결 / RGB B LED 분리
// [시리얼] 115200 (B 모니터 디버그 출력용)
// [검증]  코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================


// ============================================================
// [0. 시험장 설정] — 여기부터 수정! 0=비활성화, 1=활성화
// ============================================================

// --- 기능 On/Off (0/1 변경만으로 라이브러리·코드 전체 포함/제외) ---
#define USE_LCD     1   // [수정] I2C LCD 16×2
#define USE_DHT     1   // [수정] DHT22 온습도  ※TOUCH/PIR과 D4 공유!
#define USE_TOUCH   0   // [수정] 터치 + 하드웨어 인터럽트  ※DHT/PIR과 D4 충돌!
#define USE_RGB     1   // [수정] RGB LED (D7·D8·D0)
#define USE_PWM     0   // [수정] RGB analogWrite PWM 밝기  ※D0(GPIO16) PWM 불가
#define USE_BH1750  0   // [수정] BH1750 조도 (I2C, Wire.h만 사용)
#define USE_SERVO   0   // [수정] SG90 서보  ※RGB R(D7)과 충돌! R_PIN 변경 필요
#define USE_SLEEP   0   // [수정] Deep Sleep  ※D0→RST 연결 / RGB B LED 분리 필요
#define USE_PIR     0   // [수정] PIR 모션  ※DHT/터치와 D4 충돌!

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
// 습도
#define HUMI_SHOW_SERIAL  1
#define HUMI_SHOW_LCD     1
#define HUMI_SEND_REPLY   1
#define HUMI_DIGITS       1
// 조도
#define LIGHT_SHOW_SERIAL 1
#define LIGHT_SHOW_LCD    1
#define LIGHT_SEND_REPLY  1
// 계산기
#define CALC_SHOW_SERIAL  1
#define CALC_SHOW_LCD     1
#define CALC_SEND_REPLY   1  // [수정] 1=계산 결과를 A로 회신

// --- 핀 번호 ---
#define TOUCH_PIN   2    // [수정] D4(GPIO2). DHT/PIR 충돌 시 변경
#define DHT_PIN     2    // [수정] D4(GPIO2). 터치/PIR 충돌 시 변경
#define PIR_PIN     2    // [수정] D4(GPIO2). DHT/터치 충돌 시 변경
#define LED_PIN     0    // [수정] D3(GPIO0) — 단색 외부 LED (D5는 LoRa TxPin 충돌)
#define R_PIN       13   // D7(GPIO13) — RGB R  [수정 불필요]
#define G_PIN       15   // D8(GPIO15) — RGB G  [수정 불필요]
#define B_PIN       16   // D0(GPIO16) — RGB B  ※PWM 불가 / Deep Sleep RST 충돌
#define SERVO_PIN   13   // D7(GPIO13) — 서보   ※RGB R과 충돌
#define ANALOG_PIN  A0   // 가변저항/TMP36

// --- RGB 색상 순환 배열 ---
// 값: 0=꺼짐, 1=빨강, 2=초록, 3=파랑, 4=흰색(R+G+B)
// [수정] 순서·개수 변경 가능. colorCount 도 함께 변경할 것
#define COLOR_COUNT 4
int colorOrder[COLOR_COUNT] = {0, 1, 2, 3};  // 꺼짐→빨강→초록→파랑

#define TOUCH_ACTIVE  HIGH   // [수정] 터치=HIGH (일반 모듈)
#define DEBOUNCE_MS   50     // [수정] 디바운싱 ms

// --- 타이머 ---
#define TIMER_DEFAULT_MS  200   // [수정] @timer 명령 기본 주기 ms

// --- 센서 임계값 ---
#define TEMP_THRESHOLD  30.0    // [수정] 온도 임계값 — 이 이상이면 RGB 빨강
#define LIGHT_THRESHOLD 100     // [수정] 조도 임계값 (lux)

// --- 절전 ---
#define SLEEP_SEC     5         // [수정] Deep Sleep 기본 시간 (초)
#define WAKE_LED      1         // [수정] 복귀 후 LED: 1=빨강, 2=초록, 3=파랑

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
volatile bool touchFlag = false;   // ISR set → loop 처리
bool lastTouchState     = !TOUCH_ACTIVE;
int  touchCount         = 0;
bool touchHeld          = false;   // touch3 용

// 타이머 관련 (millis 방식)
unsigned long lastTimerMs     = 0;
unsigned long timerIntervalMs = TIMER_DEFAULT_MS;

// 계산기
String calcError = "";
String calcText  = "";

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
// 지원 형식:
//   @CMD!       → cmd="CMD",  val=""
//   @CMD#VAL!   → cmd="CMD",  val="VAL"
//   !CMD@VAL#   → cmd="CMD",  val="VAL"   (과제 13주 형식)
//   "Get TEMP"  → cmd="GetTemp" 비교용 (startsWith 활용)
//   "12+34"     → cmd 그대로 (계산기 호환)
// ──────────────────────────────────────────────
String parseCmd(String raw) {
  raw.trim();
  if (raw.startsWith("@") && raw.endsWith("!")) {
    int hash = raw.indexOf('#');
    int endp = raw.length() - 1;        // '!' 위치
    if (hash > 0) return raw.substring(1, hash);   // "CALC"
    return raw.substring(1, endp);                   // "GetTemp"
  }
  if (raw.startsWith("!")) {
    int at = raw.indexOf('@');
    if (at > 1) return raw.substring(1, at);
  }
  // "Get TEMP" 형식 → "Get" 반환 (뒷부분은 val)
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
// 2행 출력: 행0=line0, 행1=line1
void lcdPrint2(String line0, String line1) {
  lcd.clear();
  lcd.setCursor(0, 0);  lcd.print(line0.substring(0, 16));
  lcd.setCursor(0, 1);  lcd.print(line1.substring(0, 16));
}
// 열·행 지정 출력 (val="col,row,text")
// 예: val="2,1,Hello" → lcd.setCursor(2,1), lcd.print("Hello")
void lcdPrintAt(String val) {
  int c1 = val.indexOf(',');
  int c2 = val.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) { lcdPrint2(val, ""); return; }
  int col  = val.substring(0, c1).toInt();         // 열 (0~15)
  int row  = val.substring(c1 + 1, c2).toInt();    // 행 (0~1)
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
// r,g,b: 0~255 (공통음극 — 값이 클수록 밝음)
void rgbSet(int r, int g, int b) {
  rgbRed = r;  rgbGreen = g;  rgbBlue = b;
  #if USE_PWM
    // [수정] 코어 3.x: 0~255 / 코어 2.x: 0~1023 (analogWriteRange(255) 추가)
    analogWrite(R_PIN, r);
    analogWrite(G_PIN, g);
    // [주의] B_PIN=D0(GPIO16) PWM 불가 → 임계값 127 기준 디지털 처리
    digitalWrite(B_PIN, (b > 127) ? HIGH : LOW);
  #else
    digitalWrite(R_PIN, (r > 0) ? HIGH : LOW);
    digitalWrite(G_PIN, (g > 0) ? HIGH : LOW);
    digitalWrite(B_PIN, (b > 0) ? HIGH : LOW);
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
// [센서 — DHT22]
// ──────────────────────────────────────────────
// 소수점 자릿수에 따라 float를 String으로 변환 (NaN 시 "ERR" 반환)
String fmtFloat(float v, int digits) {
  if (isnan(v)) return "ERR";
  if (digits <= 0) return String((int)round(v));
  return String(v, digits);
}

#if USE_DHT
void cmdGetTemp() {
  float t = dht.readTemperature();
  String s = fmtFloat(t, TEMP_DIGITS);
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
  String s = fmtFloat(h, HUMI_DIGITS);
  if (HUMI_SHOW_SERIAL) Serial.println("Humi: " + s + " %");
  #if USE_LCD
    if (HUMI_SHOW_LCD) lcdPrint2("Humi:", s + " %");
  #endif
  if (HUMI_SEND_REPLY) loraSend(PEER_ADDRESS, "Humi=" + s);
}
void cmdGetTH() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  String st = fmtFloat(t, TEMP_DIGITS);
  String sh = fmtFloat(h, HUMI_DIGITS);
  Serial.println("T=" + st + "C H=" + sh + "%");
  #if USE_LCD
    lcdPrint2("T:" + st + "C", "H:" + sh + "%");
  #endif
  loraSend(PEER_ADDRESS, "T=" + st + ",H=" + sh);
}
#else
// DHT 비활성화 시 오류 회신
void cmdGetTemp() { loraSend(PEER_ADDRESS, "ERR=NO_DHT"); }
void cmdGetHumi() { loraSend(PEER_ADDRESS, "ERR=NO_DHT"); }
void cmdGetTH()   { loraSend(PEER_ADDRESS, "ERR=NO_DHT"); }
#endif

// ──────────────────────────────────────────────
// [센서 — BH1750 조도 (Wire 직접, 별도 라이브러리 불필요)]
// ──────────────────────────────────────────────
#if USE_BH1750
uint16_t bh1750Read() {
  Wire.beginTransmission(0x23);  // ADDR→GND=0x23 / ADDR→VCC=0x5C
  Wire.write(0x20);              // One Time H-Resolution Mode
  Wire.endTransmission();
  delay(180);
  Wire.requestFrom(0x23, 2);
  uint16_t lux = 0;
  if (Wire.available() == 2) lux = (uint16_t)(Wire.read() << 8 | Wire.read()) * 10 / 12;
  return lux;
}
void cmdGetLight() {
  uint16_t lux = bh1750Read();
  String s = String(lux);
  if (LIGHT_SHOW_SERIAL) Serial.println("Light: " + s + " lx");
  #if USE_LCD
    if (LIGHT_SHOW_LCD) lcdPrint2("Light:", s + " lx");
  #endif
  if (LIGHT_SEND_REPLY) loraSend(PEER_ADDRESS, "Light=" + s);
  // [추가] 임계값 미만 시 LED ON:
  // digitalWrite(LED_PIN, (lux < LIGHT_THRESHOLD) ? HIGH : LOW);
}
#else
void cmdGetLight() { loraSend(PEER_ADDRESS, "ERR=NO_BH1750"); }
#endif

// ──────────────────────────────────────────────
// [센서 — 아날로그 (TMP36 / 가변저항)]
// ──────────────────────────────────────────────
void cmdGetAnalog() {
  int raw = analogRead(ANALOG_PIN);             // 0~1023
  float voltage   = raw / 1023.0 * 3.3;        // 전압(V)
  float tempTMP36 = (voltage * 1000.0 - 500.0) / 10.0;  // TMP36 섭씨
  // [수정] 가변저항이면 raw 또는 map(raw,0,1023,0,100) 으로 변경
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

// 첫 문자 '-' = 음수 → i=1에서 연산자 탐색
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
    long lb = (long)b;
    if (lb == 0) { calcError = "DIV0"; return ""; }
    r = (double)((long)a % lb);
  }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  // [수정] 소수점 자릿수: String(r,2) → String(r,1) 등으로 변경
  String res = (asInt && r == floor(r)) ? String((long)r) : String(r, 2);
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
    // [추가] 계산 결과로 RGB 제어:
    // double val = result.toDouble();
    // #if USE_RGB
    //   if (val < 0) rgbRed_(); else if (val == 0) rgbGreen_(); else rgbBlue_();
    // #endif
    // [추가] 계산 결과로 서보 제어:
    // #if USE_SERVO
    //   myServo.write(constrain((int)result.toDouble(), 0, 180));
    // #endif
    // [추가] 계산 결과로 PWM 밝기 제어:
    // #if USE_RGB && USE_PWM
    //   int bri = constrain((int)result.toDouble(), 0, 255);
    //   rgbSet(bri, bri, bri);  // 흰색 밝기 변경
    // #endif
  } else {
    if (CALC_SHOW_SERIAL) Serial.println("오류: " + calcError + " (" + expr + ")");
    #if USE_LCD
      if (CALC_SHOW_LCD) lcdPrint2(expr.substring(0, 16), "ERR:" + calcError);
    #endif
    if (CALC_SEND_REPLY) loraSend(PEER_ADDRESS, "ERR=" + calcError);
  }
}

// ──────────────────────────────────────────────
// [터치 + 하드웨어 인터럽트]
// RISING  : LOW→HIGH 순간 (터치 시작, 터치=HIGH 센서 기준)
// FALLING : HIGH→LOW 순간 (터치 해제, 터치=HIGH 센서 기준)
// CHANGE  : 양쪽 변화 모두
// [수정] 터치=LOW 센서이면 RISING↔FALLING 교체, TOUCH_ACTIVE=LOW
// ──────────────────────────────────────────────
#if USE_TOUCH
// ISR — volatile 변수 플래그만 set, 실제 처리는 loop()
void IRAM_ATTR touchISR() { touchFlag = true; }

// touch1: RISING마다 순방향 색상 순환
void startTouch1() {
  stopAllModes();  // 이전 모드 정지
  currentMode = MODE_TOUCH1;
  colorIdx    = 0;
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, RISING);
  Serial.println("[touch1] RISING(LOW→HIGH) 에지마다 순방향 순환");
  loraSend(PEER_ADDRESS, "ACK=touch1");
}
// touch2: FALLING마다 역방향 색상 순환
void startTouch2() {
  stopAllModes();
  currentMode = MODE_TOUCH2;
  colorIdx    = 0;
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);
  Serial.println("[touch2] FALLING(HIGH→LOW) 에지마다 역방향 순환");
  loraSend(PEER_ADDRESS, "ACK=touch2");
}
// touch3: 터치 유지 중 TIMER_DEFAULT_MS마다 색상 변경 (millis 방식)
// [대안] Timer1 하드웨어 인터럽트 방식은 파일 하단 주석 참조
void startTouch3() {
  stopAllModes();
  currentMode = MODE_TOUCH3;
  colorIdx    = 0;
  touchHeld   = false;
  Serial.println("[touch3] 터치 유지 중 " + String(TIMER_DEFAULT_MS) + "ms마다 색상 변경");
  loraSend(PEER_ADDRESS, "ACK=touch3");
}
// touch4: 터치 횟수 카운트 (RISING마다 +1)
void startTouch4() {
  stopAllModes();
  currentMode = MODE_TOUCH4;
  touchCount  = 0;
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, RISING);
  Serial.println("[touch4] 터치 횟수 카운트");
  loraSend(PEER_ADDRESS, "ACK=touch4");
}
#else
// 터치 비활성화 시 stub
void startTouch1() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
void startTouch2() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
void startTouch3() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
void startTouch4() { loraSend(PEER_ADDRESS, "ERR=NO_TOUCH"); }
#endif  // USE_TOUCH

// ──────────────────────────────────────────────
// [정지·초기화] — 모든 모드 종료
// ──────────────────────────────────────────────
void stopAllModes() {
  #if USE_TOUCH
    detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  #endif
  currentMode     = MODE_IDLE;
  timerIntervalMs = TIMER_DEFAULT_MS;
  touchFlag       = false;
  touchCount      = 0;
  colorIdx        = 0;
  touchHeld       = false;
}

// ──────────────────────────────────────────────
// [타이머 — millis 방식 @timer 명령]
// ──────────────────────────────────────────────
void cmdTimer(unsigned long ms) {
  if (ms == 0) ms = TIMER_DEFAULT_MS;
  stopAllModes();
  timerIntervalMs = ms;
  lastTimerMs     = millis();
  currentMode     = MODE_TIMER;
  colorIdx        = 0;
  Serial.println("[timer] " + String(ms) + "ms마다 색상 순환");
  loraSend(PEER_ADDRESS, "ACK=timer");
}

// ──────────────────────────────────────────────
// [서보모터]
// ──────────────────────────────────────────────
#if USE_SERVO
void cmdServo(int angle) {
  angle = constrain(angle, 0, 180);
  myServo.write(angle);
  Serial.println("[서보] " + String(angle) + "도");
  #if USE_LCD
    lcdPrint2("Servo:", String(angle) + " deg");
  #endif
  loraSend(PEER_ADDRESS, "ACK=Servo=" + String(angle));
}
#else
void cmdServo(int angle) { (void)angle; loraSend(PEER_ADDRESS, "ERR=NO_SERVO"); }
#endif

// ──────────────────────────────────────────────
// [LCD 명령] @LCD#text! 또는 @LCD#col,row,text!
// ──────────────────────────────────────────────
void cmdLCD(String val) {
  #if USE_LCD
    // 쉼표가 2개 이상이면 col,row,text 형식
    int c1 = val.indexOf(',');
    int c2 = (c1 >= 0) ? val.indexOf(',', c1 + 1) : -1;
    if (c1 >= 0 && c2 >= 0) {
      lcdPrintAt(val);
    } else {
      lcdPrint2(val, "");
    }
    loraSend(PEER_ADDRESS, "ACK=LCD");
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_LCD");
  #endif
}

// ──────────────────────────────────────────────
// [RGB 명령]
// ──────────────────────────────────────────────
void cmdSetRed(int v) {
  #if USE_RGB
    rgbSet(constrain(v, 0, 255), rgbGreen, rgbBlue);
    loraSend(PEER_ADDRESS, "ACK=Red=" + String(v));
  #endif
}
void cmdSetGreen(int v) {
  #if USE_RGB
    rgbSet(rgbRed, constrain(v, 0, 255), rgbBlue);
    loraSend(PEER_ADDRESS, "ACK=Green=" + String(v));
  #endif
}
void cmdSetBlue(int v) {
  #if USE_RGB
    rgbSet(rgbRed, rgbGreen, constrain(v, 0, 255));
    loraSend(PEER_ADDRESS, "ACK=Blue=" + String(v));
  #endif
}
void cmdSetRGB(String val) {
  // val = "255,128,0" → R,G,B
  #if USE_RGB
    int c1 = val.indexOf(',');
    int c2 = val.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) { loraSend(PEER_ADDRESS, "ERR=RGB_FMT"); return; }
    int r = constrain(val.substring(0, c1).toInt(), 0, 255);
    int g = constrain(val.substring(c1 + 1, c2).toInt(), 0, 255);
    int b = constrain(val.substring(c2 + 1).toInt(), 0, 255);
    rgbSet(r, g, b);
    loraSend(PEER_ADDRESS, "ACK=RGB");
  #else
    loraSend(PEER_ADDRESS, "ERR=NO_RGB");
  #endif
}
void cmdSetLED(String val) {
  if (val == "ON" || val == "1") {
    digitalWrite(LED_PIN, HIGH);
    loraSend(PEER_ADDRESS, "ACK=LED=ON");
  } else {
    digitalWrite(LED_PIN, LOW);
    loraSend(PEER_ADDRESS, "ACK=LED=OFF");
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
  loraSend(PEER_ADDRESS, "ACK=stop");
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
  loraSend(PEER_ADDRESS, "ACK=reset");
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
// [주의] 깨어난 후 loop() 이후가 아닌 setup()부터 재실행됨!
// [주의] D0(GPIO16)→RST 연결 필요 (업로드 완료 후 연결)
// [주의] D0에 연결된 RGB B LED 분리 필요 (USE_SLEEP=1 시)
// ──────────────────────────────────────────────
#if USE_SLEEP
void cmdSleep(String val) {
  unsigned long sec = (val.length() > 0 && val.toInt() > 0)
                      ? (unsigned long)val.toInt()
                      : (unsigned long)SLEEP_SEC;
  Serial.println("[sleep] " + String(sec) + "초 Deep Sleep 진입...");
  loraSend(PEER_ADDRESS, "SLEEP=" + String(sec));
  delay(500);  // 송신 완료 대기
  #if USE_RGB
    rgbOff();
  #endif
  #if USE_LCD
    lcd.clear();  lcd.print("Sleep " + String(sec) + "s...");
  #endif
  // RTC 메모리: 절전 복귀 판별용 플래그 저장
  rtcData.magic = RTC_MAGIC;
  rtcData.wakeCount++;
  ESP.rtcUserMemoryWrite(0, (uint32_t*)&rtcData, sizeof(rtcData));
  delay(100);
  ESP.deepSleep(sec * 1000000UL);  // 단위: 마이크로초 (sec × 10^6)
  // [주의] 아래 코드는 실행되지 않음 — deepSleep 후 setup()부터 재시작
}
#else
void cmdSleep(String val) { (void)val; loraSend(PEER_ADDRESS, "ERR=NO_SLEEP"); }
#endif

// ──────────────────────────────────────────────
// [명령 디스패처] — raw 수신 문자열 → 함수 호출
// ──────────────────────────────────────────────
void handleCommand(String raw) {
  if (raw.length() == 0) return;
  Serial.println("[수신] " + raw
                 + "  from:" + String(rxAddress)
                 + " RSSI:" + String(rxRSSI)
                 + " SNR:" + String(rxSNR));

  // --- reset / stop 먼저 처리 (다른 명령어보다 우선) ---
  if (raw == "reset" || raw == "@reset!") { cmdReset(); return; }
  if (raw == "stop"  || raw == "@stop!")  { cmdStop();  return; }

  String cmd = parseCmd(raw);
  String val = parseVal(raw);

  // --- 센서 ---
  if      (cmd == "GetTemp")   cmdGetTemp();
  else if (cmd == "GetHumi")   cmdGetHumi();
  else if (cmd == "GetTH")     cmdGetTH();
  else if (cmd == "GetLight")  cmdGetLight();
  else if (cmd == "GetAnalog") cmdGetAnalog();
  else if (cmd == "GetPIR")    cmdGetPIR();

  // --- 터치 모드 진입 ---
  else if (cmd == "touch1")  startTouch1();
  else if (cmd == "touch2")  startTouch2();
  else if (cmd == "touch3")  startTouch3();
  else if (cmd == "touch4")  startTouch4();

  // --- RGB·LED ---
  else if (cmd == "Red")     cmdSetRed(val.toInt());
  else if (cmd == "Green")   cmdSetGreen(val.toInt());
  else if (cmd == "Blue")    cmdSetBlue(val.toInt());
  else if (cmd == "RGB")     cmdSetRGB(val);
  else if (cmd == "LED")     cmdSetLED(val);

  // --- LCD ---
  else if (cmd == "LCD")     cmdLCD(val);

  // --- 계산기 ---
  else if (cmd == "CALC")    cmdCalc(val);

  // --- 서보 ---
  else if (cmd == "Servo")   cmdServo(val.toInt());

  // --- 타이머 ---
  else if (cmd == "timer")   cmdTimer((unsigned long)val.toInt());
  else if (cmd == "stop")    cmdStop();

  // --- 절전 ---
  else if (cmd == "sleep")   cmdSleep(val);

  // --- 시스템 ---
  else if (cmd == "reset")   cmdReset();
  else if (cmd == "status")  cmdStatus();
  else if (cmd == "help")    cmdHelp();

  // --- 호환: 프레임 없는 계산식 (N_A/N_B 호환) ---
  else if (findOperator(raw) >= 0)  cmdCalc(raw);

  // --- 미인식 명령 ---
  else {
    Serial.println("[?] 미인식: " + raw);
    loraSend(PEER_ADDRESS, "ERR=UNKNOWN:" + cmd.substring(0, 8));
  }
}

// ──────────────────────────────────────────────
// [지속 동작 처리] — loop() 매 반복 호출
// 터치/타이머 모드의 비동기 작업 처리
// ──────────────────────────────────────────────
void handleContinuous() {
  // --- touch1/2: 인터럽트 플래그 → 색상 변경 ---
  if ((currentMode == MODE_TOUCH1 || currentMode == MODE_TOUCH2) && touchFlag) {
    touchFlag = false;
    if (currentMode == MODE_TOUCH1) colorIdx = (colorIdx + 1) % COLOR_COUNT;  // 순방향
    else                            colorIdx = (colorIdx - 1 + COLOR_COUNT) % COLOR_COUNT;  // 역방향
    #if USE_RGB
      applyColor(colorIdx);
    #endif
    Serial.println("[touch] idx=" + String(colorIdx));
  }

  // --- touch3: 터치 유지 감지 + millis 타이머 ---
  if (currentMode == MODE_TOUCH3) {
    #if USE_TOUCH
      bool nowHeld = (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE);
      if (nowHeld && !touchHeld) {        // 터치 시작 순간
        touchHeld   = true;
        lastTimerMs = millis();
        colorIdx    = 0;
        #if USE_RGB
          applyColor(colorIdx);           // 즉시 첫 색상 출력
        #endif
      } else if (!nowHeld && touchHeld) { // 터치 해제 순간
        touchHeld = false;
        #if USE_RGB
          rgbOff();  // [수정] 마지막 색 유지하려면 이 줄 주석 처리
        #endif
      }
      if (touchHeld && millis() - lastTimerMs >= timerIntervalMs) {
        lastTimerMs = millis();
        colorIdx    = (colorIdx + 1) % COLOR_COUNT;
        #if USE_RGB
          applyColor(colorIdx);
        #endif
      }
    #endif
  }

  // --- touch4: 카운트 플래그 처리 ---
  if (currentMode == MODE_TOUCH4 && touchFlag) {
    touchFlag = false;
    touchCount++;
    Serial.println("[touch4] 횟수=" + String(touchCount));
    #if USE_LCD
      lcdPrint2("Touch cnt:", String(touchCount));
    #endif
    loraSend(PEER_ADDRESS, "CNT=" + String(touchCount));
    // [수정] 짝수/홀수 처리:
    // #if USE_RGB
    //   if (touchCount % 2 == 0) rgbGreen_(); else rgbRed_();
    // #endif
  }

  // --- MODE_TIMER: millis 방식 색상 순환 ---
  if (currentMode == MODE_TIMER) {
    if (millis() - lastTimerMs >= timerIntervalMs) {
      lastTimerMs = millis();
      colorIdx    = (colorIdx + 1) % COLOR_COUNT;
      #if USE_RGB
        applyColor(colorIdx);
      #endif
    }
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);

  // 핀 초기화
  #if USE_RGB
    pinMode(R_PIN, OUTPUT);  digitalWrite(R_PIN, LOW);
    pinMode(G_PIN, OUTPUT);  digitalWrite(G_PIN, LOW);
    #if !USE_SLEEP
      // Deep Sleep 비활성 시만 B_PIN 출력으로 사용
      // USE_SLEEP=1 시 D0→RST 연결 필요 → LED 분리할 것
      pinMode(B_PIN, OUTPUT);  digitalWrite(B_PIN, LOW);
    #endif
  #endif
  pinMode(LED_PIN, OUTPUT);  digitalWrite(LED_PIN, LOW);

  // LCD
  #if USE_LCD
    Wire.begin();
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.print("MASTER_B Ready");
  #endif

  // DHT
  #if USE_DHT
    dht.begin();
  #endif

  // BH1750 (별도 초기화 불필요 — 측정 시 명령 전송)

  // 서보
  #if USE_SERVO
    myServo.attach(SERVO_PIN, 500, 2400);  // [수정] min/max pulse us
    myServo.write(90);  // 초기 각도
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

  // Deep Sleep 복귀 판별
  #if USE_SLEEP
    if (ESP.rtcUserMemoryRead(0, (uint32_t*)&rtcData, sizeof(rtcData))) {
      if (rtcData.magic == RTC_MAGIC) {
        Serial.println("=== Deep Sleep 복귀 (깨어남 " + String(rtcData.wakeCount) + "회) ===");
        // 복귀 후 LED 점등
        #if USE_RGB
          if      (WAKE_LED == 1) rgbRed_();
          else if (WAKE_LED == 2) rgbGreen_();
          else if (WAKE_LED == 3) rgbBlue_();
        #endif
        loraSend(PEER_ADDRESS, "WAKE=" + String(rtcData.wakeCount));
        // [주의] 여기서 return하면 아래 초기 메시지 출력 건너뜀
        return;
      }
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

[변형03] 온도 계산 방식 변경
  정수 반올림:  String(round(t), 0)  →  fmtFloat(t, 0)
  floor/ceil:  String(floor(t))      or  String(ceil(t))
  단위변환:    float tf = t * 9.0/5.0 + 32;   // 섭씨→화씨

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
  또는 직접 변경: startTouch1() 내부에서
    attachInterrupt(..., touchISR, FALLING);
    MODE_TOUCH1 → 순방향 대신 역방향 처리

[변형07] 터치 순환에서 꺼짐 제외 (빨강→초록→파랑)
  colorOrder 배열에서 0 제거:
  #define COLOR_COUNT 3
  int colorOrder[COLOR_COUNT] = {1, 2, 3};

[변형08] 색상 순서 변경 (파랑→빨강→초록)
  int colorOrder[COLOR_COUNT] = {0, 3, 1, 2};

[변형09] touch3 타이머 주기 변경 (1초마다)
  timerIntervalMs = 1000;  // handleContinuous() 또는 cmdTimer()에서

[변형10] 0.2초 타이머를 Timer1 하드웨어 인터럽트로 구현
  — USE_TOUCH=1 필요
  — startTouch3() 내 타이머 시작:
    volatile bool timer1Flag = false;
    void IRAM_ATTR timer1ISR() { timer1Flag = true; }
    timer1_attachInterrupt(timer1ISR);
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
    timer1_write(1000000);  // TIM_DIV16=5MHz → 1000000 tick = 0.2s
    // 1초:5000000 / 2초:10000000
  — handleContinuous() touch3 블록에서 timerFlag 처리
  — 터치 해제 시: timer1_disable();
  — [주의] analogWrite(PWM)과 Timer1 동시 사용 주의

[변형11] 계산 결과 소수점 1자리
  — calculate() 내:
    String res = (asInt && r==floor(r)) ? String((long)r) : String(r,1);

[변형12] 계산 결과 음수=빨강, 0=초록, 양수=파랑
  — cmdCalc() 내 주석 해제:
    double val = result.toDouble();
    if (val < 0) rgbRed_(); else if (val==0) rgbGreen_(); else rgbBlue_();

[변형13] 나머지 연산자(%) 이미 구현됨
  — 입력 예: @CALC#10%3! → "RES=1"

[변형14] 쉼표 구분 여러 계산식 처리
  — handleCommand() 에서 "CALC" 처리 블록 교체:
    // "12+34,5*6" → 첫 항목만 처리
    int comma = val.indexOf(',');
    String first = (comma<0) ? val : val.substring(0, comma);
    cmdCalc(first);

[변형15] 5초 Deep Sleep
  #define USE_SLEEP  1  // D0→RST 연결 필수!
  #define SLEEP_SEC  5
  — A에서 @sleep! 전송 → B가 5초 절전 후 setup()부터 재실행

[변형16] 절전 복귀 판별 — RTC 메모리 활용
  — setup() 내 USE_SLEEP 블록: rtcData.magic == RTC_MAGIC 이면 복귀
  — wakeCount로 몇 번째 복귀인지 확인
  — 복귀 후 추가 작업: loraSend(PEER_ADDRESS, "WAKE=...") 이미 구현됨

[변형17] 서보 각도 제어 (계산 결과 → 서보)
  #define USE_SERVO 1
  — 주의: RGB R(D7)과 충돌 → R_PIN을 다른 핀으로 변경하거나 RGB R 미연결
  — cmdCalc() 내 주석 해제:
    myServo.write(constrain((int)result.toDouble(), 0, 180));

[변형18] PWM 밝기 제어 (계산 결과 → RGB 밝기)
  #define USE_PWM  1
  — 주의: D0(GPIO16) analogWrite 불가 — B_PIN은 디지털 처리
  — cmdCalc() 내 주석 해제:
    int bri = constrain((int)result.toDouble(), 0, 255);
    rgbSet(bri, bri, bri);

[변형19] 터치 카운트를 LCD와 A 모두 출력
  — handleContinuous() touch4 블록:
    loraSend(...) 이미 포함, LCD도 이미 포함

[변형20] @LCD#2,1,Hi! — 열2 행1에 Hi 표시
  — cmdLCD("2,1,Hi") → lcdPrintAt() 호출됨
  — setCursor(col, row): col=0~15, row=0(첫줄)~1(둘째줄) [0-based]

==============================================================
배선 메모 (GPIO 번호 ↔ D핀 대응)
  D0=GPIO16  D1=GPIO5  D2=GPIO4  D3=GPIO0
  D4=GPIO2   D5=GPIO14 D6=GPIO12 D7=GPIO13 D8=GPIO15
  A0=ADC(0~3.3V)
==============================================================
끝
==============================================================
*/
