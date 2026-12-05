/*
 * ==================================================================
 * 코드명   : L06_02_LCDEchoRSSI_B_EndNode
 * 분류     : [자체] LoRa 에코 + 신호세기(RSSI) LCD 표시 (엔드노드 측)
 * 구현 기능: 엔드노드(B, 주소 115). 받은 메시지를 LCD 1행에, 2행에 "RSSI:-45 SNR:11" 표시,
 *            받은 횟수는 시리얼에 출력. 그리고 "@ECHO#RSSI,SNR,메시지!" 로 게이트웨이에 되돌려 보냄.
 * 장/주차  : 14장 LoRa + 10장 I2C LCD / 13주·14주
 * 출처     : original_code/CH14/CH14-05_TxBiDirection_book.txt, CH10/CH10-03_LCDCounter_lec.txt,
 *            LORA_PROTOCOL.md §1·§3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1   (짝: L06_02_LCDEchoRSSI_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C (+Wire 내장)
 * 핀 연결  :
 *            | 장치            | NodeMCU 핀                  |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)   |
 *            | LoRa VDD        | 3V3                         |
 *            | LCD SCL / SDA   | D1 (GPIO5) / D2 (GPIO4)     |
 *            | LCD VCC / GND   | Vin(5V) / GND               |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) hello
 * 예상 출력:
 *   [A 모니터]                                  [B 모니터]                              [B LCD]
 *   > hello                                     [수신 1] hello (보낸 주소 116, RSSI -45, SNR 11) |hello           |
 *   [송신] hello                                [송신] @ECHO#-45,11,hello!              |RSSI:-45 SNR:11 |
 *   [수신] @ECHO#-45,11,hello! (RSSI -44)
 *   에코 일치: hello
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LCD 주소
 * 원본 대비: 원본 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : LCD 한글 불가. RSSI는 음수(dBm), 0에 가까울수록 강함 (-30 매우 가까움, -110 이하 끊김 직전)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27      // lcd 주소 값 (안 되면 0x3F)
#define lcdColumns 16        // 열의 수
#define lcdRows 2            // 행의 수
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

#include <LiquidCrystal_I2C.h> //LCD 라이브러리 삽입
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows); // 인스턴스 생성
int rxCount = 0;   // 받은 메시지 수

// 한 행에 문자열을 16칸 맞춰 출력 (짧으면 뒤를 공백으로 지움, 길면 자름)
void lcdPrintRow(int row, String text) {
  if ((int)text.length() > lcdColumns) text = text.substring(0, lcdColumns);
  while ((int)text.length() < lcdColumns) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

// 받은 메시지 → LCD 표시 + 에코
void processRx(String rx) {
  rxCount++;
  Serial.println("[수신 " + String(rxCount) + "] " + rx + " (보낸 주소 " + String(rxAddress) +
                 ", RSSI " + String(rxRSSI) + ", SNR " + String(rxSNR) + ")");
  lcdPrintRow(0, rx);                                                  // 1행: 메시지
  lcdPrintRow(1, "RSSI:" + String(rxRSSI) + " SNR:" + String(rxSNR));  // 2행: 신호 품질
  loraSend(PEER_ADDRESS, "@ECHO#" + String(rxRSSI) + "," + String(rxSNR) + "," + rx + "!");
}

void setup() {
  Serial.begin(115200);
  lcd.init();              // lcd 초기화
  lcd.backlight();         // 백라이트 켜기
  lcdPrintRow(0, "LoRa Echo Ready");
  lcdPrintRow(1, "Addr:" + String(MY_ADDRESS));
  loraSetup();             // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
