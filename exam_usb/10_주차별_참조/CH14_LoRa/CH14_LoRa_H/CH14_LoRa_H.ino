// ============================================================
// [파일명] CH14_LoRa_H.ino
// [역할] 받은 카운트 표시/색 변경, reset 처리 후 회신 (엔드노드 1183)
// [키워드] LoRa, 터치 카운트, LCD, RGB, reset
// [동작] 수신 → reset 여부 → 표시/색 → 응답
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// [배선 — I2C LCD 16×2 (주소 0x27)]
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [배선 — RGB LED 5mm 공통음극 (R=D7 G=D8 B=D3)]
//   R 양극 → 220Ω 저항 → D7(GPIO13)
//   GND(가장 긴 다리) → GND
//   G 양극 → 220Ω 저항 → D8(GPIO15)
//   B 양극 → 220Ω 저항 → D3(GPIO0) ← 부팅시 HIGH 필요(풀업 확인)
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// 명령어/포맷 변경    → loop() 내 if/else 조건
// LCD 출력 변경       → lcd.setCursor() 및 lcd.print()
// 색 매핑 변경        → showCount() 내 if/else 조건
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183   // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 1184   // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define PIN_R 13   // D7(GPIO13) RGB 빨강 — LCD D1/D2와 충돌 방지
#define PIN_G 15   // D8(GPIO15) RGB 초록 — 부팅시 LOW 필요 (캐소드공통+저항은 OK)
#define PIN_B 0    // D3(GPIO0)  RGB 파랑 — 부팅시 HIGH 필요 (캐소드공통+저항은 OK)
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);  // [수정] 주소 0x27 또는 0x3F

int count = 0;


// ===== [3. FUNCTION — LoRa 공통, 수정 불필요] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집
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
  if (debug) Serial.print(response);
  return response;
}

// [공통] LoRa 초기 설정 — AT 명령 순서 고정, 수정 금지
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// [공통] 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// [공통] +RCV 수신 → payload 반환
// [예시] "+RCV=1184,3,100,-45,8" → "100"
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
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

void setRGB(int r, int g, int b) {
  // [주의] 코어 2.x: 0~1023 / 코어 3.x: 0~255 기본 → setup에 analogWriteRange(255) 추가
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0);  // 커서를 1행 1열(0-based)로 이동. [수정] 행(0~1), 열(0~15)
  lcd.print("Count: " + String(n));
  // ===== [시험 수정 구간: 색 매핑] =====
  // [수정] 카운트 값에 따른 색 변경 조건 조정
  if      (n % 4 == 1) setRGB(255,   0,   0);  // 빨강
  else if (n % 4 == 2) setRGB(  0, 255,   0);  // 초록
  else if (n % 4 == 3) setRGB(  0,   0, 255);  // 파랑
  else                 setRGB(  0,   0,   0);  // 꺼짐 (n%4==0)
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  analogWriteRange(255);        // [권장] 코어 버전 무관하게 0~255 통일
  lcd.init(); lcd.backlight();  // LCD I2C 초기화
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  setRGB(0, 0, 0);              // 시작 시 RGB 꺼짐
  loraSetup();                  // LoRa 공통 함수 호출
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive(); // 수신 메시지 ("" 이면 없음)
  if (rx.length() == 0) return;
  Serial.println("수신: " + rx);
  // ===== [시험 수정 구간: 수신 처리] =====
  if (rx == "reset") {           // [수정] reset 명령어 변경 가능
    count = 0;
    setRGB(0, 0, 0);
    lcd.clear();
    lcd.setCursor(0, 0);  // [수정] 행(0~1), 열(0~15)
    lcd.print("Reset!");
    loraSend(PEER_ADDRESS, "reset_ok");  // [수정] 응답 메시지 변경 가능
  } else {
    count = rx.toInt();          // [수정] 정수 외 형식이면 파싱 방법 변경
    showCount(count);
  }
  // ===== [수정 구간 끝] =====
}
