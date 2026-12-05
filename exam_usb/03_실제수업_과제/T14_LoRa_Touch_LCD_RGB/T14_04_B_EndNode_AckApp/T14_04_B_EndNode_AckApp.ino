/*
 * ==================================================================
 * 코드명   : T14_04_B_EndNode_AckApp
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) 응용 엔드노드 (ACK 회신 + LCD 2행 색 이름)
 * 구현 기능: 숫자 수신 → LCD 1행 "Count : 3", 2행 "Color : BLUE", RGB = 숫자 % 4 → 게이트웨이에 "ACK=3,BLUE" 회신
 *            시리얼 "reset" → LCD 0 / OFF, RGB 꺼짐, 게이트웨이로 "reset" 전송 (기본 과제 동작)
 *            게이트웨이가 보낸 "reset" 수신 → 0 / OFF 표시 후 "ACK=0,OFF" 회신 (reset 을 되돌려 보내지 않음 → 무한 반복 방지)
 *            상대 주소(1184)가 아닌 곳에서 온 메시지는 무시
 * 장/주차  : 14장 LoRa + 10장 LCD + 4장 RGB / 과제 14주(1) 응용
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3·§4·§5, original_code/CH10 LCD, original_code/CH14 sendData()
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C LCD 16x2 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (상대 보드: T14_04_A_Gateway_AckApp)
 * 라이브러리: SoftwareSerial(코어 내장), Wire, LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD SCL-D1, SDA-D2 / RGB R-D7(GPIO13), G-D8(GPIO15), B-D3(GPIO0), 공통 캐소드-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1183 / 상대 1184 / NETWORKID 6
 * 메시지   : A→B "3", "reset"   /   B→A "ACK=3,BLUE", "reset"
 * 입력 예시/예상 출력:
 *   [수신] 3 (from 1184, RSSI -40) → LCD 3, RGB BLUE / [송신] ACK=3,BLUE      LCD: "Count : 3" / "Color : BLUE"
 *   > reset → LCD 0, RGB OFF / [송신] reset
 *   [수신] reset (from 1184) → LCD 0, RGB OFF / [송신] ACK=0,OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, RGB 핀, 색 이름(LCD 는 영문만)
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183    // 엔드노드 주소
#define PEER_ADDRESS 1184    // 게이트웨이 주소
#define NETWORK_ID   6       // 두 보드 동일
#define RED_PIN   D7         // RGB 빨강 (GPIO13)
#define GREEN_PIN D8         // RGB 초록 (GPIO15)
#define BLUE_PIN  D3         // RGB 파랑 (GPIO0)
const bool COMMON_ANODE = false;   // 애노드 공통이면 true
#define lcdAddress 0x27      // LCD 주소 (안 되면 0x3F)
String colorName[4] = {"OFF", "RED", "GREEN", "BLUE"};   // LCD·ACK 용 색 이름 (영문만, LCD 한글 불가)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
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
// ===== LoRa 공통 코드 블록 끝 =====

#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(lcdAddress, 16, 2);

int count = 0;

// RGB LED 켜기/끄기 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 숫자·색 이름 LCD 표시 + RGB. 색 이름 반환
String showCount(int n) {
  int c = n % 4;                              // 0 OFF, 1 RED, 2 GREEN, 3 BLUE
  RGBLED_Display(c == 1, c == 2, c == 3);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Count : ");
  lcd.print(n);
  lcd.setCursor(0, 1);
  lcd.print("Color : " + colorName[c]);
  Serial.println(" → LCD " + String(n) + ", RGB " + colorName[c]);
  return colorName[c];
}

// 숫자만으로 된 문자열인지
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
  delay(100);
  Serial.println();
  loraSetup();
  Serial.print("엔드노드(" + String(MY_ADDRESS) + ") 준비 [ACK 응용]");
  showCount(0);
}

void loop() {
  // 1) 게이트웨이 메시지 처리
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rxAddress != PEER_ADDRESS) {
      Serial.println(" → 상대 주소 아님, 무시");
    } else if (isNumber(rx)) {
      count = rx.toInt();
      String color = showCount(count);
      loraSend(PEER_ADDRESS, "ACK=" + String(count) + "," + color);
    } else if (rx.equalsIgnoreCase("reset")) {   // 게이트웨이 쪽에서 reset
      count = 0;
      String color = showCount(0);
      loraSend(PEER_ADDRESS, "ACK=0," + color);   // reset 을 되돌려 보내지 않음
    } else {
      Serial.println(" → 알 수 없는 메시지, 무시");
    }
  }

  // 2) 시리얼 "reset"
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset")) {
      Serial.print("> reset");
      count = 0;
      showCount(0);
      loraSend(PEER_ADDRESS, "reset");
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (reset 만 사용)");
    }
  }
}
