/*
 * ==================================================================
 * 코드명   : L05_14_ThresholdLocal_A_Gateway
 * 분류     : [자체] LoRa 수신 온도를 A의 기준온도와 비교해 A 자신의 LED 제어
 * 구현 기능: 게이트웨이(116). B가 보내는 "@TEMP#28.4!" 를 받아 기준온도(threshold)와 비교
 *              온도 > 기준 → A의 LED ON + "[경보]" 출력,  이하 → LED OFF
 *            모니터 입력: "TH 28" → A의 기준온도 변경(B로 보내지 않음), "TH" → 현재 기준 출력, TEMP → B에 즉시 요청
 *            NO_DATA_MS 동안 수신 없으면 경고 출력
 * 장/주차  : 14장 LoRa / 14주
 * 출처     : 자체 제작 (근거: CH14-06_RxBiDirection_book.txt, LORA_PROTOCOL.md §4)
 * 준비 부품: NodeMCU 1, RYLR896 1, (선택) 외부 LED+220Ω (짝: L05_14_ThresholdLocal_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LED: 온보드 D4(LOW=켜짐) 기본 / 외부 LED 쓰면 D7-LED-220Ω-GND, LED_PIN D7, LED_ON_LEVEL HIGH
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: TH 28   /   TH   /   TEMP
 * 예상 출력: [수신] @TEMP#28.4! (RSSI -40)
 *            => 온도 28.4 C > 기준 28.0 C  [경보] LED ON
 *            [수신] @TEMP#27.6! (RSSI -41)
 *            => 온도 27.6 C <= 기준 28.0 C  LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 기준온도 초기값, LED 핀/논리
 * 원본 대비: 자체 제작
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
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
const int MAX_RETRY = 0;     // B가 주기적으로 보내므로 재전송 안 함
float threshold = 28.0;      // 기준온도(°C) 초기값 — "TH 값"으로 변경
#define LED_PIN      LED_BUILTIN  // 온보드 LED (D4). 외부 LED면 D7
#define LED_ON_LEVEL LOW          // 온보드=LOW, 외부 LED=HIGH
const unsigned long NO_DATA_MS = 10000;   // 무수신 경고 시간(ms)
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

unsigned long lastRxTime = 0;
bool noDataShown = false;
float lastTemp = NAN;        // 마지막 수신 온도

// 마지막 온도와 기준 비교 → LED
void applyThreshold() {
  if (isnan(lastTemp)) return;
  if (lastTemp > threshold) {
    digitalWrite(LED_PIN, LED_ON_LEVEL);
    Serial.println("=> 온도 " + String(lastTemp, 1) + " C > 기준 " + String(threshold, 1) + " C  [경보] LED ON");
  } else {
    digitalWrite(LED_PIN, !LED_ON_LEVEL);
    Serial.println("=> 온도 " + String(lastTemp, 1) + " C <= 기준 " + String(threshold, 1) + " C  LED OFF");
  }
}

// 수신 프레임 처리
void processReply(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  waitingReply = false;
  lastRxTime = millis();
  noDataShown = false;
  if (!parseFrame(rx)) return;
  if (frameCmd == "TEMP") {
    lastTemp = frameVal.toFloat();
    applyThreshold();
  } else if (frameCmd == "ERR") {
    Serial.println("=> 오류: " + frameVal + " (B의 DHT 확인) — LED 상태 유지");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON_LEVEL);
  loraSetup();
  lastRxTime = millis();
  Serial.println("L05_14 A: 기준온도 " + String(threshold, 1) + " C (TH 값 / TH / TEMP)");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    String up = cmd;
    up.toUpperCase();
    if (up.startsWith("TH ")) {
      String v = up.substring(3);
      v.trim();
      if (v.length() > 0 && (isDigit(v.charAt(0)) || v.charAt(0) == '-')) {
        threshold = v.toFloat();
        Serial.println("기준온도 변경: " + String(threshold, 1) + " C");
        applyThreshold();                     // 바뀐 기준으로 즉시 다시 판단
      } else {
        Serial.println("숫자를 입력하세요 (예: TH 28)");
      }
    } else if (up == "TH") {
      Serial.println("현재 기준온도: " + String(threshold, 1) + " C");
    } else if (cmd.length() > 0) {
      sendRequest(makeRequest(cmd));
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) processReply(rx);
  checkTimeout();

  if (!noDataShown && millis() - lastRxTime > NO_DATA_MS) {
    Serial.println("[주의] " + String(NO_DATA_MS / 1000) + "초 동안 B 데이터 없음");
    noDataShown = true;
  }
}
