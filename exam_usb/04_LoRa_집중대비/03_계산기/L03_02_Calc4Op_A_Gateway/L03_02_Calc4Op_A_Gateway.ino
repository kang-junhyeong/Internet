/*
 * ==================================================================
 * 코드명   : L03_02_Calc4Op_A_Gateway
 * 분류     : [자체] LoRa 계산기 응용 (수업 자료에 없는 보충 코드)
 * 구현 기능: 시리얼 모니터에 사칙연산 식 "a 연산자 b" 입력 → B로 전송 → 결과/오류 출력, 3초 응답 타임아웃
 * 장/주차  : 14장 LoRa / 13주 응용
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3(공통 블록)·§4(메시지 형식), 교수님 original_code/CH14 sendData()/setup 순서
 * 준비 부품: NodeMCU 1, RYLR896 1  (상대 보드: L03_02_Calc4Op_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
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
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(MY_ADDRESS/PEER_ADDRESS/NETWORK_ID), REPLY_TIMEOUT
 * 원본 대비: 교재 실험 14-3 구조(sendData, AT 설정 순서) 유지. 수신은 길이 필드 기반 loraReceive() 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================
 * [시험 문제에서 이 코드를 선택하는 상황]
 * - A 보드에서 사칙연산 식을 입력 → B 보드가 계산 후 "RES=46" 형식으로 회신
 * - 작년 선배 기출(MQTT 계산기)의 LoRa 대체 버전에 가장 가까운 구조
 *
 * [시험 조건별 수정 방법]
 * 1. 주소 변경: MY_ADDRESS(116) / PEER_ADDRESS(115) 수정
 * 2. 타임아웃 변경: REPLY_TIMEOUT 값 수정
 * 3. LCD 출력 추가(결과를 LCD에 표시):
 *    - 상단에 #include <LiquidCrystal_I2C.h> 추가 (LoRa include 아래)
 *    - 전역: LiquidCrystal_I2C lcd(0x27, 16, 2);
 *    - setup(): lcd.init(); lcd.backlight();
 *    - processRx()의 "결과: ..." 출력 아래: lcd.clear(); lcd.setCursor(0,0); lcd.print(lastExpr);
 *      lcd.setCursor(0,1); lcd.print("= " + result); 추가
 *    → 완성 버전: L03_06_CalcLcdA_A_Gateway.ino 참고
 * 4. 입력 방식 변경(시리얼→버튼/센서):
 *    - loop()의 Serial.available() 블록을 센서 읽기로 대체
 *
 * [건드리지 않아도 되는 부분]
 * - sendData(), loraSetup(), loraReceive(), loraSend() 함수 내부
 * - sendExpr(), processRx(), errorMessage() 함수 내부
 *
 * [관련 코드]
 * - L03_02_Calc4Op_B_EndNode.ino — 계산 처리 (B측)
 * - L03_06_CalcLcdA_A_Gateway.ino — LCD 추가된 완성 버전
 * ==================================================
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // [수정] A 보드 주소. 과제 주소 사용 시 변경.
                             // [연동 수정] B의 PEER_ADDRESS와 반드시 일치해야 함.
#define PEER_ADDRESS 115     // [수정] B 보드 주소.
                             // [연동 수정] B의 MY_ADDRESS와 반드시 일치해야 함.
#define NETWORK_ID   6       // [수정] 두 보드 동일.
const unsigned long REPLY_TIMEOUT = 3000;  // [수정] B 응답 대기(ms). B에 센서/LCD 붙으면 늘릴 것.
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
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("계산식을 입력하세요 (예: 12+34, -3*-2, 5--2, 7/2, 2.5*4)");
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
  }
}

// 식을 B로 전송
void sendExpr(String expr) {
  Serial.println("> " + expr);
  lastExpr = expr;
  loraSend(PEER_ADDRESS, expr);
  waiting = true;
  sendTime = millis();
}

// B의 응답 처리: "RES=값" 또는 "ERR=코드"
// [수정] B의 응답 형식이 다르면 "RES=" / "ERR=" 접두사를 해당 형식으로 변경
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  waiting = false;
  if (rx.startsWith("RES=")) {
    String result = rx.substring(4);
    Serial.println("결과: " + lastExpr + " = " + result);
    // [추가] LCD 표시: lcd.clear(); lcd.setCursor(0,0); lcd.print(lastExpr);
    //                 lcd.setCursor(0,1); lcd.print("= " + result);
    // → LCD 사용 완성 버전: L03_06_CalcLcdA_A_Gateway.ino
  } else if (rx.startsWith("ERR=")) {
    String code = rx.substring(4);
    Serial.println("오류: " + errorMessage(code));
    // [추가] 오류 LCD 표시: lcd.setCursor(0,1); lcd.print("ERR: " + code);
  } else {
    Serial.println("(알 수 없는 응답 — B 스케치 짝이 맞는지 확인)");
  }
}
