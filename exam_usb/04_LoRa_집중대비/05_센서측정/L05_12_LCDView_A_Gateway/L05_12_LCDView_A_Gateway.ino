/*
 * ==================================================================
 * 코드명   : L05_12_LCDView_A_Gateway
 * 분류     : [자체] LoRa 수신 온습도를 I2C LCD에 표시하는 게이트웨이 (교재 10장 LCD 응용)
 * 구현 기능: 게이트웨이(116). B의 "@TEMPHUMI#24.5,40.1!"(또는 @TEMP#, @HUMI#)를 받아 LCD 16x2 에
 *              1행 "T: 24.5" + 도(°) + "C"      2행 "H: 40.1 %" + 오른쪽에 RSSI
 *            "@ERR#DHT!" → 2행 "DHT ERROR", NO_DATA_MS 동안 아무것도 안 오면 2행 "No data..."
 *            모니터 입력: TEMPHUMI / TEMP / HUMI → B에 즉시 요청
 * 장/주차  : 14장 LoRa + 10장 I2C LCD / 10·14주
 * 출처     : 자체 제작 (근거: original_code/CH10/CH10-04_BH1750LCD_book.txt(LCD 사용법),
 *            survey/TASKS.md 13.png(°C 표시), CH14-06_RxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27) 1 (짝: L05_12_LCDView_B_EndNode, L05_04 B와도 호환)
 * 라이브러리: SoftwareSerial, Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-Vin(5V), GND-GND, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: TEMPHUMI
 * 예상 출력: [A 모니터] [수신] @TEMPHUMI#24.5,40.1! (RSSI -40)
 *                       => T=24.5 C  H=40.1 %  (LCD 갱신)
 *            [LCD]  T: 24.5°C
 *                   H: 40.1 %    -40
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LCD 주소(0x27/0x3F), 무수신 경고 시간
 * 원본 대비: 자체 제작 (도 기호는 LCD 문자코드 223 = (char)223)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 검수 수정: @ERR#UNKNOWN! 수신 시 LCD에 "DHT ERROR NOWN"으로 잘려 표시되던 문제 → DHT 계열이 아니면 "ERR 코드" 표시
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // B 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
const unsigned long REPLY_TIMEOUT = 3000;
const int MAX_RETRY = 1;
#define lcdAddress 0x27      // LCD 주소 (안 나오면 0x3F)
#define lcdColumns 16
#define lcdRows 2
const unsigned long NO_DATA_MS = 10000;   // 이 시간 동안 수신 없으면 "No data..." 표시
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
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
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// ===== A측 요청/타임아웃 도우미 =====
String lastRequest = "";         // 마지막으로 보낸 요청 (재전송용)
unsigned long reqTime = 0;       // 요청 보낸 시각
bool waitingReply = false;       // 응답 기다리는 중?
int retryLeft = 0;               // 남은 재전송 횟수

// 사용자 입력 → 요청 프레임: "temp" → "@GET#TEMP!", "GET TEMP" → "@GET#TEMP!"
//   '@' 또는 '!'로 시작하면 직접 쓴 프레임으로 보고 그대로 보냄
String makeRequest(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return "";
  if (cmd.charAt(0) == FRAME_START || cmd.charAt(0) == '!') return cmd;
  cmd.toUpperCase();
  if (cmd.startsWith("GET ")) {
    cmd = cmd.substring(4);
    cmd.trim();
  }
  return makeFrame("GET", cmd);
}

// 요청 송신 + 타임아웃 측정 시작
void sendRequest(String req) {
  lastRequest = req;
  loraSend(PEER_ADDRESS, req);
  reqTime = millis();
  waitingReply = true;
  retryLeft = MAX_RETRY;
}

// 타임아웃 검사 (loop에서 매번 호출): REPLY_TIMEOUT 동안 응답 없으면 재전송/포기
void checkTimeout() {
  if (!waitingReply) return;
  if (millis() - reqTime < REPLY_TIMEOUT) return;
  if (retryLeft > 0) {
    retryLeft--;
    Serial.println("[타임아웃] 재전송: " + lastRequest);
    loraSend(PEER_ADDRESS, lastRequest);
    reqTime = millis();
  } else {
    Serial.println("[타임아웃] 응답 없음 → B 전원·주소·NETWORK_ID·배선(TX/RX 교차) 확인");
    waitingReply = false;
  }
}
// ===== A측 도우미 끝 =====

#include <Wire.h>                  // I2C 라이브러리
#include <LiquidCrystal_I2C.h>     // LCD 라이브러리
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);   // 인스턴스 생성

String tStr = "--.-";        // 표시 중인 온도 문자열
String hStr = "--.-";        // 표시 중인 습도 문자열
unsigned long lastRxTime = 0;
bool noDataShown = false;

// LCD 한 행을 16칸으로 채워 출력 (이전 글자 지우기)
void lcdLine(int row, String s) {
  while ((int)s.length() < lcdColumns) s += " ";
  lcd.setCursor(0, row);
  lcd.print(s.substring(0, lcdColumns));
}

// 온습도를 LCD에 표시: 1행 T: 24.5°C, 2행 H: 40.1 %  RSSI
void showTH() {
  lcd.setCursor(0, 0);
  lcd.print("T: " + tStr);
  lcd.print((char)223);              // 도(°) 기호
  lcd.print("C        ");            // 뒤쪽 잔상 지우기
  String row2 = "H: " + hStr + " %";
  String r = String(rxRSSI);
  while ((int)(row2.length() + r.length()) < lcdColumns) row2 += " ";
  lcdLine(1, row2 + r);
}

// 수신 프레임 처리
void processReply(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  waitingReply = false;
  lastRxTime = millis();
  noDataShown = false;
  if (!parseFrame(rx)) return;
  if (frameCmd == "TEMPHUMI") {
    int c = frameVal.indexOf(',');
    tStr = frameVal.substring(0, c);
    hStr = frameVal.substring(c + 1);
  } else if (frameCmd == "TEMP") {
    tStr = frameVal;
  } else if (frameCmd == "HUMI") {
    hStr = frameVal;
  } else if (frameCmd == "ERR") {
    Serial.println("=> 오류: " + frameVal);
    if (frameVal.startsWith("DHT")) lcdLine(1, "DHT ERROR " + frameVal.substring(3));   // DHT / DHTRANGE
    else                            lcdLine(1, "ERR " + frameVal);                       // UNKNOWN 등
    return;
  } else {
    return;
  }
  Serial.println("=> T=" + tStr + " C  H=" + hStr + " %  (LCD 갱신)");
  showTH();
}

void setup() {
  Serial.begin(115200);
  lcd.init();                // lcd 초기화 (Wire.begin 포함: SDA=D2, SCL=D1)
  lcd.backlight();           // 백라이트 켜기
  lcdLine(0, "LoRa T/H Viewer");
  lcdLine(1, "Waiting...");
  loraSetup();
  lastRxTime = millis();
  Serial.println("L05_12 A: 수신 온습도를 LCD에 표시 (TEMPHUMI 입력 시 즉시 요청)");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) sendRequest(makeRequest(cmd));
  }
  String rx = loraReceive();
  if (rx.length() > 0) processReply(rx);
  checkTimeout();

  if (!noDataShown && millis() - lastRxTime > NO_DATA_MS) {   // 무수신 경고
    lcdLine(1, "No data...");
    Serial.println("[주의] " + String(NO_DATA_MS / 1000) + "초 동안 수신 없음");
    noDataShown = true;
  }
}
