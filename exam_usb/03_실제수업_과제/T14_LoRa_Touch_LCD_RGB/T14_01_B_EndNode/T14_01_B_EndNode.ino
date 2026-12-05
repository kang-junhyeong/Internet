/*
 * ==================================================================
 * 코드명   : T14_01_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) "LoRa를 사용한 센서 제어" 엔드노드
 * 구현 기능: 게이트웨이(1184)에서 받은 숫자를 문자 LCD 에 표시하고 RGB LED 를 숫자에 맞춰 표시
 *            (숫자 % 4 : 0 꺼짐 → 1 R → 2 G → 3 B → 4 꺼짐 → 5 R ...)
 *            엔드노드 시리얼 모니터에서 "reset" 입력 → LCD 0, RGB 꺼짐, 게이트웨이로 "reset" 전송(게이트웨이 카운트 0)
 * 장/주차  : 14장 LoRa + 10장 I2C LCD + 4장 RGB LED / 과제 14주(1) (task/14.png)
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3(공통 블록)·§5("LoRa + LCD + RGB" 핀),
 *            교수님 original_code/CH14 sendData()/AT 설정, original_code/CH10 LCD 사용법(lcd.init/backlight/setCursor)
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 *            (상대 보드: T14_01_A_Gateway_Poll 또는 T14_02_A_Gateway_Int)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V, 글자가 흐리면) 또는 3V3, GND-GND, SCL-D1(GPIO5), SDA-D2(GPIO4)
 *            RGB R-220Ω-D7(GPIO13), G-220Ω-D8(GPIO15), B-220Ω-D3(GPIO0), 공통 캐소드(긴 다리)-GND
 *            ※ 교재 표준 RGB 핀(D1/D2/D3)은 D1/D2 가 LCD(I2C)라 사용 불가 → 프로토콜 §5 배치 R=D7, G=D8, B=D3
 *            ※ D8(GPIO15)은 부팅 시 LOW, D3(GPIO0)는 부팅 시 HIGH 필요 — 저항+LED 직렬이면 보통 문제없음.
 *              부팅이 안 되면 B 를 D0(GPIO16, PWM 불가지만 켜기/끄기는 가능)로 옮기고 BLUE_PIN 만 바꿀 것
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (과제 지시. trim() 으로 "Both NL & CR" 도 동작)
 * 주소     : 이 보드 1183(엔드노드) / 상대 1184(게이트웨이) / NETWORKID 6
 * 메시지   : A→B 숫자 문자열 "1","2",...  /  B→A "reset"
 * 입력 예시/예상 출력:
 *   [엔드노드 1183 모니터]                         [LCD]             [RGB]
 *   LoRa Ready !!  → LCD 0, RGB 꺼짐                "Count : 0"        꺼짐
 *   [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB 빨강(R)  "Count : 1"   R
 *   [수신] 2 (from 1184, RSSI -40) → LCD 2, RGB 초록(G)  "Count : 2"   G
 *   [수신] 3 ... → 파랑(B) / [수신] 4 ... → 꺼짐 / [수신] 5 ... → 빨강(R)
 *   > reset  (모니터에 입력)  → LCD 0, RGB 꺼짐 / [송신] reset
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, RGB 핀, COMMON_ANODE, LCD 주소, LCD 표시 문구
 *            [시험 수정 구간: 색 규칙] → 숫자→색 대응 바꾸기 (예: 5단계 R→G→B→백색→꺼짐)
 * 원본 대비: 해당 없음(자체 작성). 색은 "받은 숫자 % 4" 로 결정 (과제 "꺼짐->R->G->B->꺼짐" 순환).
 *            게이트웨이가 보낸 숫자를 그대로 표시하므로 패킷 하나를 놓쳐도 다음 숫자에서 바로 맞춰짐.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183    // 엔드노드 주소 (과제: 전화번호 끝 4자리)
#define PEER_ADDRESS 1184    // 게이트웨이 주소 (과제: 전화번호 + 1)
#define NETWORK_ID   6       // 과제 "6,7,8" → 분반/조 값 하나. 두 보드 반드시 동일
#define RED_PIN   D7         // RGB 빨강 (GPIO13)
#define GREEN_PIN D8         // RGB 초록 (GPIO15)
#define BLUE_PIN  D3         // RGB 파랑 (GPIO0)
const bool COMMON_ANODE = false;   // 애노드 공통 RGB 면 true (HIGH/LOW 반전)
#define lcdAddress 0x27      // LCD I2C 주소 (아무것도 안 나오면 0x3F)
#define lcdColumns 16        // LCD 열의 수
#define lcdRows    2         // LCD 행의 수
String LCD_LABEL = "Count : ";     // LCD 1행 숫자 앞 글자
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

#include <LiquidCrystal_I2C.h>   // LCD 라이브러리 삽입 (교재 10장)
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);   // 인스턴스 생성

int count = 0;                   // 현재 표시 중인 숫자
String colorName[4] = {"꺼짐", "빨강(R)", "초록(G)", "파랑(B)"};   // 시리얼 출력용 색 이름

// RGB LED 에 켜기/끄기 값 출력 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 숫자를 LCD 에 표시하고, 숫자에 맞는 색을 RGB LED 에 표시
void showCount(int n) {
  lcd.clear();                       // 화면 지우고 커서 홈
  lcd.setCursor(0, 0);               // 1행 1열
  lcd.print(LCD_LABEL);
  lcd.print(n);                      // 예) "Count : 3"

  // ===== [시험 수정 구간: 색 규칙] =====
  int c = n % 4;                     // 0 꺼짐, 1 R, 2 G, 3 B
  if (c == 0)      RGBLED_Display(0, 0, 0);
  else if (c == 1) RGBLED_Display(1, 0, 0);
  else if (c == 2) RGBLED_Display(0, 1, 0);
  else             RGBLED_Display(0, 0, 1);
  // ===== [색 규칙 끝] =====
  Serial.println(" → LCD " + String(n) + ", RGB " + colorName[c]);
}

// 문자열이 0 이상의 정수(숫자만)인지 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

void setup() {
  Serial.begin(115200);          // 시리얼 모니터 통신속도
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);       // 시작은 꺼짐
  lcd.init();                    // lcd 초기화
  lcd.backlight();               // 백라이트 켜기
  lcd.print("LoRa EndNode");
  delay(100);
  Serial.println();
  loraSetup();                   // AT, RESET, PARAMETER, BAND 920.9MHz, ADDRESS, NETWORKID
  Serial.print("엔드노드(" + String(MY_ADDRESS) + ") 준비. 시리얼에 reset 입력 시 초기화");
  count = 0;
  showCount(count);              // LCD 0, RGB 꺼짐
}

void loop() {
  // 1) 게이트웨이에서 숫자 수신 → LCD·RGB 표시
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

  // 2) 시리얼 모니터 "reset" → LCD 0, RGB 꺼짐, 게이트웨이에 reset 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');   // "새 줄" 까지 읽기
    cmd.trim();                                  // '\r'·공백 제거
    if (cmd.equalsIgnoreCase("reset")) {
      Serial.print("> reset");
      count = 0;
      showCount(count);
      loraSend(PEER_ADDRESS, "reset");           // 게이트웨이 터치 카운트 초기화 요청
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (reset 만 사용)");
    }
  }
}
