/*
 * ==================================================================
 * 코드명   : L08_03_CmdRouter_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 12·13장 프레임 명령 + 실험 14-3 게이트웨이 구조) — "종합 제어"
 * 구현 기능: 시리얼에 "명령 값" 을 입력하면 프레임 "@명령#값!" 으로 바꿔 엔드노드(115)에 전송,
 *            응답을 해석해 출력 (3초 응답 없으면 [타임아웃] 후 1회 재전송)
 *            GET TEMP|HUMI|POT / LED 0|1 / RGB r,g,b / PWM 0~1023 / SERVO 0~180 / STATUS
 * 장/주차  : 12·13장 시리얼 프레임 + 14장 LoRa / 13주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (시리얼 입력 → AT+SEND),
 *            LORA_PROTOCOL.md §4 프레임 규칙
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: GET TEMP / LED 1 / RGB 255,0,0 / PWM 512 / SERVO 90 / STATUS / @GET#POT! (프레임 직접)
 * 예상 출력:
 *   [A 모니터]                                  [B 모니터]
 *   > GET TEMP
 *   [송신] @GET#TEMP!                            [수신] @GET#TEMP! (RSSI -40)
 *   [수신] @TEMP#24.50!  → 온도 24.50 °C          [송신] @TEMP#24.50!
 *   > RGB 255,0,0
 *   [송신] @RGB#255,0,0!                         RGB → 255,0,0
 *   [수신] @ACK#RGB=255,0,0!  → 실행 확인          [송신] @ACK#RGB=255,0,0!
 *   > SERVO 200
 *   [수신] @ERR#RANGE!  → 오류: 값 범위           [송신] @ERR#RANGE!
 *   > STATUS
 *   [송신] @STATUS#0!
 *   [수신] @STATUS#T=24.50,H=40.10,POT=512,LED=1,RGB=255/0/0,PWM=512,SV=90!
 *     T=24.50 / H=40.10 / POT=512 / LED=1 / RGB=255/0/0 / PWM=512 / SV=90
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 응답 타임아웃
 * 원본 대비: 신규. "명령 값" → "@명령#값!" 자동 변환 (값이 없으면 0)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long REPLY_TIMEOUT = 3000;   // 응답 대기(ms)

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

String frameCmd = "";
String frameVal = "";
String pendingFrame = "";        // 응답 기다리는 프레임
unsigned long pendingTime = 0;
boolean retried = false;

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

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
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

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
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

// 메뉴 출력
void printMenu() {
  Serial.println("===== 종합 제어 명령 =====");
  Serial.println(" GET TEMP | GET HUMI | GET POT   : 센서값 요청");
  Serial.println(" LED 1 | LED 0                   : LED 켜기/끄기");
  Serial.println(" RGB r,g,b  (예 RGB 255,0,0)     : RGB 색 (0~255)");
  Serial.println(" PWM n      (0~1023)             : LED 밝기");
  Serial.println(" SERVO n    (0~180)              : 서보 각도");
  Serial.println(" STATUS                          : 전체 상태 요약");
  Serial.println(" MENU                            : 이 메뉴");
}

// 입력 한 줄 → 프레임: "LED 1" → "@LED#1!", "STATUS" → "@STATUS#0!", "@..." 는 그대로
String lineToFrame(String line) {
  if (line.startsWith(String(FRAME_START))) return line;
  int sp = line.indexOf(' ');
  String cmd = (sp < 0) ? line : line.substring(0, sp);
  String val = (sp < 0) ? "0" : line.substring(sp + 1);
  val.trim();
  val.replace(" ", "");                          // "255, 0, 0" → "255,0,0"
  return makeFrame(cmd, val);
}

// 응답 해석 출력
void showReply() {
  if (frameCmd == "TEMP")        Serial.println("  → 온도 " + frameVal + " °C");
  else if (frameCmd == "HUMI")   Serial.println("  → 습도 " + frameVal + " %");
  else if (frameCmd == "POT")    Serial.println("  → 가변저항 " + frameVal + " (0~1023)");
  else if (frameCmd == "ACK")    Serial.println("  → 실행 확인 (" + frameVal + ")");
  else if (frameCmd == "ERR")    Serial.println("  → 오류: " + frameVal + " (RANGE=값 범위, CMD=모르는 명령, DHT=센서 실패)");
  else if (frameCmd == "STATUS") {
    String s = frameVal;
    s.replace(",", " / ");                       // 항목을 보기 좋게
    Serial.println("    " + s);
  }
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  printMenu();
}

void loop() {
  // 1) 시리얼 명령 → 프레임 전송
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    line.toUpperCase();
    if (line == "MENU" || line == "HELP") printMenu();
    else if (line.length() > 0) {
      Serial.println("> " + line);
      pendingFrame = lineToFrame(line);
      loraSend(PEER_ADDRESS, pendingFrame);
      pendingTime = millis();
      retried = false;
    }
  }

  // 2) 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    if (parseFrame(rx)) showReply();
    pendingFrame = "";                           // 어떤 응답이든 오면 대기 종료
  }

  // 3) 타임아웃 → 1회 재전송
  if (pendingFrame.length() > 0 && millis() - pendingTime > REPLY_TIMEOUT) {
    if (!retried) {
      Serial.println("[타임아웃] 재전송");
      loraSend(PEER_ADDRESS, pendingFrame);
      pendingTime = millis();
      retried = true;
    } else {
      Serial.println("[타임아웃] 응답 없음: " + pendingFrame);
      pendingFrame = "";
    }
  }
}
