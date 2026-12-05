/*
 * ==================================================================
 * 코드명   : T14_03_B_EndNode_Frame
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) 엔드노드 (프레임 형식판)
 * 구현 기능: "@CNT#3!" 수신 → LCD 에 3 표시, RGB = 3 % 4 (0 꺼짐, 1 R, 2 G, 3 B)
 *            시리얼 "reset" → LCD 0, RGB 꺼짐, 게이트웨이로 "@RESET#0!" 전송. 형식이 틀린 메시지는 "[무효]" 출력
 * 장/주차  : 14장 LoRa + 10장 LCD + 4장 RGB + 12장 프레임 / 과제 14주(1) 응용
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3·§4·§5, original_code/CH10 LCD, original_code/CH14 sendData()
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C LCD 16x2 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (상대 보드: T14_03_A_Gateway_Frame)
 * 라이브러리: SoftwareSerial(코어 내장), Wire, LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD SCL-D1, SDA-D2, VCC-VIN/3V3, GND-GND
 *            RGB R-D7(GPIO13), G-D8(GPIO15), B-D3(GPIO0) (각 220Ω), 공통 캐소드-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1183 / 상대 1184 / NETWORKID 6
 * 메시지   : A→B "@CNT#<숫자>!"   /   B→A "@RESET#0!"
 * 입력 예시/예상 출력:
 *   [수신] @CNT#2! (from 1184, RSSI -40) → LCD 2, RGB 초록(G)
 *   [수신] CNT2 (from 1184) → [무효] 프레임 형식 아님
 *   > reset → LCD 0, RGB 꺼짐 / [송신] @RESET#0!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 핀, 프레임 문자(게이트웨이와 동일하게)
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
const char FRAME_START = '@';      // 시작문자
const char FRAME_SEP   = '#';      // 구분자
const char FRAME_END   = '!';      // 종료문자
String CMD_COUNT = "CNT";          // 카운트 명령 이름
String CMD_RESET = "RESET";        // 리셋 명령 이름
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
LiquidCrystal_I2C lcd(lcdAddress, 16, 2);   // 16열 2행

int count = 0;
String colorName[4] = {"꺼짐", "빨강(R)", "초록(G)", "파랑(B)"};
String frameCmd = "";              // 분석한 프레임의 명령 이름
String frameVal = "";              // 분석한 프레임의 값

// RGB LED 켜기/끄기 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 숫자 LCD 표시 + RGB (n % 4)
void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Count : ");
  lcd.print(n);
  int c = n % 4;
  RGBLED_Display(c == 1, c == 2, c == 3);   // 0 이면 모두 꺼짐
  Serial.println(" → LCD " + String(n) + ", RGB " + colorName[c]);
}

// 프레임 만들기
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// 프레임 분석: "@CMD#VAL!" → frameCmd, frameVal
bool parseFrame(String s) {
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.indexOf(FRAME_END, sp + 1);
  if (st < 0 || sp < 0 || en < 0) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return frameCmd.length() > 0;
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
  Serial.print("엔드노드(" + String(MY_ADDRESS) + ") 준비 [프레임]");
  showCount(0);
}

void loop() {
  // 1) "@CNT#n!" 수신 → 표시
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (!parseFrame(rx)) {
      Serial.println(" → [무효] 프레임 형식 아님");
    } else if (frameCmd == CMD_COUNT && isNumber(frameVal)) {
      count = frameVal.toInt();
      showCount(count);
    } else {
      Serial.println(" → [무효] 명령/값 오류 (" + frameCmd + ", " + frameVal + ")");
    }
  }

  // 2) 시리얼 "reset" → 초기화 + "@RESET#0!" 송신
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset")) {
      Serial.print("> reset");
      count = 0;
      showCount(0);
      loraSend(PEER_ADDRESS, makeFrame(CMD_RESET, "0"));
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (reset 만 사용)");
    }
  }
}
