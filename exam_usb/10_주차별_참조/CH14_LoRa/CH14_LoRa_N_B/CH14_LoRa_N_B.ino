// ============================================================
// CH14 / 패턴 N_B — 엔드노드: 계산식 수신 → 계산 → LCD 출력
// [키워드] LoRa, 계산기, LCD, 사칙연산, 수식 표시, 엔드노드
// [동작] LoRa 수신 → calculate → LCD 행1 계산식 / 행2 결과
// [용도 구분]
//   계산 결과를 게이트웨이 시리얼 출력 → F + G 사용
//   계산 결과를 엔드노드 LCD 표시 → N_A + N_B 사용  ← 이 패턴
//   양쪽 출력 → N_A + N_B (ENABLE_REPLY=1)
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// [배선 — I2C LCD 16×2 (주소 0x27 또는 0x3F)]
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [주의] LCD VCC는 5V 필요. SDA/SCL 신호선은 3.3V 허용.
//        LoRa(D5/D6)와 LCD(D1/D2) 핀 충돌 없음.
// [실행 예시]
//   게이트웨이 시리얼 입력: 12+34
//   LCD 행1: 12+34
//   LCD 행2: = 46
//   기타: 12-34 / 3*5 / 7/2 / -3*-2 / 8/0 (0으로 나누기)
// [공통] LoRa_Common.h + LCD_Common.h — 같은 폴더에 포함됨.
// [구성] INCLUDE: "LoRa_Common.h", "LCD_Common.h"
// GLOBAL: ENABLE_REPLY, calcError, calcText; 주소 3개
// FUNCTION: isOp, isNumber, findOperator, calculate
// SETUP: Serial.begin; lcd.init/backlight; loraSetup
// LOOP: loraReceive → calculate → lcd.setCursor/print → (ENABLE_REPLY 시) loraSend
// [수정] 주소, NETWORK_ID, LCD_ADDRESS, LCD 출력 형식, ENABLE_REPLY. 상대 N_A.
// [선택/제외] 회신 불필요하면 ENABLE_REPLY=0 유지.
//             LCD 없으면 LCD_Common.h, lcd.init/backlight, lcd.setCursor/print 제거.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지.
// [검증 상태] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS   115  // [수정] 엔드노드 주소
#define PEER_ADDRESS 116  // [수정] 게이트웨이 주소
#define NETWORK_ID   6    // [수정] 두 보드 동일
#define LCD_ADDRESS  0x27 // [수정] LCD 주소: 0x27 또는 0x3F

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"
#include "LCD_Common.h"

// ===== [시험 수정 구간] =====
#define ENABLE_REPLY 0    // [수정] 계산 결과를 게이트웨이에도 회신 → 1
// ===== [수정 구간 끝] =====


// ===== [2. GLOBAL] =====
String calcError = "";
String calcText  = "";


// ===== [3. FUNCTION] =====

// G 패턴에서 그대로 가져온 계산기 함수군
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

// [주의] 첫 문자가 '-'이면 음수 부호 → i=1 에서 연산자 탐색 시작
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
  if      (op=='+') r=a+b;
  else if (op=='-') r=a-b;
  else if (op=='*') r=a*b;
  else if (op=='/') {
    if (b==0) { calcError="DIV0"; return ""; }
    r=a/b;
  }
  bool asInt = (left.indexOf('.')<0) && (right.indexOf('.')<0);
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);
  calcText = left+String(op)+right;
  return res;
}
// ----- 계산기 함수 끝 -----

void showResult(String expr, String result) {
  lcd.clear();
  // ===== [시험 수정 구간: LCD 출력 형식] =====
  lcd.setCursor(0, 0);  // [수정] setCursor(열, 행). 행0=첫째 줄.
  lcd.print(expr.substring(0, 16));     // 16자 초과 방지
  lcd.setCursor(0, 1);  // [수정] 행1=둘째 줄.
  if (calcError == "") {
    lcd.print("= " + result.substring(0, 14));  // [수정] "= 46" 형식
  } else {
    lcd.print("ERR:" + calcError);              // [수정] "ERR:DIV0" / "ERR:FORMAT"
  }
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.print("N_B Ready");   // 초기 메시지 (삭제해도 무방)
  loraSetup();
  Serial.println("계산 노드 B (LCD 출력). 상대: N_A (주소 " + String(PEER_ADDRESS) + ")");
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String result = calculate(rx);
    showResult(rx, result);

    if (calcError == "") {
      Serial.println("계산: " + calcText + " = " + result);
    } else {
      Serial.println("오류: " + calcError + " (" + rx + ")");
    }

    // ===== [시험 수정 구간: 회신 여부] =====
    #if ENABLE_REPLY
      String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
      loraSend(PEER_ADDRESS, reply);
    #endif
    // ===== [수정 구간 끝] =====
  }
}

// ================================================================

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115  // [수정] 엔드노드 주소
#define PEER_ADDRESS 116  // [수정] 게이트웨이 주소
#define NETWORK_ID   6    // [수정] 두 보드 동일
#define LCD_ADDRESS  0x27 // [수정] 0x27 또는 0x3F
#define ENABLE_REPLY 0    // [수정] 결과 회신 여부
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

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
  sendData("AT\r\n",                     300, DEBUG);
  sendData("AT+RESET\r\n",              300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n",     300, DEBUG);
  sendData("AT+ADDRESS="   + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID)  + "\r\n", 300, DEBUG);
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
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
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
  if      (op=='+') r=a+b;
  else if (op=='-') r=a-b;
  else if (op=='*') r=a*b;
  else if (op=='/') {
    if (b==0) { calcError="DIV0"; return ""; }
    r=a/b;
  }
  bool asInt = (left.indexOf('.')<0) && (right.indexOf('.')<0);
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);
  calcText = left+String(op)+right;
  return res;
}

void showResult(String expr, String result) {
  lcd.clear();
  // ===== [시험 수정 구간: LCD 출력 형식] =====
  lcd.setCursor(0, 0);
  lcd.print(expr.substring(0, 16));
  lcd.setCursor(0, 1);
  if (calcError == "") {
    lcd.print("= " + result.substring(0, 14));
  } else {
    lcd.print("ERR:" + calcError);
  }
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.print("N_B Ready");
  loraSetup();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String result = calculate(rx);
    showResult(rx, result);
    if (calcError == "") {
      Serial.println("계산: " + calcText + " = " + result);
    } else {
      Serial.println("오류: " + calcError);
    }
    #if ENABLE_REPLY
      String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
      loraSend(PEER_ADDRESS, reply);
    #endif
  }
}
*/
