/*
 * ==================================================================
 * 코드명   : S11_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET11 문제1 A 보드(수집기) [예상]
 * 구현 기능: 수면 센서 노드 B(115)가 보내는 "@DHT#t,h!" 수신 → 수신 횟수 N 증가, 마지막 값 저장
 *            LCD 1행 "T:24.5C H:40.1%", 2행 "N:12  Ago:  7s" (마지막 수신 후 경과 초, 1초마다 갱신)
 *            35초(수면 주기 2번+여유) 넘게 수신이 없으면 2행 "N:12 LOST  37s" + 시리얼 경고 1회
 *            시리얼: STAT(횟수·평균·최고 온도), CLR(통계 초기화)
 * 장/주차  : 14장 LoRa(13주) + 10장 I2C LCD(11주) + 15장 수면모드(14주) 결합
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4, 교재 10장 LCD
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1   (상대 보드: S11_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD SCL-D1, SDA-D2, VCC-VIN, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : B→A "@DHT#24.5,40.1!" 또는 "@ERR#DHT!"
 * 입력 예시/예상 출력:
 *   [A 모니터 116]
 *   [수신 #1] 온도 24.5 C, 습도 40.1 % (RSSI -40, 이전 수신 후 0초)
 *   [수신 #2] 온도 24.6 C, 습도 40.0 % (RSSI -41, 이전 수신 후 17초)
 *   > STAT → 수신 2회, 평균 온도 24.55 C, 최고 24.6 C, 센서 오류 0회
 *   [경고] 35초 넘게 센서 노드 수신 없음 (B 전원/D0-RST/배선 확인)
 *   LCD: "T:24.6C H:40.0%" / "N:2   Ago:  5s"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LOST_SEC, LCD 주소
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'
#define FRAME_SEP    '#'
#define FRAME_END    '!'
const unsigned long LOST_SEC = 35;   // 이 시간(초) 넘게 수신 없으면 LOST
#define lcdAddress 0x27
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

int rxCount = 0;             // 정상 수신 횟수 N
int errCount = 0;            // 센서 오류 수신 횟수
float lastT = 0, lastH = 0;  // 마지막 값
float sumT = 0, maxT = -100; // 평균·최고 계산용
unsigned long lastRxTime = 0;    // 마지막 수신 시각(ms)
bool everReceived = false;   // 한 번이라도 받았는지
bool lostWarned = false;     // LOST 경고를 이미 출력했는지
unsigned long lastLcdTime = 0;

// LCD 1행: 마지막 온습도
void showValues() {
  lcd.setCursor(0, 0);
  if (!everReceived) {
    lcd.print("Waiting sensor  ");
    return;
  }
  char buf[24];                 // 넉넉하게 (값이 길어져도 넘치지 않게)
  sprintf(buf, "T:%4.1fC H:%4.1f%% ", lastT, lastH);
  buf[16] = 0;                  // 16칸까지만
  lcd.print(buf);
}

// LCD 2행: 수신 횟수 + 경과 초 (LOST 표시)
void showElapsed() {
  char buf[24];                 // 넉넉하게 (값이 길어져도 넘치지 않게)
  unsigned long sec = everReceived ? (millis() - lastRxTime) / 1000 : 0;
  if (everReceived && sec >= LOST_SEC) sprintf(buf, "N:%-3d LOST %4lus", rxCount, sec);
  else                                 sprintf(buf, "N:%-3d Ago: %4lus", rxCount, sec);
  lcd.setCursor(0, 1);
  buf[16] = 0;                  // 16칸까지만
  lcd.print(buf);
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.print("Sensor Gateway");
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("수면 센서 노드 수신 대기. 명령: STAT / CLR");
  showValues();
  showElapsed();
}

void loop() {
  // 1) B 데이터 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 1초마다 경과 시간 갱신 + LOST 경고
  if (millis() - lastLcdTime >= 1000) {
    lastLcdTime = millis();
    showElapsed();
    if (everReceived && !lostWarned && (millis() - lastRxTime) / 1000 >= LOST_SEC) {
      lostWarned = true;
      Serial.println("[경고] " + String(LOST_SEC) + "초 넘게 센서 노드 수신 없음 (B 전원/D0-RST/배선 확인)");
    }
  }

  // 3) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "STAT") {
      Serial.print("> STAT → 수신 " + String(rxCount) + "회");
      if (rxCount > 0) Serial.print(", 평균 온도 " + String(sumT / rxCount, 2) + " C, 최고 " + String(maxT, 1) + " C");
      Serial.println(", 센서 오류 " + String(errCount) + "회");
    } else if (cmd == "CLR") {
      rxCount = 0; errCount = 0; sumT = 0; maxT = -100;
      Serial.println("> CLR → 통계 초기화");
      showElapsed();
    } else if (cmd.length() > 0) {
      Serial.println("명령: STAT / CLR");
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// "@DHT#t,h!" / "@ERR#DHT!" 처리
void processRx(String rx) {
  if (!parseFrame(rx)) {
    Serial.println("[수신] " + rx + " → 프레임 아님");
    return;
  }
  unsigned long gap = everReceived ? (millis() - lastRxTime) / 1000 : 0;
  lastRxTime = millis();
  everReceived = true;
  lostWarned = false;
  if (frameCmd == "DHT") {
    int comma = frameVal.indexOf(',');
    if (comma < 0) { Serial.println("[수신] " + rx + " → 값 형식 오류"); return; }
    lastT = frameVal.substring(0, comma).toFloat();
    lastH = frameVal.substring(comma + 1).toFloat();
    rxCount++;
    sumT += lastT;
    if (lastT > maxT) maxT = lastT;
    Serial.println("[수신 #" + String(rxCount) + "] 온도 " + String(lastT, 1) + " C, 습도 " + String(lastH, 1) +
                   " % (RSSI " + String(rxRSSI) + ", 이전 수신 후 " + String(gap) + "초)");
    showValues();
  } else if (frameCmd == "ERR") {
    errCount++;
    Serial.println("[수신] 센서 노드 오류: " + frameVal + " (DHT22 배선 확인)");
    lcd.setCursor(0, 0);
    lcd.print("Sensor ERR      ");
  } else {
    Serial.println("[수신] " + rx + " → 알 수 없는 명령");
  }
  showElapsed();
}
// ===== [명령 처리 끝] =====
