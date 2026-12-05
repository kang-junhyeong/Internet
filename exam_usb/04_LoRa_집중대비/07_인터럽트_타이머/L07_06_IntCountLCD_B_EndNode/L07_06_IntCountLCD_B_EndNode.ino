/*
 * ==================================================================
 * 코드명   : L07_06_IntCountLCD_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 10-3 LCD + 실험 14-3 엔드노드 구조 결합)
 * 구현 기능: 게이트웨이(116)가 보낸 인터럽트 횟수 "@INT#n!" 를 I2C LCD에 표시
 *            (1행 "INT COUNT: n", 2행 RSSI/SNR). 시리얼에 reset 입력 → LCD 0, "@RESET#0!" 송신
 *            → 게이트웨이의 "@ACK#RESET!" 확인 출력
 * 장/주차  : 8장 HW 인터럽트 + 10장 LCD + 14장 LoRa / 9주·11주·13주
 * 출처     : original_code/CH10/CH10-03_LCDCounter_book.txt (lcd.init, backlight, setCursor, 공백 16개 지우기),
 *            original_code/CH14/CH14-05_TxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C, Wire(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD GND-GND, VCC-VIN(5V), SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (상대 보드 터치)  /  (이 보드 시리얼) reset
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]                       [B LCD]
 *   [송신] @INT#1!                         [수신] @INT#1! (RSSI -40)        INT COUNT: 1
 *                                                                          RSSI-40 SNR11
 *   [송신] @INT#2!                         [수신] @INT#2! (RSSI -41)        INT COUNT: 2
 *                                         > reset
 *   [수신] @RESET#0! → 카운트 0             [송신] @RESET#0!                  INT COUNT: 0
 *   [송신] @ACK#RESET!                     [수신] @ACK#RESET! → 게이트웨이 초기화 확인
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LCD 주소(0x27/0x3F)
 * 원본 대비: 교재 voidsetup() 조판 오류와 무관하게 새로 작성. LCD 함수는 교재와 같은 것만 사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

#define lcdAddress 0x27      // LCD 주소 (안 보이면 0x3F)
#define lcdColumns 16
#define lcdRows    2

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <LiquidCrystal_I2C.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);
String frameCmd = "";
String frameVal = "";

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

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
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

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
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

// LCD에 횟수(1행)와 신호 세기(2행) 표시
void showCount(int n, boolean showSignal) {
  lcd.setCursor(0, 0);
  lcd.print("                ");          // 1행 지우기 (공백 16개)
  lcd.setCursor(0, 0);
  lcd.print("INT COUNT: " + String(n));
  lcd.setCursor(0, 1);
  lcd.print("                ");          // 2행 지우기
  lcd.setCursor(0, 1);
  if (showSignal) lcd.print("RSSI" + String(rxRSSI) + " SNR" + String(rxSNR));
  else            lcd.print("reset");
}

void setup() {
  Serial.begin(115200);
  lcd.init();                           // LCD 초기화
  lcd.backlight();                      // 백라이트 켜기
  lcd.print("LoRa INT Count");
  loraSetup();
  showCount(0, false);
  Serial.println("게이트웨이 인터럽트 횟수 대기 중... (reset 입력 가능)");
}

void loop() {
  // 1) LoRa 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    if (parseFrame(rx)) {
      if (frameCmd == "INT") {
        showCount(frameVal.toInt(), true);
      } else if (frameCmd == "ACK" && frameVal == "RESET") {
        Serial.println("→ 게이트웨이 초기화 확인");
      }
    }
  }

  // 2) 시리얼 reset → LCD 0 + 게이트웨이에 초기화 요청
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      showCount(0, false);
      loraSend(PEER_ADDRESS, makeFrame("RESET", "0"));
    }
  }
}
