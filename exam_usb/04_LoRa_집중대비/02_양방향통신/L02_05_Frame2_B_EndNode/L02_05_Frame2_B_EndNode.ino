/*
 * ==================================================================
 * 코드명   : L02_05_Frame2_B_EndNode
 * 분류     : [자체] 응용 — 과제 13주 프레임 !CMD@VAL# 을 LoRa에 적용 (L02_04의 문자만 바꾼 판)
 * 구현 기능: 프레임 통신 !CMD@VAL# 의 B측 (프레임 검사기)
 *            - 받은 문자열이 !명령@값# 형식인지 검사 (시작/끝 문자, 구분자 1개, 명령·값 비어 있지 않음)
 *            - 형식이 틀리면 !ERR@FRAME# 회신
 *            - 명령 처리:  !LED@1# / !LED@ON#  → 온보드 LED 켜기 → !LED@ON#
 *                          !LED@0# / !LED@OFF# → 끄기            → !LED@OFF#
 *                          !LEDPWM@0~1023#     → LED 밝기        → !LEDPWM@값#   (범위 밖 !ERR@RANGE#)
 *                          !ECHO@문장#         → !ECHO@문장#
 *                          !DOUBLE@3.5#        → !RES@7.00#      (숫자 아니면 !ERR@NUM#)
 *                          !GET@COUNT# / !GET@UPTIME# / !GET@LED# → !COUNT@n# / !UPTIME@초# / !LED@ON#
 *                          그 외 명령           → !ERR@CMD#   (값이 틀리면 !ERR@VAL#)
 *            짝: L02_05_Frame2_A_Gateway
 * 장/주차  : 14장 LoRa / 13주 (과제 13주 프레임 형식, 7장 PWM)
 * 출처     : 자체 제작 (프레임 형식: LORA_PROTOCOL.md §4 "!CMD@VAL# (과제 13주)")
 * 준비 부품: NodeMCU 1, RYLR896 1 (LED는 보드 온보드 LED 사용)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 온보드 LED D4(GPIO2, LOW=켜짐)
 *            ※ 외부 LED로 바꾸려면 LED_PIN D7, LED_ACTIVE_LOW false (D5는 LoRa가 사용)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: (A 보드에서) !LED@1# / !LEDPWM@512# / !GET@COUNT# / !FOO@1# / LED@1
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > !FOO@1#                              [수신] !FOO@1# (RSSI -40)
 *   [송신] !FOO@1#                           프레임 OK: 명령=FOO, 값=1
 *   [응답] !ERR@CMD#                         [명령 오류] 모르는 명령 FOO
 *     [B 오류] CMD — 모르는 명령           [송신] !ERR@CMD#
 *   > GET COUNT                            [수신] !GET@COUNT# (RSSI -40)
 *   [송신] !GET@COUNT#                       프레임 OK: 명령=GET, 값=COUNT
 *   [응답] !COUNT@2#                       [송신] !COUNT@2#
 *     명령=COUNT, 값=2
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, FRAME_START/SEP/END (A와 반드시 같게), LED_PIN
 *            [시험 수정 구간: 명령 처리] → handleCommand() 에 명령 추가
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 프레임 '!' '@' '#', 명령 LED/LEDPWM/ECHO/DOUBLE/GET,
 *            응답 !LED@ON|OFF# !LEDPWM@n# !ECHO@v# !RES@x# !COUNT@n# !UPTIME@s# !ERR@FRAME|CMD|VAL|RANGE|NUM#, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '!'     // 프레임 시작 문자 (A와 같게)
#define FRAME_SEP    '@'     // 명령/값 구분 문자
#define FRAME_END    '#'     // 프레임 끝 문자
#define LED_PIN      LED_BUILTIN   // 온보드 LED (D4)
#define LED_ACTIVE_LOW true        // 온보드 LED는 부논리 (LOW=켜짐)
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
int frameCount = 0;                  // 올바른 프레임 받은 수
bool ledOn = false;                  // LED 상태

// 명령과 값으로 프레임 만들기: makeFrame("LED","ON") → "!LED@ON#"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 검사 + 분해. 올바르면 true, frameCmd/frameVal 채움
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

// 숫자(정수/실수)인지 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  int start = (s.charAt(0) == '+' || s.charAt(0) == '-') ? 1 : 0;
  int digits = 0, dots = 0;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (isDigit(c)) digits++;
    else if (c == '.') dots++;
    else return false;
  }
  return (digits > 0 && dots <= 1);
}

// LED 켜기/끄기 (부논리 고려)
void setLed(bool on) {
  ledOn = on;
  if (LED_ACTIVE_LOW) digitalWrite(LED_PIN, on ? LOW : HIGH);
  else                digitalWrite(LED_PIN, on ? HIGH : LOW);
}

// ===== [시험 수정 구간: 명령 처리] =====
// 명령 실행 후 회신 프레임 반환
String handleCommand(String cmd, String val) {
  cmd.toUpperCase();
  String v = val;
  v.toUpperCase();

  if (cmd == "LED") {
    if (v == "1" || v == "ON")  { setLed(true);  return makeFrame("LED", "ON"); }
    if (v == "0" || v == "OFF") { setLed(false); return makeFrame("LED", "OFF"); }
    return makeFrame("ERR", "VAL");
  }
  if (cmd == "LEDPWM") {                         // 과제 13: !LEDPWM@512#
    if (!isNumber(val) || val.indexOf('.') >= 0) return makeFrame("ERR", "NUM");
    int p = val.toInt();
    if (p < 0 || p > 1023) return makeFrame("ERR", "RANGE");
    analogWrite(LED_PIN, LED_ACTIVE_LOW ? 1023 - p : p);   // 부논리면 반대로
    ledOn = (p > 0);
    return makeFrame("LEDPWM", String(p));
  }
  if (cmd == "ECHO") {
    return makeFrame("ECHO", val);
  }
  if (cmd == "DOUBLE") {
    if (!isNumber(val)) return makeFrame("ERR", "NUM");
    return makeFrame("RES", String(val.toFloat() * 2, 2));
  }
  if (cmd == "GET") {
    if (v == "COUNT")  return makeFrame("COUNT", String(frameCount));
    if (v == "UPTIME") return makeFrame("UPTIME", String(millis() / 1000));
    if (v == "LED")    return makeFrame("LED", ledOn ? "ON" : "OFF");
    return makeFrame("ERR", "VAL");
  }
  Serial.println("  [명령 오류] 모르는 명령 " + cmd);
  return makeFrame("ERR", "CMD");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  pinMode(LED_PIN, OUTPUT);
  analogWriteRange(1023);            // ESP8266 코어 3.x 기본 255 → 1023으로
  setLed(false);
  loraSetup();                       // LoRa 설정 (주소 115)
  Serial.println("B(115) 프레임 대기 중... 형식 " + makeFrame("명령", "값"));
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");

  String reply;
  if (!parseFrame(rx)) {
    Serial.println("  [프레임 오류] 시작/구분/끝 문자 확인");
    reply = makeFrame("ERR", "FRAME");
  } else {
    frameCount++;
    Serial.println("  프레임 OK: 명령=" + frameCmd + ", 값=" + frameVal);
    reply = handleCommand(frameCmd, frameVal);
  }
  loraSend(PEER_ADDRESS, reply);
}
