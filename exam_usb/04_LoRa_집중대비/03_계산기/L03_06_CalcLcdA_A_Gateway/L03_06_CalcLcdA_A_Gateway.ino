/*
 * ==================================================================
 * 코드명   : L03_06_CalcLcdA_A_Gateway
 * 분류     : [자체] LoRa 계산기 응용 (수업 자료에 없는 보충 코드)
 * 구현 기능: L03_02 A + 송신측 LCD: 1행 = 입력한 식, 2행 = 결과("= 46") / 오류("ERR: DIV0") / 무응답("No reply")
 * 장/주차  : 14장 LoRa / 13주 + 10장 I2C LCD / 11주 응용
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3(공통 블록)·§4(메시지 형식), 교수님 original_code/CH14 sendData()/setup 순서,
 *            original_code/CH10 LCD 사용법(lcd.init/backlight/setCursor)
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 캐릭터 LCD 16x2(PCF8574 백팩) 1  (상대 보드: L03_06_CalcLcdA_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C(설치됨), Wire(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V, 글자가 흐리면) 또는 3V3, GND-GND, SCL-D1(GPIO5), SDA-D2(GPIO4), 주소 0x27(또는 0x3F)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 또는 "Both NL & CR" (trim으로 둘 다 동작)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : A→B 계산식 평문 "12+34" / B→A "RES=46" 또는 "ERR=DIV0|FORMAT|OVF"
 * 입력 예시/예상 출력:
 *   [A 모니터] > 12+34                 [B 모니터] [수신] 12+34 (RSSI -40)
 *              [송신] 12+34                       계산: 12 + 34 = 46
 *              [수신] RES=46 (RSSI -41)           [송신] RES=46
 *              결과: 12+34 = 46
 *   > -3*-2 → RES=6 / > 7/2 → RES=3.50 / > 2.5*2 → RES=5.00
 *   > 7/0   → ERR=DIV0 → "오류: 0으로 나눌 수 없습니다 (DIV0)"   > abc → ERR=FORMAT
 *   [A LCD]  1행 "12+34"   2행 "= 46"   (오류 시 2행 "ERR: DIV0", 무응답 "No reply")
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(MY_ADDRESS/PEER_ADDRESS/NETWORK_ID), REPLY_TIMEOUT, lcdAddress(0x27/0x3F)
 * 원본 대비: 교재 실험 14-3 구조(sendData, AT 설정 순서) 유지. 수신은 길이 필드 기반 loraReceive() 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long REPLY_TIMEOUT = 3000;  // B 응답 대기 시간(ms). 왕복 약 1초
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

// 오류 코드 → 한글 설명
String errorMessage(String code) {
  if (code == "DIV0")   return "0으로 나눌 수 없습니다 (DIV0)";
  if (code == "FORMAT") return "식 형식 오류 — 예) 12+34, -3*-2, 2.5/4 (FORMAT)";
  if (code == "OVF")    return "결과가 너무 큽니다 (OVF)";
  if (code == "LONG")   return "항이 너무 많습니다 (LONG)";
  if (code == "CMD")    return "알 수 없는 명령 (CMD)";
  if (code == "FRAME")  return "프레임 형식 오류 (FRAME)";
  return code;
}

String lastExpr = "";            // 마지막으로 보낸 식 (결과 출력용)
bool waiting = false;            // B 응답 대기 중인지
unsigned long sendTime = 0;      // 보낸 시각(ms)

void setup() {
  Serial.begin(115200);          // 시리얼 모니터 통신속도
  lcd.init();                    // lcd 초기화
  lcd.backlight();               // 백라이트 켜기
  lcdShow("LoRa Calc (A)", "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("계산식을 입력하세요 (예: 12+34, -3*-2, 5--2, 7/2, 2.5*4)");
  lcdShow("LoRa Calc (A)", "Type on Serial");
}

void loop() {
  // 1) B의 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 모니터 입력 → B로 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) sendExpr(cmd);       // 빈 줄은 무시
  }

  // 3) 응답 타임아웃
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] B 응답 없음 → B 전원/주소/NETWORKID/배선 확인");
    lcdShow(lastExpr, "No reply");
  }
}

// 식을 B로 전송
void sendExpr(String expr) {
  Serial.println("> " + expr);
  lastExpr = expr;
  lcdShow(expr, "Sending...");    // 1행: 식
  loraSend(PEER_ADDRESS, expr);
  waiting = true;
  sendTime = millis();
}

// B의 응답 처리: "RES=값" 또는 "ERR=코드"
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  waiting = false;
  if (rx.startsWith("RES=")) {
    String result = rx.substring(4);
    Serial.println("결과: " + lastExpr + " = " + result);
    lcdShow(lastExpr, "= " + result);  // 1행: 식, 2행: 결과
  } else if (rx.startsWith("ERR=")) {
    String code = rx.substring(4);
    Serial.println("오류: " + errorMessage(code));
    lcdShow(lastExpr, "ERR: " + code);
  } else {
    Serial.println("(알 수 없는 응답 — B 스케치 짝이 맞는지 확인)");
  }
}
