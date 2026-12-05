/*
 * ==================================================================
 * 코드명   : L08_07_Task14Int_B_EndNode
 * 분류     : [자체] 보충/응용 (과제 14주(1) 엔드노드 — 교재 실험 14-3, 8-4 RGBLED_Display, 10-3 LCD 결합)
 * 구현 기능: 게이트웨이(1184)가 보낸 숫자를 문자 LCD에 표시하고 RGB LED를 숫자%4로 표시
 *            (0 꺼짐 → 1 빨강 → 2 초록 → 3 파랑 → 4 꺼짐 …)
 *            시리얼 모니터에서 reset 입력 → LCD 0, RGB 꺼짐, 게이트웨이로 "reset" 전송(터치 카운트 초기화)
 * 장/주차  : 14장 LoRa + 10장 LCD + 8장 RGB / 과제 14주(1)
 * 출처     : survey/TASKS.md 14.png(과제 14주), original_code/CH08/CH08-06_TouchRGB_book.txt (RGBLED_Display),
 *            original_code/CH10/CH10-03_LCDCounter_book.txt (LCD), original_code/CH14/CH14-05_TxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1, RGB LED(캐소드 공통) 1 + 220Ω×3
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C, Wire(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V), GND-GND, SDA-D2(GPIO4), SCL-D1(GPIO5)
 *            RGB R-220Ω-D7(GPIO13), G-220Ω-D8(GPIO15), B-220Ω-D3(GPIO0), COM-GND
 *            (LoRa+LCD+RGB 표준 배치 LORA_PROTOCOL §5. D8은 부팅 시 LOW 필요 → LED+저항→GND 연결은 OK)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) ← 과제 지정
 * 입력 예시: reset
 * 예상 출력:
 *   [B(엔드노드 1183) 모니터]                        [A(게이트웨이 1184) 모니터]
 *   LoRa Ready !!                                    LoRa Ready !!
 *   [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB RED   [터치] 카운트 1 / [송신] 1
 *   [수신] 2 (from 1184, RSSI -40) → LCD 2, RGB GREEN [터치] 카운트 2 / [송신] 2
 *   > reset
 *   LCD 0, RGB 꺼짐                                   [수신] reset (from 1183) → 카운트 0
 *   [송신] reset
 *   LCD: 1행 "Touch Count:"  2행 "2"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(전화번호), NETWORK_ID(6/7/8), 핀
 * 원본 대비: 신규 작성(과제 풀이). RGB 색은 "숫자 % 4"로 해석(과제 문구: 꺼짐->R->G->B->꺼짐).
 *            숫자가 아닌 수신 데이터는 무시.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183    // 엔드노드 주소 (과제: 전화번호 끝 4자리)
#define PEER_ADDRESS 1184    // 게이트웨이 주소 (과제: 전화번호+1)
#define NETWORK_ID   6       // 과제 "6,7,8" 중 분반 값 — 두 보드 동일

const int rLedPin = D7;      // RGB 빨강 (GPIO13)
const int gLedPin = D8;      // RGB 초록 (GPIO15)
const int bLedPin = D3;      // RGB 파랑 (GPIO0)
#define lcdAddress 0x27      // LCD 주소
#define lcdColumns 16
#define lcdRows 2
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <LiquidCrystal_I2C.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);  // LCD 객체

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
  delay(300);   // 전송 완료 대기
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

// 교수님 구조(실험 8-4): 숫자에 따라 RGB LED 색 출력 (0:끄기, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);
      break;
    case 1 :
      digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);
      break;
    case 2 :
      digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);
      break;
    case 3 :
      digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH);
      break;
  }
}

// [자체] 숫자 색 이름 (시리얼 출력용)
String colorName(int Num) {
  if (Num == 1) return "RED";
  if (Num == 2) return "GREEN";
  if (Num == 3) return "BLUE";
  return "꺼짐";
}

// [자체] LCD에 카운트 표시 (2행을 공백으로 지운 뒤 숫자 출력)
void showCount(int count) {
  lcd.setCursor(0, 0);
  lcd.print("Touch Count:    ");
  lcd.setCursor(0, 1);
  lcd.print("                ");   // 2행 지우기 (공백 16개)
  lcd.setCursor(0, 1);
  lcd.print(count);
}

// [자체] 문자열이 숫자로만 되어 있는지 확인
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);         // 꺼짐

  lcd.init();                // LCD 초기화
  lcd.backlight();           // 백라이트 켜기
  showCount(0);
  loraSetup();
  Serial.println("엔드노드 준비: 시리얼에 reset 입력 시 초기화 (줄 끝 새 줄)");
}

void loop() {
  // 1) 게이트웨이에서 숫자 수신 → LCD + RGB
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (isNumber(rx)) {
      int count = rx.toInt();
      int colorNum = count % 4;            // 꺼짐→R→G→B→꺼짐 순환
      showCount(count);
      RGBLED_Display(colorNum);
      Serial.println(" → LCD " + String(count) + ", RGB " + colorName(colorNum));
    } else {
      Serial.println(" (숫자 아님 → 무시)");
    }
  }

  // 2) 시리얼 reset → LCD 0, RGB 꺼짐, 게이트웨이에 reset 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    Serial.println("> " + cmd);
    if (cmd == "reset") {
      showCount(0);
      RGBLED_Display(0);
      Serial.println("LCD 0, RGB 꺼짐");
      loraSend(PEER_ADDRESS, "reset");
    }
  }
}
