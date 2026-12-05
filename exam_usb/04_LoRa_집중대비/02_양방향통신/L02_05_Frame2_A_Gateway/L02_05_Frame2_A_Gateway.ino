/*
 * ==================================================================
 * 코드명   : L02_05_Frame2_A_Gateway
 * 분류     : [자체] 응용 — 과제 13주 프레임 !CMD@VAL# 을 LoRa에 적용 (L02_04의 문자만 바꾼 판)
 * 구현 기능: 프레임 통신 !CMD@VAL# 의 A측
 *            - "!LED@1#" 처럼 프레임을 직접 입력하면 그대로 송신 (잘못된 프레임 시험 가능)
 *            - "LED 1" 처럼 공백으로 입력하면 자동으로 !LED@1# 로 감싸서 송신
 *            - B 응답 프레임을 검사·분해해 출력, !ERR@...# 이면 오류 뜻을 한글로 표시
 *            - 3000ms 안에 응답 없으면 [타임아웃]
 *            짝: L02_05_Frame2_B_EndNode
 * 장/주차  : 14장 LoRa / 13주 (과제 13주 프레임 형식 !LED@ON#, !LEDPWM@512#)
 * 출처     : 자체 제작 (프레임 형식: LORA_PROTOCOL.md §4 "!CMD@VAL# (과제 13주)")
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: !LED@1#  /  LED 0  /  LEDPWM 512  /  DOUBLE 3.5  /  GET COUNT  /  ECHO hi  /  LED@1 (일부러 오류)
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > !LED@1#                              [수신] !LED@1# (RSSI -40)
 *   [송신] !LED@1#                           프레임 OK: 명령=LED, 값=1
 *   [응답] !LED@ON#                        [송신] !LED@ON#        (온보드 LED 켜짐)
 *     명령=LED, 값=ON
 *   > LEDPWM 512                           [수신] !LEDPWM@512# (RSSI -40)
 *   [송신] !LEDPWM@512#                      프레임 OK: 명령=LEDPWM, 값=512
 *   [응답] !LEDPWM@512#                    [송신] !LEDPWM@512#       (LED 중간 밝기)
 *   > LED@1                                [수신] LED@1 (RSSI -40)
 *   [송신] LED@1                             [프레임 오류] 시작/구분/끝 문자 확인
 *   [응답] !ERR@FRAME#                     [송신] !ERR@FRAME#
 *     [B 오류] FRAME — 프레임 형식 오류 (!명령@값# 확인)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, FRAME_START/SEP/END (B와 반드시 같게), RESP_TIMEOUT
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 프레임 '!' '@' '#', 명령 LED/LEDPWM/ECHO/DOUBLE/GET,
 *            응답 !LED@ON|OFF# !LEDPWM@n# !ECHO@v# !RES@x# !COUNT@n# !UPTIME@s# !ERR@FRAME|CMD|VAL|RANGE|NUM#, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '!'     // 프레임 시작 문자 (B와 같게)
#define FRAME_SEP    '@'     // 명령/값 구분 문자
#define FRAME_END    '#'     // 프레임 끝 문자
const unsigned long RESP_TIMEOUT = 3000;   // 응답 대기 시간 (ms)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 모든 LoRa 스케치 동일) =====
#include <SoftwareSerial.h>          // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                     // D6(GPIO12) ← LoRa TXD
#define TxPin 14                     // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);  // LoRa 모듈용 소프트웨어 시리얼 객체
#define DEBUG true                   // true: AT 응답(+OK 등)을 시리얼 모니터에 출력
String rcvString = "";               // LoRa 모듈에서 받은 한 줄
int rxAddress = 0;                   // 마지막으로 받은 메시지의 보낸 쪽 주소
int rxRSSI = 0;                      // 마지막 수신 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;                       // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";              // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);            // LoRa 모듈에 커맨드 전송
  long int time = millis();          // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {    // 수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read();       // 버퍼에서 1바이트 읽어오기
      response += c;                 // 응답 문자열 만들기
    }
  }
  if (debug) {                       // 디버그가 참이면
    Serial.print(response);          // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;                   // 응답 문자열 반환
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

String frameCmd = "";                // 분해된 명령
String frameVal = "";                // 분해된 값
unsigned long sendTime = 0;          // 요청 보낸 시각
bool waiting = false;                // 응답 기다리는 중인지

// 명령과 값으로 프레임 만들기: makeFrame("LED","1") → "!LED@1#"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 검사 + 분해 (B와 같은 규칙). 올바르면 true, frameCmd/frameVal 채움
bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;                    // 최소 "!A@1#"
  if (f.charAt(0) != FRAME_START) return false;        // 시작 문자 확인
  if (f.charAt(last) != FRAME_END) return false;       // 끝 문자 확인
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2) return false;                           // 구분자 없음 / 명령 비어 있음
  if (sep >= last - 1) return false;                   // 값 비어 있음
  if (f.indexOf(FRAME_START, 1) >= 0) return false;    // 시작 문자 중복
  if (f.indexOf(FRAME_END) != last) return false;      // 끝 문자 중복
  if (f.indexOf(FRAME_SEP, sep + 1) >= 0) return false; // 구분자 중복
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

// B가 보낸 오류 코드의 뜻
String errMeaning(String code) {
  if (code == "FRAME") return "프레임 형식 오류 (" + makeFrame("명령", "값") + " 확인)";
  if (code == "CMD")   return "모르는 명령";
  if (code == "VAL")   return "잘못된 값";
  if (code == "RANGE") return "범위 초과 (LEDPWM 0~1023)";
  if (code == "NUM")   return "숫자가 아님";
  return "알 수 없는 오류";
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 116)
  Serial.println("입력: " + makeFrame("LED", "1") + " 또는 LED ON / LEDPWM 512 / DOUBLE 3.5 / GET COUNT / ECHO hi");
}

void loop() {
  // 1) 입력 → 프레임 송신
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      Serial.println("> " + line);
      int sp = line.indexOf(' ');
      String out = line;                                // 기본: 입력 그대로 (오류 프레임 시험용)
      if (line.charAt(0) != FRAME_START && sp > 0) {    // "LED 1" → "!LED@1#"
        String v = line.substring(sp + 1);
        v.trim();
        out = makeFrame(line.substring(0, sp), v);
      }
      sendTime = millis();
      waiting = true;
      loraSend(PEER_ADDRESS, out);
    }
  }

  // 2) 응답 프레임 처리
  String rx = loraReceive();
  if (rx.length() > 0) {
    waiting = false;
    Serial.println("[응답] " + rx);
    if (!parseFrame(rx)) {
      Serial.println("  [응답 형식 오류] 프레임이 아님");
    } else if (frameCmd == "ERR") {
      Serial.println("  [B 오류] " + frameVal + " — " + errMeaning(frameVal));
    } else {
      Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    }
  }

  // 3) 타임아웃
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음");
    waiting = false;
  }
}
