/*
 * ==================================================================
 * 코드명   : S06_P3_B_LoRaChat
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET06 문제 3 (B 보드)  ※ A 보드는 S06_P3_A_LoRaChat (주소만 다름)
 * 구현 기능: LoRa 채팅 + 메시지 카운터 + RSSI LCD 표시 (양쪽 같은 코드, 주소만 교환)
 *            ① 시리얼에 입력한 문장을 상대에게 전송 → "[TX #3] hello"
 *            ② 받은 문장 → "[RX #2] hello (RSSI -45, SNR 9)"
 *            ③ LCD 1행 "TX:3 RX:2 -45"(보낸 수, 받은 수, 마지막 RSSI), 2행 = 마지막으로 받은 문장(앞 16자)
 *            ④ /clear → 카운터 0, LCD 초기화 / /stat → 카운터·RSSI 출력
 *            ⑤ "ping" 을 받으면 자동으로 "pong" 회신 (TX 카운트 증가)
 *            ⑥ 50자 넘는 입력은 전송하지 않고 "너무 김 (최대 50자)"
 * 장/주차  : 14장 LoRa / 13주 + 10장 I2C LCD
 * 출처     : 자체 작성 — SET06/PROBLEM.md, LORA_PROTOCOL.md §3, 교수님 sendData()/AT 순서(교재 실험 14-3),
 *            +RCV 의 RSSI/SNR 필드는 강의 13주 수신 형식
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1 (LCD 없이도 동작 — 시리얼 출력만)
 * 라이브러리: SoftwareSerial(코어 내장), Wire, LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD SCL-D1, SDA-D2, VCC-VIN, GND-GND (0x27)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 602 / 상대 601 / NETWORKID 7 / 920.9MHz
 * 입력 예시/예상 출력:
 *   [A 모니터] hello                     [B 모니터] [RX #1] hello (RSSI -45, SNR 9)
 *              [TX #1] hello                        [B LCD] "TX:0 RX:1 -45" / "hello"
 *   [B 모니터] ping                      [A 모니터] [RX #1] ping (RSSI -44, SNR 10)
 *              [TX #1] ping                         [TX #2] pong (자동 응답)
 *              [RX #1] pong (RSSI -46, SNR 9)
 *   /clear → 카운터 초기화       /stat → TX=2 RX=1 마지막 RSSI=-44
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → MY_ADDRESS/PEER_ADDRESS (A와 서로 바꿈), NETWORK_ID, MAX_LEN, 자동응답 문자열
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   602     // 내 LoRa 주소   (A 보드: 601)
#define PEER_ADDRESS 601     // 상대 LoRa 주소 (A 보드: 602)
#define NETWORK_ID   7       // 두 보드 동일
#define lcdAddress 0x27
#define lcdColumns 16
#define lcdRows    2
const int MAX_LEN = 50;                  // 최대 메시지 길이
const String AUTO_REQ = "ping";          // 이 문장을 받으면
const String AUTO_RES = "pong";          // 이 문장으로 자동 회신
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
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);

int txCount = 0;                 // 보낸 메시지 수
int rxCount = 0;                 // 받은 메시지 수
int lastRSSI = 0;                // 마지막 수신 RSSI
String lastMsg = "";             // 마지막으로 받은 문장

// LCD 갱신: 1행 카운터·RSSI, 2행 마지막 받은 문장
void lcdUpdate() {
  String line0 = "TX:" + String(txCount) + " RX:" + String(rxCount);
  if (rxCount > 0) line0 += " " + String(lastRSSI);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line0.substring(0, lcdColumns));
  lcd.setCursor(0, 1);
  lcd.print(lastMsg.substring(0, lcdColumns));
}

// 메시지 전송 + 카운트
void chatSend(String msg, String note) {
  Serial2.print("AT+SEND=" + String(PEER_ADDRESS) + "," + String(msg.length()) + "," + msg + "\r\n");
  txCount++;
  Serial.println("[TX #" + String(txCount) + "] " + msg + note);
  lcdUpdate();
  delay(300);                    // 전송 완료 대기
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("LoRa Chat " + String(MY_ADDRESS));
  delay(200);
  Serial.println();
  loraSetup();
  lcdUpdate();
  Serial.println("문장을 입력하세요 (/clear, /stat)");
}

void loop() {
  // 1) 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    rxCount++;
    lastRSSI = rxRSSI;
    lastMsg = rx;
    Serial.println("[RX #" + String(rxCount) + "] " + rx + " (RSSI " + String(rxRSSI) + ", SNR " + String(rxSNR) + ")");
    lcdUpdate();
    if (rx == AUTO_REQ) chatSend(AUTO_RES, " (자동 응답)");
  }

  // 2) 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;
    if (cmd == "/clear") {
      txCount = 0; rxCount = 0; lastRSSI = 0; lastMsg = "";
      Serial.println("카운터 초기화");
      lcdUpdate();
    } else if (cmd == "/stat") {
      Serial.println("TX=" + String(txCount) + " RX=" + String(rxCount) + " 마지막 RSSI=" + String(lastRSSI));
    } else if ((int)cmd.length() > MAX_LEN) {
      Serial.println("너무 김 (최대 " + String(MAX_LEN) + "자)");
    } else {
      chatSend(cmd, "");
    }
  }
}
