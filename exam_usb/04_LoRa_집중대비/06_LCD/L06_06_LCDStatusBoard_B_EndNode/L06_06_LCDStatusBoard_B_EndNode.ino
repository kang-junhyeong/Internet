/*
 * ==================================================================
 * 코드명   : L06_06_LCDStatusBoard_B_EndNode
 * 분류     : [자체] 양쪽 LCD 상태판 (LoRa 양방향 채팅 + LCD) — B 보드
 * 구현 기능: B 보드(주소 115). 양쪽 보드 모두 LCD를 달고, 각자
 *              1행 "S:마지막으로 보낸 메시지", 2행 "R:마지막으로 받은 메시지" 를 표시.
 *            시리얼 모니터에 친 문자열 → 상대(116)로 전송 + LCD 1행 갱신
 *            상대에게서 받은 문자열 → LCD 2행 갱신 + 시리얼에 RSSI와 함께 출력
 *            (A 보드 스케치와 주소만 반대, 나머지 동일 — 대칭 구조)
 *            LCD 한 줄에 14자까지 보임(앞 "S:"/"R:" 2칸), 넘으면 잘림 (시리얼에는 전체 출력)
 * 장/주차  : 14장 LoRa + 10장 I2C LCD / 13주·14주
 * 출처     : original_code/CH14/CH14-05·06 (양방향), CH10/CH10-06_SerialToLCD_book.txt,
 *            LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27) 1   (짝: L06_06_LCDStatusBoard_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C (+Wire 내장)
 * 핀 연결  : (LORA_PROTOCOL §5 "LoRa + I2C LCD")
 *            | 장치            | NodeMCU 핀                  |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)   |
 *            | LoRa VDD / GND  | 3V3 / GND                   |
 *            | LCD SCL / SDA   | D1 (GPIO5) / D2 (GPIO4)     |
 *            | LCD VCC / GND   | Vin(5V) / GND               |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: hi A   (A 보드에서는 hello B)
 * 예상 출력:
 *   [A 모니터]                         [B 모니터]                          [A LCD]            [B LCD]
 *   > hello B                          [수신] hello B (116, RSSI -40)      |S:hello B       | |S:              |
 *   [송신] hello B                                                         |R:              | |R:hello B       |
 *                                      > hi A
 *   [수신] hi A (115, RSSI -41)        [송신] hi A                         |S:hello B       | |S:hi A          |
 *                                                                          |R:hi A          | |R:hello B       |
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LCD 주소, 표시 머리글
 * 원본 대비: 원본 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : 두 보드가 동시에 보내면 충돌로 한쪽이 안 받을 수 있음 → 번갈아 입력. LCD 한글 불가.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27      // lcd 주소 값 (안 되면 0x3F)
#define lcdColumns 16
#define lcdRows 2
const String SENT_HEAD = "S:";   // LCD 1행 머리글 (보낸 것)
const String RECV_HEAD = "R:";   // LCD 2행 머리글 (받은 것)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로 — 수정하지 말 것) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 쪽 주소 (loraReceive()가 채움)
int rxRSSI = 0;              // 마지막 수신 신호세기 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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
  delay(300);   // 전송 완료 대기 (교재 300~500ms). 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전 (교수님 원본은 세 번째 콤마 기준 → 데이터에 콤마 있으면 잘림)
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소 (전역 int)
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  // RSSI, SNR (필요 시)
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== 공통 코드 블록 끝 =====

#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);

String lastSent = "";       // 마지막으로 보낸 메시지
String lastReceived = "";   // 마지막으로 받은 메시지

// 한 행에 머리글+문자열을 16칸 맞춰 출력 (짧으면 공백으로 지움, 길면 자름)
void lcdPrintRow(int row, String text) {
  if ((int)text.length() > lcdColumns) text = text.substring(0, lcdColumns);
  while ((int)text.length() < lcdColumns) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

// LCD 두 줄 갱신
void updateLCD() {
  lcdPrintRow(0, SENT_HEAD + lastSent);
  lcdPrintRow(1, RECV_HEAD + lastReceived);
}

// 상대에게서 받은 메시지 처리
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (" + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  lastReceived = rx;
  updateLCD();
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcdPrintRow(0, "LoRa Board " + String(MY_ADDRESS));
  lcdPrintRow(1, "Peer " + String(PEER_ADDRESS));
  loraSetup();              // LoRa 설정
  Serial.println("=== LCD 상태판 — 문자열을 입력하면 상대에게 보냅니다 ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      loraSend(PEER_ADDRESS, cmd);
      lastSent = cmd;
      updateLCD();
    }
  }
}
