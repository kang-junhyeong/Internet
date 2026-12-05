/*
 * ==================================================================
 * 코드명   : L03_08_CalcLcdBoth_B_EndNode
 * 분류     : [자체] LoRa 계산기 응용 (수업 자료에 없는 보충 코드)
 * 구현 기능: [작년 기출 재현 — MQTT 대신 LoRa] 받은 식 계산 → 회신, B 모니터·B LCD에 식/결과 표시
 * 장/주차  : 14장 LoRa / 13주 + 10장 I2C LCD / 11주 응용
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3(공통 블록)·§4(메시지 형식), 교수님 original_code/CH14 sendData()/setup 순서,
 *            original_code/CH10 LCD 사용법(lcd.init/backlight/setCursor)
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 캐릭터 LCD 16x2(PCF8574 백팩) 1  (상대 보드: L03_08_CalcLcdBoth_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C(설치됨), Wire(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V, 글자가 흐리면) 또는 3V3, GND-GND, SCL-D1(GPIO5), SDA-D2(GPIO4), 주소 0x27(또는 0x3F)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 또는 "Both NL & CR" (trim으로 둘 다 동작)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : A→B 계산식 평문 "12+34" / B→A "RES=46" 또는 "ERR=DIV0|FORMAT|OVF"
 * 입력 예시/예상 출력:
 *   [A 모니터] > 12+34                 [B 모니터] [수신] 12+34 (RSSI -40)
 *              [송신] 12+34                       계산: 12 + 34 = 46
 *              [수신] RES=46 (RSSI -41)           [송신] RES=46
 *              결과: 12+34 = 46
 *   > -3*-2 → RES=6 / > 7/2 → RES=3.50 / > 2.5*2 → RES=5.00
 *   > 7/0   → ERR=DIV0 → "오류: 0으로 나눌 수 없습니다 (DIV0)"   > abc → ERR=FORMAT
 *   [A LCD]  1행 "12+34"     2행 "= 46"
 *   [B LCD]  1행 "RX:12+34"  2행 "= 46"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(MY_ADDRESS/PEER_ADDRESS/NETWORK_ID), lcdAddress(0x27/0x3F)
 * 원본 대비: 교재 실험 14-3 구조(sendData, AT 설정 순서) 유지. 수신은 길이 필드 기반 loraReceive() 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27     // LCD I2C 주소 (화면에 아무것도 안 나오면 0x3F로 바꿔 보기)
#define lcdColumns 16        // LCD 열의 수
#define lcdRows    2         // LCD 행의 수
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

#include <LiquidCrystal_I2C.h>   // LCD 라이브러리 삽입 (교재 10장)
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);   // 인스턴스 생성

// LCD 두 줄 표시: 1행 = line0, 2행 = line1 (16자 넘으면 잘라서 표시, 한글 불가)
void lcdShow(String line0, String line1) {
  lcd.clear();                                   // 화면 지우고 커서 홈
  lcd.setCursor(0, 0);                           // 1행 1열
  lcd.print(line0.substring(0, lcdColumns));
  lcd.setCursor(0, 1);                           // 2행 1열
  lcd.print(line1.substring(0, lcdColumns));
}

// ===== 계산기 공통 함수 [자체] (CALC_PARSE_TEST.md 에서 같은 로직을 오프라인 검증) =====
#define CALC_LIMIT 1e15      // 결과 절댓값이 이 이상이면 OVF (출력 버퍼 보호 + double 정밀도 한계)
String calcError = "";       // 오류 코드: "" 정상 / "DIV0" 0으로 나눔 / "FORMAT" 형식 오류 / "OVF" 범위 초과
String calcText  = "";       // 사람이 읽는 계산 문장 예) "12 + 34 = 46"

// 숫자 또는 소수점 글자인지
bool isDigitOrDot(char c) {
  return (c >= '0' && c <= '9') || c == '.';
}

// 사칙연산 기호인지
bool isOp(char c) {
  return c == '+' || c == '-' || c == '*' || c == '/';
}

// 문자열이 숫자 형식인지 검사: [부호]숫자[.숫자]  예) 12, -3, +2.5, .5  (abc, 1.2.3, --2 는 false)
bool isNumber(String s) {
  int len = s.length();
  if (len == 0) return false;
  int start = 0;
  if (s.charAt(0) == '+' || s.charAt(0) == '-') start = 1;   // 맨 앞 부호 1개 허용
  int digits = 0, dots = 0;
  for (int i = start; i < len; i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9') digits++;
    else if (c == '.') dots++;
    else return false;                                        // 숫자 아닌 글자
  }
  return (digits > 0 && dots <= 1);
}

// 숫자와 숫자 사이에 공백이 끼었는지 ("1 2+3" 같은 오타를 12+3으로 계산하지 않도록)
bool hasSpaceInNumber(String e) {
  int len = e.length();
  for (int i = 0; i < len; i++) {
    if (e.charAt(i) != ' ') continue;
    int p = i - 1; while (p >= 0 && e.charAt(p) == ' ') p--;    // 공백 앞 글자
    int n = i + 1; while (n < len && e.charAt(n) == ' ') n++;   // 공백 뒤 글자
    if (p >= 0 && n < len && isDigitOrDot(e.charAt(p)) && isDigitOrDot(e.charAt(n))) return true;
  }
  return false;
}

// 결과 문자열 만들기: 두 수가 모두 정수이고 결과도 정수면 소수점 없이("46"), 아니면 소수 2자리("3.50")
String formatNumber(double v, bool asInt) {
  if (v == 0) v = 0;                           // -0 을 0 으로 (화면에 "-0" 방지)
  if (asInt && v == floor(v)) return String((long long)v);
  return String(v, 2);
}

// 왼쪽 수, 연산자, 오른쪽 수(문자열)로 계산. 결과 문자열 반환, 오류면 "" 반환 + calcError 설정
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
    if (b == 0) { calcError = "DIV0"; return ""; }   // 0으로 나누기 (0, 0.0, -0 모두)
    r = a / b;
  }
  else { calcError = "FORMAT"; return ""; }
  if (isnan(r) || fabs(r) >= CALC_LIMIT) { calcError = "OVF"; return ""; }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);   // 둘 다 정수 입력?
  String result = formatNumber(r, asInt);
  calcText = left + " " + String(op) + " " + right + " = " + result;
  return result;
}

// 연산자 위치 찾기 — 핵심 아이디어:
//  1) i=1 부터 검사 → 맨 앞 글자의 '-'(음수 부호)는 연산자로 보지 않음   "-3*-2" 의 첫 '-'
//  2) 바로 앞 글자가 숫자/소수점일 때만 연산자로 인정 → 연산자 뒤의 '-'는 부호  "-3*-2" 의 '*' 뒤 '-', "5--2" 의 두 번째 '-'
//  그래서 "-3*-2" → '*'(위치 2), "5--2" → 첫 번째 '-'(위치 1). 못 찾으면 -1
int findOperator(String e) {
  int len = e.length();
  for (int i = 1; i < len; i++) {
    if (isOp(e.charAt(i)) && isDigitOrDot(e.charAt(i - 1))) return i;
  }
  return -1;
}

// "a 연산자 b" 식 계산 (공백 허용). 결과 문자열 반환, 오류면 "" + calcError
String calculate(String expr) {
  calcError = "";
  calcText = "";
  expr.trim();
  if (hasSpaceInNumber(expr)) { calcError = "FORMAT"; return ""; }
  expr.replace(" ", "");                       // 공백 모두 제거: "12 + 34" → "12+34"
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);     // 연산자 앞 = 왼쪽 수
  char   op    = expr.charAt(opPos);           // 연산자
  String right = expr.substring(opPos + 1);    // 연산자 뒤 = 오른쪽 수 (부호 포함 가능)
  return calcParts(left, op, right);
}

void setup() {
  Serial.begin(115200);          // 시리얼 모니터 통신속도
  lcd.init();                    // lcd 초기화
  lcd.backlight();               // 백라이트 켜기
  lcdShow("LoRa Calc (B)", "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("계산 노드(B) 대기 중. B 모니터에 식을 직접 쳐도 LoRa 없이 계산 테스트 가능");
  lcdShow("LoRa Calc (B)", "Waiting...");
}

void loop() {
  // 1) A에서 온 식 수신 → 계산 → 회신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) B 모니터 직접 입력 → 계산만 해 보기 (파싱 확인용, 송신 안 함)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      calculate(cmd);
      if (calcError == "") Serial.println("[로컬 테스트] " + calcText);
      else Serial.println("[로컬 테스트] 오류 " + calcError);
    }
  }
}

// A에서 온 식을 계산해서 "RES=값" 또는 "ERR=코드" 회신
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  String result = calculate(rx);
  String reply;
  if (calcError == "") {
    Serial.println("계산: " + calcText);           // B 모니터에도 "12 + 34 = 46"
    reply = "RES=" + result;
    lcdShow("RX:" + rx, "= " + result);    // 1행: 받은 식, 2행: 결과
  } else {
    Serial.println("오류: " + calcError + " (" + rx + ")");
    reply = "ERR=" + calcError;
    lcdShow("RX:" + rx, "ERR: " + calcError);
  }
  loraSend(PEER_ADDRESS, reply);
}
