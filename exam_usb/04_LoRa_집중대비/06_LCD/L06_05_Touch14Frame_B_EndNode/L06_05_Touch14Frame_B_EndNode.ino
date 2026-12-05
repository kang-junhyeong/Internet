/*
 * ==================================================================
 * 코드명   : L06_05_Touch14Frame_B_EndNode
 * 분류     : [자체] 과제 14주(1) 재현 — 프레임 형식판 엔드노드 (@이름#값!)
 * 구현 기능: 엔드노드(B, 주소 1183).
 *              "@TOUCH#3!" 수신 → LCD 1행 "COUNT : 3", 2행 "COLOR : BLUE" (과제 13 LCD 표시 스타일),
 *                                 RGB count%4 (0 꺼짐, 1 R, 2 G, 3 B) → "@ACK#TOUCH=3!" 회신
 *              시리얼 reset → LCD 0, RGB 꺼짐 → "@RESET#0!" 전송 → 게이트웨이 "@ACK#RESET!" 확인
 *                             (3초 안에 확인 없으면 1회 재전송)
 *              모르는 프레임 → "@ERR#UNKNOWN!", 값이 숫자 아님 → "@ERR#VALUE!"
 * 장/주차  : 14장 LoRa + 10장 LCD + 4장 RGB + 12·13장 프레임 / 과제 14주
 * 출처     : survey/TASKS.md 13.png(LCD "SENSOR : / VALUE :" 표시), 14.png,
 *            original_code/CH05/CH05-02_Touch_RGB_book.txt, CH10/CH10-03_LCDCounter_lec.txt, LORA_PROTOCOL.md §3·§4·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27) 1, RGB LED(캐소드 공통)+220Ω 3
 *            (짝: L06_05_Touch14Frame_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C (+Wire 내장)
 * 핀 연결  : (LORA_PROTOCOL §5 "LoRa + LCD + RGB")
 *            | 장치            | NodeMCU 핀                  |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)   |
 *            | LoRa VDD / GND  | 3V3 / GND                   |
 *            | LCD SCL / SDA   | D1 (GPIO5) / D2 (GPIO4), VCC=Vin(5V) |
 *            | RGB R / G / B   | D7 (GPIO13) / D8 (GPIO15) / D3 (GPIO0) 각 220Ω, 공통 GND |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(NL)
 * 입력 예시: reset
 * 예상 출력:
 *   [A 게이트웨이 모니터]                    [B 엔드노드 모니터]                         [B LCD]
 *   터치 횟수: 1                             [수신] @TOUCH#1! (보낸 주소 1184, RSSI -42) |COUNT : 1       |
 *   [송신] @TOUCH#1!                         카운트 1 → RED                              |COLOR : RED     |
 *   [수신] @ACK#TOUCH=1! (RSSI -41)          [송신] @ACK#TOUCH=1!
 *   엔드노드 표시 확인: 1
 *                                            > reset
 *                                            LCD 0, LED 꺼짐 → @RESET#0! 전송          |COUNT : 0       |
 *   [수신] @RESET#0! …                       [송신] @RESET#0!                            |COLOR : OFF     |
 *   [송신] @ACK#RESET!                       [수신] @ACK#RESET! … 게이트웨이 초기화 확인
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(1183/1184), NETWORK_ID, LCD 주소, RGB 핀, 프레임 문자/이름
 * 원본 대비: 원본 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D8(GPIO15) 부팅 시 LOW, D3(GPIO0) 부팅 시 HIGH 필요 — 부팅 안 되면 RGB G·B선 빼고 리셋
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183    // 내 LoRa 주소 (엔드노드)
#define PEER_ADDRESS 1184    // 상대 LoRa 주소 (게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27      // lcd 주소 값 (안 되면 0x3F)
#define lcdColumns 16
#define lcdRows 2
const int rLedPin = 13;      // D7 RGB 빨강
const int gLedPin = 15;      // D8 RGB 초록
const int bLedPin = 0;       // D3 RGB 파랑
const unsigned long ACK_TIMEOUT = 3000;  // reset 확인 대기
const String FRAME_START = "@";   // 게이트웨이와 같게
const String FRAME_SEP   = "#";
const String FRAME_END   = "!";
const String NAME_TOUCH  = "TOUCH";
const String NAME_RESET  = "RESET";
const String NAME_ACK    = "ACK";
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

#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);

int touchCount = 0;
String colorName[4] = {"OFF", "RED", "GREEN", "BLUE"};
String frameName = "";
String frameValue = "";
boolean waitingResetOk = false;
unsigned long resetSendTime = 0;
int resetRetry = 0;

// 교재 5-2 RGBLED_Display() (0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
       digitalWrite(rLedPin, LOW);  //rLED끄기
       digitalWrite(gLedPin, LOW);  //gLED끄기
       digitalWrite(bLedPin, LOW);  //bLED끄기
     break;
    case 1 :
       digitalWrite(rLedPin, HIGH);  //rLED켜기
       digitalWrite(gLedPin, LOW);  //gLED끄기
       digitalWrite(bLedPin, LOW);  //bLED끄기
     break;
    case 2 :
       digitalWrite(rLedPin, LOW);  //rLED끄기
       digitalWrite(gLedPin, HIGH);  //gLED켜기
       digitalWrite(bLedPin, LOW);  //bLED끄기
     break;
    case 3 :
       digitalWrite(rLedPin, LOW);  //rLED끄기
       digitalWrite(gLedPin, LOW);  //gLED끄기
       digitalWrite(bLedPin, HIGH);  //bLED켜기
     break;
  }
}

// 프레임 만들기
String makeFrame(String name, String value) {
  return FRAME_START + name + FRAME_SEP + value + FRAME_END;
}

// 프레임 분석
boolean parseFrame(String s) {
  if (!s.startsWith(FRAME_START) || !s.endsWith(FRAME_END)) return false;
  int sep = s.indexOf(FRAME_SEP, FRAME_START.length());
  if (sep < 0) return false;
  frameName  = s.substring(FRAME_START.length(), sep);
  frameValue = s.substring(sep + FRAME_SEP.length(), s.length() - FRAME_END.length());
  frameName.trim();  frameName.toUpperCase();
  frameValue.trim();
  return true;
}

// 문자열이 숫자로만 되어 있는지
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s.charAt(i) < '0' || s.charAt(i) > '9') return false;
  }
  return true;
}

// LCD 두 줄 + RGB 표시
void showCount(int count) {
  int colorNum = count % 4;
  RGBLED_Display(colorNum);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("COUNT : ");
  lcd.print(count);
  lcd.setCursor(0, 1);
  lcd.print("COLOR : ");
  lcd.print(colorName[colorNum]);
}

// 게이트웨이 프레임 처리
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) {
    Serial.println("프레임 아님 → 무시");
    return;
  }
  if (frameName == NAME_TOUCH) {                                 // @TOUCH#3!
    if (!isNumber(frameValue) || frameValue.length() > 6) {
      loraSend(PEER_ADDRESS, makeFrame("ERR", "VALUE"));
      return;
    }
    touchCount = frameValue.toInt();
    showCount(touchCount);
    Serial.println("카운트 " + String(touchCount) + " → " + colorName[touchCount % 4]);
    loraSend(PEER_ADDRESS, makeFrame(NAME_ACK, NAME_TOUCH + "=" + String(touchCount)));  // @ACK#TOUCH=3!
  }
  else if (frameName == NAME_ACK && frameValue == NAME_RESET) {  // @ACK#RESET!
    waitingResetOk = false;
    Serial.println("게이트웨이 초기화 확인");
  }
  else {
    Serial.println("모르는 프레임: " + frameName);
    loraSend(PEER_ADDRESS, makeFrame("ERR", "UNKNOWN"));
  }
}

// reset 프레임 전송 + 확인 대기
void sendReset() {
  resetRetry = 0;
  loraSend(PEER_ADDRESS, makeFrame(NAME_RESET, "0"));             // @RESET#0!
  waitingResetOk = true;
  resetSendTime = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  lcd.init();
  lcd.backlight();
  showCount(0);
  loraSetup();               // LoRa 설정 (주소 1183)
  Serial.println("엔드노드(프레임판) 준비 — 시리얼에 reset 입력 시 초기화");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset")) {
      Serial.println("> " + cmd);
      touchCount = 0;
      showCount(0);
      Serial.println("LCD 0, LED 꺼짐 → " + makeFrame(NAME_RESET, "0") + " 전송");
      sendReset();
    } else if (cmd.length() > 0) {
      Serial.println("> " + cmd + " (reset 만 사용 가능)");
    }
  }

  if (waitingResetOk && millis() - resetSendTime > ACK_TIMEOUT) {
    if (resetRetry < 1) {
      resetRetry++;
      Serial.println("[타임아웃] 게이트웨이 확인 없음 → reset 재전송");
      loraSend(PEER_ADDRESS, makeFrame(NAME_RESET, "0"));
      resetSendTime = millis();
    } else {
      Serial.println("[실패] 게이트웨이 응답 없음 — 주소/NETWORKID/전원 확인");
      waitingResetOk = false;
    }
  }
}
