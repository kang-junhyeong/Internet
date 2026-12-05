/*
 * ==================================================================
 * 코드명   : S07_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET07 문제1 A 보드(요청측) [선배 전언 기반]
 * 구현 기능: 시리얼 모니터에 계산식 입력 → "@CALC#식!" 프레임으로 B(115)에 LoRa 송신
 *            → B의 "@RES#값!" / "@ERR#코드!" 응답을 받아 시리얼 + I2C LCD(1행 식, 2행 결과) 표시
 *            "HIST" 입력 → "@HIST#?!" 송신 → B의 "@CNT#n!" 응답(누적 계산 횟수)을 LCD/시리얼 표시
 *            3초 안에 응답이 없으면 "[타임아웃]" + LCD 2행 "No reply"
 * 장/주차  : 14장 LoRa(13주) + 10장 I2C LCD(11주) + 12·13장 프레임(@CMD#VAL!)
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4, 교수님 original_code/CH14 sendData()/AT 설정 순서,
 *            교재 10장 LCD 사용법(lcd.init/backlight/setCursor), 04_LoRa_집중대비/03_계산기/L03_06 구조 참고
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1   (상대 보드: S07_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V) 또는 3V3, GND-GND, SCL-D1(GPIO5), SDA-D2(GPIO4)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (trim()으로 "Both NL & CR"도 동작)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : A→B "@CALC#12+34!", "@HIST#?!"  /  B→A "@RES#46!", "@ERR#DIV0!", "@ERR#FORMAT!", "@CNT#3!"
 * 입력 예시/예상 출력:
 *   [A 모니터 116]                         [B 모니터 115]
 *   > 12+34                                 [수신] @CALC#12+34! (RSSI -40)
 *   [송신] @CALC#12+34!                     계산: 12 + 34 = 46   (누적 1회)
 *   [수신] @RES#46! (RSSI -41)              [송신] @RES#46!
 *   결과: 12+34 = 46        LCD "12+34" / "= 46"
 *   > 7/0  → [수신] @ERR#DIV0!  → 오류: 0으로 나눌 수 없음   LCD "7/0" / "ERR: DIV0"
 *   > HIST → [수신] @CNT#1!     → 누적 계산 횟수: 1          LCD "HIST" / "Count: 1"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 프레임 문자, 응답 대기시간, LCD 주소
 * 원본 대비: 해당 없음(자체 작성). LoRa 부분은 교재 실험 14-3 구조(sendData, AT 설정 순서) 유지.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'     // 프레임 시작 문자
#define FRAME_SEP    '#'     // 명령/값 구분 문자
#define FRAME_END    '!'     // 프레임 끝 문자
const unsigned long REPLY_TIMEOUT = 3000;  // B 응답 대기(ms)
#define lcdAddress 0x27      // LCD I2C 주소 (안 나오면 0x3F)
#define lcdColumns 16        // LCD 열의 수
#define lcdRows    2         // LCD 행의 수
// ===== [수정 구간 끝] =====

#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 수정 불필요) =====
#include <SoftwareSerial.h>
SoftwareSerial Serial2(RxPin, TxPin);   // LoRa 모듈용 소프트웨어 시리얼 (교수님 객체명 Serial2)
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

// [자체] 프레임 만들기: makeFrame("RES","46") → "@RES#46!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// [자체] 프레임 해석: "@CMD#VAL!" → frameCmd="CMD", frameVal="VAL" (형식이 틀리면 false)
String frameCmd = "";
String frameVal = "";
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== LoRa 공통 코드 블록 끝 =====

#include <Wire.h>
#include <LiquidCrystal_I2C.h>   // LCD 라이브러리 삽입 (교재 10장)
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);   // 인스턴스 생성

String lastExpr = "";            // 마지막으로 보낸 식 (LCD 1행)
bool waiting = false;            // B 응답 대기 중인지
unsigned long sendTime = 0;      // 보낸 시각(ms)

// LCD 두 줄 표시 (16자 넘으면 잘라서 표시, 한글 불가)
void lcdShow(String line0, String line1) {
  lcd.clear();
  lcd.setCursor(0, 0);                           // 1행 1열
  lcd.print(line0.substring(0, lcdColumns));
  lcd.setCursor(0, 1);                           // 2행 1열
  lcd.print(line1.substring(0, lcdColumns));
}

// 오류 코드 → 한글 설명
String errorMessage(String code) {
  if (code == "DIV0")   return "0으로 나눌 수 없음 (DIV0)";
  if (code == "FORMAT") return "식 형식 오류 — 예) 12+34, -3*2, 7/2 (FORMAT)";
  if (code == "OVF")    return "결과 범위 초과 (OVF)";
  if (code == "CMD")    return "B가 모르는 명령 (CMD)";
  return code;
}

void setup() {
  Serial.begin(115200);          // 시리얼 모니터 통신속도
  lcd.init();                    // lcd 초기화
  lcd.backlight();               // 백라이트 켜기
  lcdShow("LoRa Calc (A)", "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("계산식(예: 12+34, -3*2, 7/2) 또는 HIST 를 입력하세요");
  lcdShow("LoRa Calc (A)", "Ready");
}

void loop() {
  // 1) B 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 입력 → B로 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) processSerial(cmd);
  }

  // 3) 응답 타임아웃
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] B 응답 없음 → B 전원/주소/NETWORKID/배선 확인");
    lcdShow(lastExpr, "No reply");
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// 시리얼 입력 처리: HIST 는 횟수 요청, 그 외는 계산식으로 보고 B에 전송
void processSerial(String cmd) {
  Serial.println("> " + cmd);
  if (cmd.equalsIgnoreCase("HIST")) {
    lastExpr = "HIST";
    lcdShow("HIST", "Sending...");
    loraSend(PEER_ADDRESS, makeFrame("HIST", "?"));
  } else {
    lastExpr = cmd;
    lcdShow(cmd, "Sending...");
    loraSend(PEER_ADDRESS, makeFrame("CALC", cmd));
  }
  waiting = true;
  sendTime = millis();
}

// B 응답 처리: @RES#값! / @ERR#코드! / @CNT#n!
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) {
    Serial.println("(프레임 아님 — 무시)");
    return;
  }
  waiting = false;
  if (frameCmd == "RES") {
    Serial.println("결과: " + lastExpr + " = " + frameVal);
    lcdShow(lastExpr, "= " + frameVal);
  } else if (frameCmd == "ERR") {
    Serial.println("오류: " + errorMessage(frameVal));
    lcdShow(lastExpr, "ERR: " + frameVal);
  } else if (frameCmd == "CNT") {
    Serial.println("누적 계산 횟수: " + frameVal);
    lcdShow("HIST", "Count: " + frameVal);
  } else {
    Serial.println("(알 수 없는 응답: " + frameCmd + ")");
  }
}
// ===== [명령 처리 끝] =====
