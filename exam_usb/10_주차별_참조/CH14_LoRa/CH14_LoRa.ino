// ================================================================
// CH14 LoRa (RYLR896 AT 명령) — 주차별 종합 참조
// 시험 활용: 아래 공통 블록을 맨 위에 복사하고, 패턴 블록에서 필요한
//           setup()/loop()를 골라 복사 → 붙여넣기
// ================================================================

// ----------------------------------------------------------------
// [필기] 핵심 개념
// ----------------------------------------------------------------
// LPWAN = Low Power Wide Area Network (저전력 장거리, 15km, 배터리 10년)
//   - 면허대역: LTE-M, NB-IoT(KT/LGU+)   비면허: LoRa(SKT), Sigfox
// LoRa = Long Range (Semtech, 2012, Cycleo 인수)
//   - 최대 50Kbps, 최대 1백만 노드, ISM 비면허 대역
//   - 국내: 920.9~923.3MHz (KR920), 유럽 868MHz, 북미 915MHz
// CSS(Chirp Spread Spectrum): up-chirp(주파수 증가) / down-chirp(주파수 감소)
//   SF 7~12 → SF 클수록: 감도↑, 거리↑, 전송속도↓, 전력↑
//   심볼율 = BW / 2^SF  /  DR0=SF12 250bps  DR5=SF7 5470bps
// LoRa vs LoRaWAN: LoRa=물리계층(Semtech), LoRaWAN=MAC계층(LoRa Alliance)
// RYLR896: Semtech SX1276, AT 명령, AES128, 3.3V(5V 금지), 115200bps 기본
// 오류코드: ERR=1(줄끝 없음) ERR=10(TX타임아웃) ERR=11(RX타임아웃)
//           ERR=12(CRC) ERR=13(240바이트 초과)
//
// AT 명령 순서 (setup에서 차례로):
//   AT                       → +OK
//   AT+RESET                 → +RESET +READY
//   AT+PARAMETER=10,7,1,7   → +OK  (SF10, BW125kHz, CR4/5, 프리앰블7)
//   AT+BAND=920900000        → +OK  (920.9MHz)
//   AT+ADDRESS=115           → +OK  (내 주소, 상대방은 별도)
//   AT+NETWORKID=6           → +OK  (두 보드 반드시 같아야)
// 송신: Serial2.print("AT+SEND=상대주소,길이,데이터\r\n")
// 수신: +RCV=보낸주소,길이,데이터,RSSI,SNR
// 모니터 줄끝: 손으로 AT 직접 입력 → "Both NL & CR"
//             readStringUntil('\n') 코드 → "새 줄"  (trim() 쓰면 둘 다 OK)
// 배선: RYLR896 VDD→3.3V, GND→GND, TXD→D6(GPIO12), RXD→D5(GPIO14)
//       주소는 0이면 브로드캐스트. NETWORKID 같아야 통신 가능.
// ----------------------------------------------------------------


// ================================================================
//  공통 블록 — 모든 LoRa 스케치 맨 위에 복사
// ================================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // 내 주소
#define PEER_ADDRESS 116    // 상대 주소
#define NETWORK_ID   6      // 두 보드 동일
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;          // 수신 메시지 보낸 주소
int rxRSSI    = 0;          // 수신 신호 세기

// AT 명령 전송 후 timeout(ms) 동안 응답 수집 (교수님 원본)
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

// LoRa 초기 설정 (AT 명령 순서 고정)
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

// 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 수신 → payload만 반환. 수신 없거나 +OK/+ERR이면 "" 반환
// 길이 필드 기반 → 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  data.trim();
  return data;
}
// ================================================================
//  공통 블록 끝
// ================================================================


// ================================================================
//  패턴 A — AT 터미널 (실습1 · 실험14-1)
//  용도: 시리얼 모니터 ↔ LoRa 모듈 직접 중계. 손으로 AT 명령 입력.
//  모니터 줄끝: "Both NL & CR"
// ================================================================
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  Serial.println("AT 터미널 준비. 모니터 줄끝 Both NL & CR");
}

void loop() {
  if (Serial2.available()) {        // LoRa → 모니터
    Serial.write(Serial2.read());
  }
  if (Serial.available()) {         // 모니터 → LoRa
    String cmd = "";
    while (Serial.available()) cmd += (char)Serial.read();
    Serial2.print(cmd);
  }
}


// ================================================================
//  패턴 B — 주기 송신 엔드노드 (실습2 · 실험14-2 엔드노드)
//  용도: 2초마다 "Welcome to Koreatech N" 게이트웨이로 전송
//  이 보드: MY_ADDRESS=115  /  게이트웨이: PEER_ADDRESS=116
// ================================================================
/*
int value = 0;
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  if (millis() - lastTime > 2000) {
    lastTime = millis();
    value++;
    String message = "Welcome to Koreatech " + String(value);
    loraSend(PEER_ADDRESS, message);
  }
}
*/


// ================================================================
//  패턴 C — 수신파싱 게이트웨이 (실습2 · 실험14-2 게이트웨이)
//  용도: 엔드노드가 보낸 메시지를 +RCV 파싱해서 Payload 출력
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
// ================================================================
/*
void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      Serial.println("Rx Data (Payload) : " + rxData);
      Serial.println("----------------------------");
    }
  }
}
*/


// ================================================================
//  패턴 D — 양방향 엔드노드 (실험14-3 · 가장 중요)
//  용도: 게이트웨이 명령 수신 → "DHT" 온습도 회신 / "LED ON·OFF" LED 제어
//  이 보드: MY_ADDRESS=115  /  게이트웨이: PEER_ADDRESS=116
//  추가 include: #include "DHT.h"
//  추가 핀: DHT22 → D7(GPIO13), 온보드 LED → D4(GPIO2, LOW=켜짐)
// ================================================================
/*
#include "DHT.h"
DHT dht(13, DHT22);   // D7

void setup() {
  Serial.begin(115200);
  loraSetup();
  dht.begin();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // LED 끄기 (부논리)
  Serial.println("DHT22 test!");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("Rx Data (Payload) : " + rx);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (rx == "DHT") {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    String msg = "<Temperature: " + String(t) + " / Humidity: " + String(h) + ">";
    loraSend(PEER_ADDRESS, msg);
  } else if (rx == "LED ON") {
    digitalWrite(LED_BUILTIN, LOW);   // 켜기
  } else if (rx == "LED OFF") {
    digitalWrite(LED_BUILTIN, HIGH);  // 끄기
  }
  // ===== [수정 구간 끝] =====
}
*/


// ================================================================
//  패턴 E — 양방향 게이트웨이 (실험14-3 · 명령 전송쪽)
//  용도: 모니터 한 줄 입력 → 엔드노드(115)로 전송, 응답 출력
//  모니터 줄끝: "새 줄" 권장 (trim() 추가돼 Both NL&CR도 가능)
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
// ================================================================
/*
void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  // 모니터 → 엔드노드 전송
  while (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (command.length() == 0) continue;
    Serial.println(command);
    loraSend(PEER_ADDRESS, command);
  }
  // 엔드노드 → 수신 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("----------------------------");
    Serial.println("Rx Data (Payload) : " + rx);
    Serial.println("----------------------------");
  }
}
*/


// ================================================================
//  패턴 F — 계산기 A(식 전송·결과 출력)
//  용도: 모니터에 "12+34" 입력 → B로 전송 → "결과: 12+34 = 46" 출력
//  이 보드: MY_ADDRESS=116  /  계산 보드 B: PEER_ADDRESS=115
//  메시지 형식: A→B 평문 "12+34"  /  B→A "RES=46" or "ERR=DIV0"
// ================================================================
/*
String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;
const unsigned long REPLY_TIMEOUT = 3000;

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, -3*-2, 7/2)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    waiting = false;
    if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
    else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
  }
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      lastExpr = expr;
      loraSend(PEER_ADDRESS, expr);
      waiting = true;
      sendTime = millis();
    }
  }
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] 응답 없음");
  }
}
*/


// ================================================================
//  패턴 G — 계산기 B(계산·회신)
//  용도: A에서 온 "12+34" 파싱·계산 → "RES=46" 또는 "ERR=DIV0" 회신
//  이 보드: MY_ADDRESS=115  /  전송 보드 A: PEER_ADDRESS=116
// ================================================================
/*
// ----- 계산기 함수 (여기부터 복사) -----
String calcError = "";
String calcText  = "";

bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

bool isNumber(String s) {
  if (s.length()==0) return false;
  int start=0;
  if (s.charAt(0)=='+' || s.charAt(0)=='-') start=1;
  int digits=0, dots=0;
  for (int i=start; i<(int)s.length(); i++) {
    char c=s.charAt(i);
    if (c>='0'&&c<='9') digits++;
    else if (c=='.') dots++;
    else return false;
  }
  return digits>0 && dots<=1;
}

int findOperator(String e) {
  for (int i=1; i<(int)e.length(); i++) {
    char c=e.charAt(i);
    char p=e.charAt(i-1);
    if (isOp(c) && (p>='0'&&p<='9'||p=='.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError=""; calcText="";
  expr.trim();
  expr.replace(" ","");
  int opPos = findOperator(expr);
  if (opPos<0) { calcError="FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos+1);
  if (!isNumber(left)||!isNumber(right)) { calcError="FORMAT"; return ""; }
  double a=left.toDouble(), b=right.toDouble(), r=0;
  if (op=='+') r=a+b;
  else if (op=='-') r=a-b;
  else if (op=='*') r=a*b;
  else if (op=='/') {
    if (b==0) { calcError="DIV0"; return ""; }
    r=a/b;
  }
  bool asInt = (left.indexOf('.')<0) && (right.indexOf('.')<0);
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);
  calcText = left+" "+String(op)+" "+right+" = "+res;
  return res;
}
// ----- 계산기 함수 끝 -----

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산 노드 B 대기 중");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String result = calculate(rx);
    String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
    if (calcError=="") Serial.println("계산: " + calcText);
    loraSend(PEER_ADDRESS, reply);
  }
}
*/


// ================================================================
//  패턴 H — 과제14 엔드노드 1183 (LCD + RGB + reset 수신)
//  용도: 게이트웨이(1184)에서 카운트값 수신 → LCD표시 + RGB 색 변경
//        "reset" 수신 → 카운트 0·LED OFF·LCD 초기화 → 게이트웨이에 reset 회신
//  추가 include: #include <Wire.h>  #include <LiquidCrystal_I2C.h>
//  LCD: I2C 0x27, 16x2  /  RGB(캐소드공통): R=D1(5) G=D2(4) B=D3(0)
//  이 보드: MY_ADDRESS=1183  /  게이트웨이: PEER_ADDRESS=1184
// ================================================================
/*
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== [시험 수정 구간] =====
#undef MY_ADDRESS
#undef PEER_ADDRESS
#define MY_ADDRESS   1183
#define PEER_ADDRESS 1184
#define PIN_R 5   // D1
#define PIN_G 4   // D2
#define PIN_B 0   // D3
// ===== [수정 구간 끝] =====

int count = 0;

void setRGB(int r, int g, int b) {
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Count: " + String(n));
  // 색 매핑 예시 (필요시 수정)
  if      (n % 4 == 1) setRGB(255,   0,   0);  // 빨강
  else if (n % 4 == 2) setRGB(  0, 255,   0);  // 초록
  else if (n % 4 == 3) setRGB(  0,   0, 255);  // 파랑
  else                 setRGB(255, 255,   0);  // 노랑
}

void setup() {
  Serial.begin(115200);
  lcd.init(); lcd.backlight();
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  setRGB(0, 0, 0);
  loraSetup();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("수신: " + rx);
  if (rx == "reset") {
    count = 0;
    setRGB(0, 0, 0);
    lcd.clear(); lcd.setCursor(0,0); lcd.print("Reset!");
    loraSend(PEER_ADDRESS, "reset_ok");
  } else {
    count = rx.toInt();
    showCount(count);
  }
}
*/


// ================================================================
//  패턴 I — 과제14 게이트웨이 1184 (터치카운트 전송 + reset 명령)
//  용도: 터치할 때마다 카운트++ → 엔드노드(1183)로 전송
//        모니터에 "reset" 입력 → 카운트 0·엔드노드에 "reset" 전송
//  터치스위치: D4(GPIO2, LOW=터치됨)
//  이 보드: MY_ADDRESS=1184  /  엔드노드: PEER_ADDRESS=1183
// ================================================================
/*
#undef MY_ADDRESS
#undef PEER_ADDRESS
#define MY_ADDRESS   1184
#define PEER_ADDRESS 1183
#define TOUCH_PIN 2   // D4

int count = 0;
bool lastTouch = false;

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  loraSetup();
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}

void loop() {
  // 터치 상승 엣지 감지 (눌림→떼면 카운트)
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);
  if (!nowTouch && lastTouch) {   // 뗄 때 카운트
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  lastTouch = nowTouch;

  // 모니터에서 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
  }

  // 엔드노드 응답 확인 (옵션)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);
}
*/
