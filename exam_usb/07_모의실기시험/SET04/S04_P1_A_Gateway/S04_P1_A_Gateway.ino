/*
 * ==================================================================
 * 코드명   : S04_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET04 문제 1 (A 보드 = 명령측)  ※ 과제 13주(1) 프레임 → LoRa 변형
 * 구현 기능: A 시리얼에 !CMD@VAL# 프레임 입력 → 형식 검사 → B(402)로 LoRa 전송 → B 회신 해석 출력
 *            형식: '!'로 시작, '#'로 끝, 중간에 '@' 1개 → 아니면 "[형식 오류] !CMD@VAL#" 출력(전송 안 함)
 *            회신: !ACK@CMD# → "[ACK] CMD 실행 완료" / !ERR@코드# → "[ERR] 코드" /
 *                  !STATE@LED=..,RGB=..,SERVO=..# → "[STATE] LED=512 RGB=RED SERVO=90"
 *            3초 안에 회신 없음 → "[타임아웃] ACK 없음"
 * 장/주차  : 14장 LoRa / 13주 + 12·13장 프레임 통신 / 12주
 * 출처     : 자체 작성 — SET04/PROBLEM.md, task/13.png(과제 13주(1) !센서명@값# 프레임), LORA_PROTOCOL.md §3·§4,
 *            교수님 sendData()/AT 설정 순서(교재 실험 14-3)
 * 준비 부품: NodeMCU 1, RYLR896 1   (상대 보드: S04_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 401 / 상대 402 / NETWORKID 6 / 920.9MHz
 * 메시지   : A→B !LED@ON#, !LED@OFF#, !LEDPWM@0~1023#, !RGB@RED|GREEN|BLUE|WHITE|OFF#, !SERVO@0~180#, !GET@STATE#
 *            B→A !ACK@명령#, !ERR@FRAME|CMD|VALUE|RANGE#, !STATE@LED=n,RGB=색,SERVO=각도#
 * 입력 예시/예상 출력:
 *   [A 모니터] > !LED@ON#               [B 모니터] [수신] !LED@ON# (RSSI -40)
 *              [송신] !LED@ON#                     [실행] LED ON (PWM 1023)
 *              [수신] !ACK@LED#                    [송신] !ACK@LED#
 *              [ACK] LED 실행 완료
 *   !LEDPWM@2000# → [ERR] RANGE (범위 초과)     !RGB@PINK# → [ERR] VALUE (모르는 값)
 *   !GET@STATE#   → [STATE] LED=1023 RGB=OFF SERVO=90
 *   LED ON        → [형식 오류] !CMD@VAL# 형식으로 입력 (전송 안 함)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 프레임 문자 3개, ACK_TIMEOUT
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   401     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 402     // 상대 LoRa 주소 (B)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '!'      // 시작 문자 (과제 13주)
#define FRAME_SEP   '@'      // 구분 문자
#define FRAME_END   '#'      // 종료 문자
const unsigned long ACK_TIMEOUT = 3000;    // 회신 대기(ms)
// ===== [수정 구간 끝] =====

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

// 상대에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄에서 데이터만 꺼냄 (길이 필드 사용). +RCV가 아니면 ""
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


String frameCmd = "";            // 프레임에서 꺼낸 명령(센서명)
String frameVal = "";            // 프레임에서 꺼낸 값
bool waiting = false;
unsigned long sendTime = 0;

// 프레임 분석: !CMD@VAL# 이면 frameCmd/frameVal 채우고 true
bool parseFrame(String f) {
  f.trim();
  int len = f.length();
  if (len < 4) return false;
  if (f.charAt(0) != FRAME_START || f.charAt(len - 1) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep > len - 2) return false;          // 명령·값이 비면 오류 ("!@#" 등)
  if (f.indexOf(FRAME_SEP, sep + 1) >= 0) return false; // '@' 2개 이상
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, len - 1);
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[A] 프레임 입력 예: !LED@ON#  !LEDPWM@512#  !RGB@RED#  !SERVO@90#  !GET@STATE#");
}

void loop() {
  // 1) B 회신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 프레임 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      if (!parseFrame(cmd)) {
        Serial.println("[형식 오류] !CMD@VAL# 형식으로 입력 (전송 안 함)");
      } else {
        loraSend(PEER_ADDRESS, cmd);
        waiting = true;
        sendTime = millis();
      }
    }
  }

  // 3) 타임아웃
  if (waiting && millis() - sendTime > ACK_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] ACK 없음");
  }
}

// ===== [시험 수정 구간: 회신 처리] =====
// B 회신 프레임 해석
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  waiting = false;
  if (!parseFrame(rx)) { Serial.println("회신 형식 이상: " + rx); return; }
  if (frameCmd == "ACK") {
    Serial.println("[ACK] " + frameVal + " 실행 완료");
  } else if (frameCmd == "ERR") {
    String why = "";
    if (frameVal == "RANGE") why = " (범위 초과)";
    else if (frameVal == "VALUE") why = " (모르는 값)";
    else if (frameVal == "CMD") why = " (모르는 명령)";
    else if (frameVal == "FRAME") why = " (프레임 형식)";
    Serial.println("[ERR] " + frameVal + why);
  } else if (frameCmd == "STATE") {
    String s = frameVal;
    s.replace(",", " ");
    Serial.println("[STATE] " + s);
  } else {
    Serial.println("알 수 없는 회신: " + rx);
  }
}
// ===== [수정 구간 끝] =====
