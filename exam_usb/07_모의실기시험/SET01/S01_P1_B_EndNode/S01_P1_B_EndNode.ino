/*
 * ==================================================================
 * 코드명   : S01_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET01 문제 1 (B 보드)
 * 구현 기능: LoRa 양방향 계산기 B 보드 (I2C 문자 LCD 출력)
 *            ① A가 보낸 "CALC:식" 을 계산 → "RES:값" / "ERR:코드" 회신, LCD 1행=식, 2행="=값" 또는 "ERR:코드"
 *            ② B 시리얼 모니터에 식을 입력하면 A에게 계산 요청 → 결과를 B 모니터와 LCD에 표시 (양방향)
 *            ③ 3초 안에 회신이 없으면 "TIMEOUT" (LCD 2행 "TIMEOUT")
 * 장/주차  : 14장 LoRa / 13주 + 10장 I2C LCD / 11주
 * 출처     : 자체 작성 — SET01/PROBLEM.md, LORA_PROTOCOL.md §3, 교수님 sendData()/AT 설정 순서(교재 실험 14-3),
 *            LCD 사용법 교재 10장(lcd.init/backlight/setCursor). 계산 함수는 L03_07 과 같은 로직
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1   (상대 보드: S01_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V), GND-GND, SCL-D1(GPIO5), SDA-D2(GPIO4), 주소 0x27(안 되면 0x3F)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6 / 920.9MHz
 * 메시지   : 요청 "CALC:12+34" / 응답 "RES:46" 또는 "ERR:DIV0|FORMAT|OVF"
 * 입력 예시/예상 출력:
 *   [A 모니터] 12+34                    [B 모니터] [수신] CALC:12+34 (RSSI -40)
 *              [송신] CALC:12+34                   계산: 12 + 34 = 46
 *              [수신] RES:46 (RSSI -41)            [송신] RES:46
 *              결과: 12+34 = 46                    [B LCD] 1행 "12+34"  2행 "=46"
 *   7/0  → [B LCD] 1행 "7/0"  2행 "ERR:DIV0"     -3.5*2 → 2행 "=-7.00"
 *   (B 모니터에서) 8*8 → [송신] CALC:8*8 → [수신] RES:64 → 결과: 8*8 = 64 / LCD "8*8" "=64"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, lcdAddress(0x27/0x3F), 타임아웃, 접두어
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27      // LCD I2C 주소 (안 나오면 0x3F)
#define lcdColumns 16
#define lcdRows    2
const unsigned long REPLY_TIMEOUT = 3000;  // 회신 대기 시간(ms)
const String REQ_HEAD = "CALC:";
const String RES_HEAD = "RES:";
const String ERR_HEAD = "ERR:";
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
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
  if (debug) {
    Serial.print(response);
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

// 상대에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄에서 데이터만 꺼냄 (길이 필드 사용). +RCV가 아니면 ""
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}


#include <Wire.h>
#include <LiquidCrystal_I2C.h>   // LCD 라이브러리 (교재 10장)
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);

// LCD 두 줄 표시 (16자 넘으면 잘라서)
void lcdShow(String line0, String line1) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line0.substring(0, lcdColumns));
  lcd.setCursor(0, 1);
  lcd.print(line1.substring(0, lcdColumns));
}

// ===== 계산기 공통 함수 (L03_07 과 같은 로직) =====
#define CALC_LIMIT 1e15
String calcError = "";       // "" 정상 / DIV0 / FORMAT / OVF
String calcText  = "";       // 예) "12 + 34 = 46"

// 숫자 또는 소수점 글자인지
bool isDigitOrDot(char c) {
  return (c >= '0' && c <= '9') || c == '.';
}

// 사칙연산 기호인지
bool isOp(char c) {
  return c == '+' || c == '-' || c == '*' || c == '/';
}

// [부호]숫자[.숫자] 형식인지
bool isNumber(String s) {
  int len = s.length();
  if (len == 0) return false;
  int start = 0;
  if (s.charAt(0) == '+' || s.charAt(0) == '-') start = 1;
  int digits = 0, dots = 0;
  for (int i = start; i < len; i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9') digits++;
    else if (c == '.') dots++;
    else return false;
  }
  return (digits > 0 && dots <= 1);
}

// 숫자 사이 공백("1 2+3") 검사
bool hasSpaceInNumber(String e) {
  int len = e.length();
  for (int i = 0; i < len; i++) {
    if (e.charAt(i) != ' ') continue;
    int p = i - 1; while (p >= 0 && e.charAt(p) == ' ') p--;
    int n = i + 1; while (n < len && e.charAt(n) == ' ') n++;
    if (p >= 0 && n < len && isDigitOrDot(e.charAt(p)) && isDigitOrDot(e.charAt(n))) return true;
  }
  return false;
}

// 둘 다 정수 입력이고 결과도 정수면 "46", 아니면 소수 2자리 "3.50"
String formatNumber(double v, bool asInt) {
  if (v == 0) v = 0;
  if (asInt && v == floor(v)) return String((long long)v);
  return String(v, 2);
}

// 왼쪽 수, 연산자, 오른쪽 수로 계산 (오류면 "" + calcError)
String calcParts(String left, char op, String right) {
  calcError = "";
  calcText = "";
  if (!isNumber(left) || !isNumber(right)) { calcError = "FORMAT"; return ""; }
  double a = left.toDouble();
  double b = right.toDouble();
  double r = 0;
  if (op == '+') r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  else { calcError = "FORMAT"; return ""; }
  if (isnan(r) || fabs(r) >= CALC_LIMIT) { calcError = "OVF"; return ""; }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  String result = formatNumber(r, asInt);
  calcText = left + " " + String(op) + " " + right + " = " + result;
  return result;
}

// 연산자 위치: 맨 앞 '-'와 연산자 뒤 '-'는 부호로 취급
int findOperator(String e) {
  int len = e.length();
  for (int i = 1; i < len; i++) {
    if (isOp(e.charAt(i)) && isDigitOrDot(e.charAt(i - 1))) return i;
  }
  return -1;
}

// "a 연산자 b" 계산
String calculate(String expr) {
  calcError = "";
  calcText = "";
  expr.trim();
  if (hasSpaceInNumber(expr)) { calcError = "FORMAT"; return ""; }
  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  return calcParts(left, op, right);
}
// ===== 계산기 공통 함수 끝 =====

String lastExpr = "";            // 내가 마지막으로 보낸 식
bool waiting = false;            // 회신 대기 중인지
unsigned long sendTime = 0;      // 보낸 시각

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcdShow("LoRa CALC (B)", "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  lcdShow("LoRa CALC (B)", "Ready");
  Serial.println("[B] 대기 중. B 모니터에 식을 입력하면 A에게 계산 요청");
}

void loop() {
  // 1) LoRa 수신 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 입력 → A로 계산 요청 (양방향)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println(cmd);
      lastExpr = cmd;
      lcdShow(cmd, "wait...");
      loraSend(PEER_ADDRESS, REQ_HEAD + cmd);
      waiting = true;
      sendTime = millis();
    }
  }

  // 3) 회신 타임아웃
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("TIMEOUT");
    lcdShow(lastExpr, "TIMEOUT");
  }
}

// ===== [시험 수정 구간: 수신 처리] =====
// 수신 데이터 종류별 처리: 요청(CALC:) → 계산·LCD·회신 / 응답(RES:, ERR:) → 출력·LCD
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith(REQ_HEAD)) {                     // A가 계산 요청
    String expr = rx.substring(REQ_HEAD.length());
    String result = calculate(expr);
    if (calcError == "") {
      Serial.println("계산: " + calcText);
      lcdShow(expr, "=" + result);                   // 1행 식, 2행 =결과
      loraSend(PEER_ADDRESS, RES_HEAD + result);
    } else {
      Serial.println("계산 오류: " + calcError);
      lcdShow(expr, "ERR:" + calcError);
      loraSend(PEER_ADDRESS, ERR_HEAD + calcError);
    }
  } else if (rx.startsWith(RES_HEAD)) {              // 내 요청의 결과
    if (!waiting) return;
    waiting = false;
    String value = rx.substring(RES_HEAD.length());
    Serial.println("결과: " + lastExpr + " = " + value);
    lcdShow(lastExpr, "=" + value);
  } else if (rx.startsWith(ERR_HEAD)) {              // 내 요청의 오류
    if (!waiting) return;
    waiting = false;
    String code = rx.substring(ERR_HEAD.length());
    Serial.println("오류: " + lastExpr + " → " + code);
    lcdShow(lastExpr, "ERR:" + code);
  }
}
// ===== [수정 구간 끝] =====
