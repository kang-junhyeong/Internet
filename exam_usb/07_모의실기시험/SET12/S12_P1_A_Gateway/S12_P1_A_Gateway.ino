/*
 * ==================================================================
 * 코드명   : S12_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET12 문제1 A 보드(관제/메뉴) [예상] (고난도 종합)
 * 구현 기능: 시리얼 메뉴 명령을 프레임으로 바꿔 B(115)로 송신, 응답/푸시를 시리얼 + LCD 에 표시
 *            GET TEMP|HUMI|ALL|STATE → "@GET#TEMP!" 등 → 응답 "@TEMP#24.5!", "@HUMI#40.1!", "@ALL#24.5,40.1!",
 *                                                       "@STATE#RGB=RED,AUTO=10,TOUCH=3!"
 *            SET RGB <OFF|RED|GREEN|BLUE|WHITE> → "@RGB#RED!" → "@ACK#RGB=RED!"
 *            SET PWM r,g,b (0~255)            → "@PWM#255,0,128!" → "@ACK#PWM=255,0,128!"
 *            SET AUTO n (0~600초, 0=끄기)     → "@AUTO#10!" → "@ACK#AUTO=10!"  (B가 n초마다 "@PUSH#t,h!")
 *            푸시(요청 없이 B가 보냄): "@EVT#3,GREEN!"(B 터치), "@PUSH#24.5,40.1!"(자동 보고)
 *            응답 3초 없으면 1회 재전송, 그래도 없으면 "[타임아웃]" + LCD "No reply"
 *            LCD 1행: 마지막 온습도 "T:24.5C H:40.1%", 2행: 마지막 응답/이벤트 "ACK RGB=RED", "EVT#3 GREEN"
 * 장/주차  : 14장 LoRa(13주) + 10장 I2C LCD(11주) + 12·13장 프레임 — 종합
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4(@CMD#VAL!, ACK, 타임아웃 재전송), 과제 13주 GET/값 응답 구조,
 *            04_LoRa_집중대비/08_종합제어/L08_06_FullSystem 구조 참고
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1   (상대 보드: S12_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / LCD SCL-D1, SDA-D2, VCC-VIN, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : 위 구현 기능 참조 (오류 응답 "@ERR#CMD!", "@ERR#VAL!", "@ERR#DHT!")
 * 입력 예시/예상 출력:
 *   [A 모니터 116]                              [B 모니터 115]
 *   > GET ALL                                    [수신] @GET#ALL! (RSSI -40)
 *   [송신] @GET#ALL!                             온도 24.5 C, 습도 40.1 %
 *   [수신] @ALL#24.5,40.1! → 온도 24.5 C, 습도 40.1 %   [송신] @ALL#24.5,40.1!
 *   > SET RGB RED → [송신] @RGB#RED! → [수신] @ACK#RGB=RED! → B 적용 완료: RGB=RED
 *   (B 터치)  [수신] @EVT#1,GREEN! → [이벤트] B 터치 #1 → B RGB GREEN
 *   LCD: "T:24.5C H:40.1%" / "EVT#1 GREEN"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 응답 대기시간, 재전송 횟수, LCD 주소 / [명령 처리]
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
const unsigned long REPLY_TIMEOUT = 3000;  // 응답 대기(ms)
const int MAX_RETRY = 1;                   // 타임아웃 시 재전송 횟수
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

bool waiting = false;        // 응답 대기 중
unsigned long sendTime = 0;
int retryCount = 0;
String lastFrame = "";       // 재전송용 마지막 프레임
float lastT = NAN, lastH = NAN;

// LCD 한 줄 표시 (16칸 공백 채움)
void lcdLine(int row, String s) {
  s += "                ";
  lcd.setCursor(0, row);
  lcd.print(s.substring(0, 16));
}

// LCD 1행: 마지막 온습도 (모르는 값은 --)
void showSensor() {
  String t = isnan(lastT) ? "--" : String(lastT, 1);
  String h = isnan(lastH) ? "--" : String(lastH, 1);
  lcdLine(0, "T:" + t + "C H:" + h + "%");
}

// 메뉴 출력
void printMenu() {
  Serial.println("===== 명령 메뉴 =====");
  Serial.println(" GET TEMP | GET HUMI | GET ALL | GET STATE");
  Serial.println(" SET RGB OFF|RED|GREEN|BLUE|WHITE");
  Serial.println(" SET PWM r,g,b      (각 0~255, 예: SET PWM 255,0,128)");
  Serial.println(" SET AUTO n         (n초마다 B가 온습도 보고, 0=끄기, 최대 600)");
  Serial.println(" HELP");
}

// 프레임 송신 + 응답 대기 시작
void sendRequest(String frame) {
  lastFrame = frame;
  retryCount = 0;
  loraSend(PEER_ADDRESS, frame);
  waiting = true;
  sendTime = millis();
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcdLine(0, "LoRa Control A");
  lcdLine(1, "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  printMenu();
  showSensor();
  lcdLine(1, "Ready");
}

void loop() {
  // 1) B 응답/푸시 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd.length() > 0) processSerial(cmd);
  }

  // 3) 타임아웃 → 재전송 / 실패
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    if (retryCount < MAX_RETRY) {
      retryCount++;
      Serial.println("[재전송 " + String(retryCount) + "] " + lastFrame);
      loraSend(PEER_ADDRESS, lastFrame);
      sendTime = millis();
    } else {
      waiting = false;
      Serial.println("[타임아웃] B 응답 없음 → B 전원/주소/NETWORKID/배선 확인");
      lcdLine(1, "No reply");
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// 시리얼 명령 → 프레임
void processSerial(String cmd) {
  Serial.println("> " + cmd);
  if (cmd == "HELP" || cmd == "?") { printMenu(); return; }
  if (waiting) { Serial.println("이전 명령 응답 대기 중 — 잠시 후 다시"); return; }

  int sp1 = cmd.indexOf(' ');
  String verb = (sp1 < 0) ? cmd : cmd.substring(0, sp1);
  String rest = (sp1 < 0) ? "" : cmd.substring(sp1 + 1);
  rest.trim();

  if (verb == "GET") {
    if (rest == "TEMP" || rest == "HUMI" || rest == "ALL" || rest == "STATE") {
      sendRequest(makeFrame("GET", rest));
      lcdLine(1, "GET " + rest + "...");
    } else {
      Serial.println("사용법: GET TEMP|HUMI|ALL|STATE");
    }
  } else if (verb == "SET") {
    int sp2 = rest.indexOf(' ');
    if (sp2 < 0) { Serial.println("사용법: SET RGB 색 / SET PWM r,g,b / SET AUTO n"); return; }
    String key = rest.substring(0, sp2);
    String val = rest.substring(sp2 + 1);
    val.trim();
    val.replace(" ", "");                    // "255, 0, 128" → "255,0,128"
    if (key == "RGB" || key == "PWM" || key == "AUTO") {
      sendRequest(makeFrame(key, val));       // 값 검사는 B가 하고 ERR#VAL 회신
      lcdLine(1, "SET " + key + "...");
    } else {
      Serial.println("SET 대상: RGB / PWM / AUTO");
    }
  } else {
    Serial.println("알 수 없는 명령 — HELP 입력");
  }
}

// B 프레임 처리 (응답: TEMP/HUMI/ALL/STATE/ACK/ERR, 푸시: EVT/PUSH)
void processRx(String rx) {
  Serial.print("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) { Serial.println(" → 프레임 아님"); return; }

  if (frameCmd == "EVT") {                     // 푸시: B 터치 이벤트 "n,COLOR"
    int c = frameVal.indexOf(',');
    String n = frameVal.substring(0, c);
    String color = frameVal.substring(c + 1);
    Serial.println(" → [이벤트] B 터치 #" + n + " → B RGB " + color);
    lcdLine(1, "EVT#" + n + " " + color);
    return;                                    // 대기 상태에 영향 없음
  }
  if (frameCmd == "PUSH") {                    // 푸시: 자동 보고 "t,h"
    int c = frameVal.indexOf(',');
    lastT = frameVal.substring(0, c).toFloat();
    lastH = frameVal.substring(c + 1).toFloat();
    Serial.println(" → [자동 보고] 온도 " + String(lastT, 1) + " C, 습도 " + String(lastH, 1) + " %");
    showSensor();
    return;
  }

  waiting = false;                             // 여기부터는 요청에 대한 응답
  if (frameCmd == "TEMP") {
    lastT = frameVal.toFloat();
    Serial.println(" → 온도 " + frameVal + " C");
    showSensor();
    lcdLine(1, "TEMP OK");
  } else if (frameCmd == "HUMI") {
    lastH = frameVal.toFloat();
    Serial.println(" → 습도 " + frameVal + " %");
    showSensor();
    lcdLine(1, "HUMI OK");
  } else if (frameCmd == "ALL") {
    int c = frameVal.indexOf(',');
    lastT = frameVal.substring(0, c).toFloat();
    lastH = frameVal.substring(c + 1).toFloat();
    Serial.println(" → 온도 " + String(lastT, 1) + " C, 습도 " + String(lastH, 1) + " %");
    showSensor();
    lcdLine(1, "ALL OK");
  } else if (frameCmd == "STATE") {
    Serial.println(" → B 상태: " + frameVal);
    lcdLine(1, frameVal);
  } else if (frameCmd == "ACK") {
    Serial.println(" → B 적용 완료: " + frameVal);
    lcdLine(1, "ACK " + frameVal);
  } else if (frameCmd == "ERR") {
    Serial.println(" → B 오류: " + frameVal + (frameVal == "VAL" ? " (값 범위/형식 확인)" : ""));
    lcdLine(1, "ERR " + frameVal);
  } else {
    Serial.println(" → 알 수 없는 응답");
  }
}
// ===== [명령 처리 끝] =====
