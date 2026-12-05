/*
 * ==================================================================
 * 코드명   : L06_01_LCDText_B_EndNode
 * 분류     : [자체] 과제 12주(1) "문자열 행 열" LCD 표시를 MQTT 대신 LoRa로 (엔드노드 측)
 * 구현 기능: 엔드노드(B, 주소 115). LoRa로 받은 문자열을 I2C LCD(16x2)에 표시하고 회신.
 *              "문자열 행 열" (마지막 두 단어가 숫자) → 행 1~2, 열 1~16 위치에 표시
 *                 → lcd.setCursor(열-1, 행-1). 문자열에 띄어쓰기 있어도 됨 ("Hello World 2 1")
 *              숫자 없이 문자열만 → LCD 지우고 1행부터 (16자 넘으면 2행에 이어서)
 *              CLEAR → LCD 지우기
 *            CLEAR_MODE: 0 덮어쓰기만 / 1 그 행만 지우고 쓰기(기본) / 2 전체 지우고 쓰기(교재 10-6 방식)
 *            회신: @ACK#LCD 행 열! / @ACK#LCD TEXT! / @ACK#CLEAR! / @ERR#RANGE!
 * 장/주차  : 14장 LoRa + 10장 I2C LCD / 과제 12주·14주
 * 출처     : survey/TASKS.md 12.png, original_code/CH10/CH10-06_SerialToLCD_book.txt (공백 indexOf 파싱),
 *            CH10/CH10-03_LCDCounter_lec.txt, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1   (짝: L06_01_LCDText_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C (+Wire 내장)
 * 핀 연결  : (LORA_PROTOCOL §5 "LoRa + I2C LCD")
 *            | 장치            | NodeMCU 핀                  |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)   |
 *            | LoRa VDD        | 3V3                         |
 *            | LCD SCL         | D1 (GPIO5)                  |
 *            | LCD SDA         | D2 (GPIO4)                  |
 *            | LCD VCC / GND   | Vin(5V) / GND               |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) koreatech 1 2 / Hello World 2 1 / Hello LoRa / CLEAR
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]                         [B LCD]
 *   > Hello World 2 1                       [수신] Hello World 2 1 (… RSSI -40)  |                |
 *   [송신] Hello World 2 1                  LCD 2행 1열: Hello World           |Hello World     |
 *   [수신] @ACK#LCD 2 1! (RSSI -39)         [송신] @ACK#LCD 2 1!
 *   > Hello LoRa                            [수신] Hello LoRa …                |Hello LoRa      |
 *   [송신] Hello LoRa                       LCD 텍스트: Hello LoRa             |                |
 *   [수신] @ACK#LCD TEXT! (RSSI -39)        [송신] @ACK#LCD TEXT!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LCD 주소(0x27/0x3F), CLEAR_MODE, 초기 메시지
 * 원본 대비: 교재 10-6은 "열 행 문자열"(0부터) → 과제 12 포맷 "문자열 행 열"(1부터)로 바꿈, 범위 검사 추가
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : LCD는 한글 표시 불가(영문·숫자·기호만). LCD 글자가 안 보이면 뒷면 가변저항(명암) 조절,
 *            주소가 다르면 I2C 스캐너(CH10_01)로 확인 후 lcdAddress 수정.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27      // lcd 주소 값 (안 되면 0x3F)
#define lcdColumns 16        // 열의 수
#define lcdRows 2            // 행의 수
const int CLEAR_MODE = 1;    // 0 덮어쓰기, 1 해당 행만 지움, 2 전체 지움(교재 10-6)
String InitMessage = "LoRa LCD Ready";   // 초기메시지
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

// 문자열이 숫자로만 되어 있는지
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s.charAt(i) < '0' || s.charAt(i) > '9') return false;
  }
  return true;
}

// 한 행(0 또는 1)을 공백 16개로 지움
void clearRow(int row) {
  lcd.setCursor(0, row);
  lcd.print("                ");   // 공백 16개
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");

  if (rx.equalsIgnoreCase("CLEAR")) {                 // 전체 지우기
    lcd.clear();
    Serial.println("LCD 지움");
    loraSend(PEER_ADDRESS, "@ACK#CLEAR!");
    return;
  }

  // "문자열 행 열" 인지 검사: 마지막 공백 두 개 위치로 나눔
  int lastBlank = rx.lastIndexOf(' ');
  int prevBlank = (lastBlank > 0) ? rx.lastIndexOf(' ', lastBlank - 1) : -1;
  if (prevBlank > 0) {
    String text   = rx.substring(0, prevBlank);
    String rowStr = rx.substring(prevBlank + 1, lastBlank);
    String colStr = rx.substring(lastBlank + 1);
    if (isNumber(rowStr) && isNumber(colStr)) {
      int row = rowStr.toInt();                       // 1~2
      int col = colStr.toInt();                       // 1~16
      if (col == 0) col = 1;                          // 과제 예시 "GetLight 1 0" 처럼 열 0이 오면 1열로
      if (row < 1 || row > lcdRows || col < 1 || col > lcdColumns) {
        Serial.println("범위 오류 (행 1~2, 열 1~16)");
        loraSend(PEER_ADDRESS, "@ERR#RANGE!");
        return;
      }
      if (CLEAR_MODE == 2) lcd.clear();               // 교재 10-6 방식
      else if (CLEAR_MODE == 1) clearRow(row - 1);    // 그 행만 지움
      int room = lcdColumns - (col - 1);              // 그 자리부터 남은 칸 수
      if ((int)text.length() > room) text = text.substring(0, room);
      lcd.setCursor(col - 1, row - 1);                // 커서 이동 (0부터 시작)
      lcd.print(text);                                // 메시지 출력
      Serial.println("LCD " + rowStr + "행 " + colStr + "열: " + text);
      loraSend(PEER_ADDRESS, "@ACK#LCD " + rowStr + " " + colStr + "!");
      return;
    }
  }

  // 행·열이 없으면: 지우고 1행부터, 16자 넘으면 2행에 이어서
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(rx.substring(0, min((int)rx.length(), lcdColumns)));
  if ((int)rx.length() > lcdColumns) {
    lcd.setCursor(0, 1);
    lcd.print(rx.substring(lcdColumns, min((int)rx.length(), lcdColumns * 2)));
  }
  Serial.println("LCD 텍스트: " + rx);
  loraSend(PEER_ADDRESS, "@ACK#LCD TEXT!");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  lcd.init();              // lcd 초기화
  lcd.backlight();         // 백라이트 켜기
  lcd.print(InitMessage);  // 초기메시지 문자열 출력
  loraSetup();             // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
