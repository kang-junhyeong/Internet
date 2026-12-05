/*
 * ==================================================================
 * 코드명   : S02_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET02 문제 1 (엔드노드)  ※ 과제 14주(1) 변형
 * 구현 기능: 엔드노드(주소 2001) — 게이트웨이(2002)의 "COUNT=n" 수신
 *            ① LCD 1행 "COUNT: n", 2행 "COLOR: 색이름"
 *            ② RGB LED 를 n % 5 에 따라 OFF(0)→RED(1)→GREEN(2)→BLUE(3)→WHITE(4)→OFF … 표시
 *            ③ "ACK=n" 회신
 *            ④ 엔드노드 시리얼에 reset 입력 → LCD 0 / LED OFF + "RESET" 을 게이트웨이로 전송
 *            ⑤ 게이트웨이에서 "RESET" 수신 → LCD 0 / LED OFF (회신 없음 — 무한 반복 방지)
 * 장/주차  : 14장 LoRa / 13주 + 10장 I2C LCD + 4장 RGB LED
 * 출처     : 자체 작성 — SET02/PROBLEM.md, task/14.png(과제 14주(1)) 요구 변형, LORA_PROTOCOL.md §3·§5(LoRa+LCD+RGB 핀),
 *            교수님 sendData()/AT 설정 순서, RGBLED_Display() 함수명은 교재 4장
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (상대: S02_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN, GND-GND, SCL-D1, SDA-D2 (0x27)
 *            RGB R-D7(GPIO13), G-D8(GPIO15), B-D3(GPIO0), 공통(긴 다리)-GND   ※ LCD가 D1/D2 사용 → RGB 재배치
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(NL)  (과제 원문 지정)
 * 주소     : 이 보드 2001 / 상대 2002 / NETWORKID 7 / 920.9MHz
 * 메시지   : GW→EN "COUNT=n", "RESET" / EN→GW "ACK=n", "RESET"
 * 입력 예시/예상 출력:
 *   [EN 모니터] [수신] COUNT=3 (RSSI -40)   → COUNT=3 COLOR=BLUE → [송신] ACK=3 / LCD "COUNT: 3" "COLOR: BLUE"
 *   reset 입력  → [RESET] by EndNode → [송신] RESET / LCD "COUNT: 0" "COLOR: OFF"
 *   [수신] RESET → [RESET] by Gateway / LCD "COUNT: 0" "COLOR: OFF"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, RGB 핀, 색 순서 배열, LED_ON(애노드 공통이면 LOW)
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   2001    // 엔드노드 주소 (전화번호 끝 4자리 예)
#define PEER_ADDRESS 2002    // 게이트웨이 주소
#define NETWORK_ID   7       // 두 보드 동일
#define lcdAddress 0x27
#define lcdColumns 16
#define lcdRows    2
#define RED_PIN   D7         // RGB 빨강
#define GREEN_PIN D8         // RGB 초록
#define BLUE_PIN  D3         // RGB 파랑
#define LED_ON  HIGH         // 캐소드 공통: HIGH=켜짐 (애노드 공통이면 LOW)
#define LED_OFF LOW
const int COLOR_NUM = 5;     // 색 개수 (OFF, RED, GREEN, BLUE, WHITE)
String colorName[COLOR_NUM] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};
int colorR[COLOR_NUM] = {0, 1, 0, 0, 1};
int colorG[COLOR_NUM] = {0, 0, 1, 0, 1};
int colorB[COLOR_NUM] = {0, 0, 0, 1, 1};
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

// LCD 두 줄 표시
void lcdShow(String line0, String line1) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line0.substring(0, lcdColumns));
  lcd.setCursor(0, 1);
  lcd.print(line1.substring(0, lcdColumns));
}

// RGB LED 표시 (각 1=켜짐, 0=꺼짐)
void RGBLED_Display(int r, int g, int b) {
  digitalWrite(RED_PIN, r ? LED_ON : LED_OFF);
  digitalWrite(GREEN_PIN, g ? LED_ON : LED_OFF);
  digitalWrite(BLUE_PIN, b ? LED_ON : LED_OFF);
}

// 카운트 값을 LCD + RGB 에 표시
void showCount(int count) {
  int idx = count % COLOR_NUM;                       // 0→OFF, 1→RED, ...
  RGBLED_Display(colorR[idx], colorG[idx], colorB[idx]);
  lcdShow("COUNT: " + String(count), "COLOR: " + colorName[idx]);
  Serial.println("COUNT=" + String(count) + " COLOR=" + colorName[idx]);
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);
  lcd.init();
  lcd.backlight();
  lcdShow("EndNode " + String(MY_ADDRESS), "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  showCount(0);
  Serial.println("[EN] 대기 중. reset 입력 시 초기화");
}

void loop() {
  // 1) LoRa 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 엔드노드 시리얼 reset
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      Serial.println("[RESET] by EndNode");
      showCount(0);
      loraSend(PEER_ADDRESS, "RESET");
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 명령: " + cmd + " (reset 만 가능)");
    }
  }
}

// ===== [시험 수정 구간: 수신 처리] =====
// 게이트웨이 메시지 처리: COUNT=n → 표시 + ACK / RESET → 초기화
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith("COUNT=")) {
    int count = rx.substring(6).toInt();
    showCount(count);
    loraSend(PEER_ADDRESS, "ACK=" + String(count));
  } else if (rx == "RESET") {
    Serial.println("[RESET] by Gateway");
    showCount(0);                                    // 회신하지 않음
  }
}
// ===== [수정 구간 끝] =====
