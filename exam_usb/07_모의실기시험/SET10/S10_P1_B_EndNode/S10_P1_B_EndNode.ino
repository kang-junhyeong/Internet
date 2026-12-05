/*
 * ==================================================================
 * 코드명   : S10_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET10 문제1 엔드노드 [과제 그대로] (과제 14주(1))
 * 구현 기능: 게이트웨이(1184)가 보낸 숫자를 문자 LCD에 표시, RGB LED 를 숫자 % 4 로 표시
 *            (0 꺼짐 → 1 R → 2 G → 3 B → 4 꺼짐 → ...)
 *            시리얼 모니터에서 "reset" 입력 → LCD 0, RGB 꺼짐, 게이트웨이로 "reset" 전송(게이트웨이 카운트 0)
 * 장/주차  : 14장 LoRa + 10장 I2C LCD + 4장 RGB LED / 과제 14주(1) (task/14.png)
 * 출처     : survey/TASKS.md 14.png 전사, LORA_PROTOCOL.md §3·§5("LoRa + LCD + RGB" → RGB D7/D8/D3),
 *            교수님 original_code/CH14 sendData()/AT 설정, 교재 10장 LCD
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (상대: S10_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD SCL-D1(GPIO5), SDA-D2(GPIO4), VCC-VIN, GND-GND
 *            RGB R-220Ω-D7(GPIO13), G-220Ω-D8(GPIO15), B-220Ω-D3(GPIO0), 공통(긴 다리)-GND
 *            ※ D1/D2 가 LCD 라 교재 RGB 핀(D1/D2/D3) 사용 불가 → R=D7, G=D8, B=D3
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (과제 지시)
 * 주소     : 이 보드 1183(엔드노드) / 상대 1184(게이트웨이) / NETWORKID 6
 * 메시지   : 게이트웨이→엔드노드 "1","2",... / 엔드노드→게이트웨이 "reset"
 * 입력 예시/예상 출력:
 *   [엔드노드 1183 모니터]                                    [LCD]          [RGB]
 *   LoRa Ready !! → LCD 0, RGB 꺼짐                           "Count : 0"     꺼짐
 *   [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB 빨강(R)        "Count : 1"     R
 *   [수신] 2 ... → LCD 2, RGB 초록(G) / 3 → 파랑(B) / 4 → 꺼짐
 *   > reset → LCD 0, RGB 꺼짐 / [송신] reset                   "Count : 0"     꺼짐
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, RGB 핀, COMMON_ANODE, LCD 주소 / [색 규칙]
 * 원본 대비: 해당 없음(자체 작성). 색은 "받은 숫자 % 4" (패킷을 하나 놓쳐도 다음 숫자에서 맞춰짐)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183    // 엔드노드 주소 (전화번호 끝 4자리)
#define PEER_ADDRESS 1184    // 게이트웨이 주소 (+1)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'     // (이 문제에서는 미사용 — 공통 블록용)
#define FRAME_SEP    '#'
#define FRAME_END    '!'
#define RED_PIN   D7         // RGB 빨강 (GPIO13)
#define GREEN_PIN D8         // RGB 초록 (GPIO15)
#define BLUE_PIN  D3         // RGB 파랑 (GPIO0)
#define COMMON_ANODE false   // 애노드 공통이면 true
#define lcdAddress 0x27
String LCD_LABEL = "Count : ";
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
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(lcdAddress, 16, 2);

int count = 0;
String colorName[4] = {"꺼짐", "빨강(R)", "초록(G)", "파랑(B)"};

// RGB LED 켜기/끄기 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 숫자를 LCD 에 표시하고 숫자 % 4 색을 RGB 로 표시
void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(LCD_LABEL);
  lcd.print(n);
  // ===== [시험 수정 구간: 색 규칙] =====
  int c = n % 4;                 // 0 꺼짐, 1 R, 2 G, 3 B
  if (c == 0)      RGBLED_Display(0, 0, 0);
  else if (c == 1) RGBLED_Display(1, 0, 0);
  else if (c == 2) RGBLED_Display(0, 1, 0);
  else             RGBLED_Display(0, 0, 1);
  // ===== [색 규칙 끝] =====
  Serial.println(" → LCD " + String(n) + ", RGB " + colorName[c]);
}

// 0 이상 정수 문자열인지
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);
  lcd.init();
  lcd.backlight();
  lcd.print("LoRa EndNode");
  delay(100);
  Serial.println();
  loraSetup();
  Serial.print("엔드노드(" + String(MY_ADDRESS) + ") 준비. reset 입력 시 초기화");
  showCount(0);
}

void loop() {
  // 1) 게이트웨이 숫자 수신 → LCD·RGB
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (isNumber(rx)) {
      count = rx.toInt();
      showCount(count);
    } else {
      Serial.println(" → 숫자가 아님, 무시");
    }
  }

  // 2) 시리얼 "reset" → 초기화 + 게이트웨이에 reset 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset")) {
      Serial.print("> reset");
      count = 0;
      showCount(count);
      loraSend(PEER_ADDRESS, "reset");
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + " (reset 만 사용)");
    }
  }
}
