/*
 * ==================================================================
 * 코드명   : L08_05_DeepSleepExtWake_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 15-2 깊은 수면 외부 깨우기 + 실험 14-3 LoRa 결합)
 * 구현 기능: 터치스위치(→RST)로 깨어나면 DHT22를 1회 읽어 "@WAKE#T,H,이유!" 를 LoRa로 1회 보고
 *            → 게이트웨이 "@ACK#WAKE!" 대기(없으면 1회 재전송) → ESP.deepSleep(0) 무기한 수면
 * 장/주차  : 15장 수면모드 + 14장 LoRa / 14주·13주
 * 출처     : original_code/CH15/CH15-03_DeepSleepExternalWake_book.txt (deepSleep(0), 터치 S→RST),
 *            original_code/CH14/CH14-05_TxBiDirection_book.txt (sendData, AT 설정, DHT22 D7)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, 터치스위치(IM120710023) 1
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND
 *            터치스위치 S-RST, V-3V3, GND-GND (교재 그림 15.6) / D0↔RST 연결하지 않음
 *            터치하면 RST=LOW(리셋 유지), 손을 떼는 순간(RST 상승 에지) 깨어나 setup부터 실행
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (이 보드는 입력 없음)
 * 입력 예시: 터치스위치를 터치했다가 뗀다
 * 예상 출력:
 *   [B 모니터]                                [A 모니터]
 *   깨어난 이유: Deep-Sleep Wake (코드 5 → DS)
 *   LoRa Ready !!
 *   [송신] @WAKE#24.50,40.10,DS! (1회째)       [수신] @WAKE#24.50,40.10,DS! (from 115, RSSI -44)
 *   모듈 +OK (송신 접수)                         보고 #2, 이전 보고 후 75.4초
 *   [수신] @ACK#WAKE! → 게이트웨이 확인 완료       온도 24.50 / 습도 40.10 / 깨어난 이유 DS
 *   RST 핀이 LOW일 때까지 무기한 수면모드로 ...     [송신] @ACK#WAKE!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, ACK 대기 시간, 재전송 횟수
 * 원본 대비: 교재는 시리얼 출력만 → 여기서는 LoRa로 1회 보고 후 ESP.deepSleep(0).
 *            깨어난 이유: ESP.getResetInfoPtr()->reason (교재에 없음) 5=DS(Deep-Sleep Wake), 6=EXT(외부 리셋), 0=PWR(전원)
 *            ★ survey 주의: 깊은 수면 중 RST로 깨워도 5(Deep-Sleep Wake)로 나올 수 있음 → 이유 코드는 참고용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const unsigned long ACK_TIMEOUT = 3000;  // 게이트웨이 ACK 대기 시간(ms)
const int MAX_RETRY = 1;                 // ACK가 없을 때 재전송 횟수
const int DHTPin = 13;                   // D7(GPIO13) DHT22 DATA
#define DHTType DHT22                    // DHT22 (DHT11이면 DHT11)

const char FRAME_START = '@';            // 프레임 시작 문자
const char FRAME_SEP   = '#';            // 명령/값 구분 문자
const char FRAME_END   = '!';            // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include "DHT.h"
extern "C" {
#include "user_interface.h"  // rst_info 구조체(깨어난 이유) 정의 — ESP SDK 헤더
}
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

DHT dht(DHTPin, DHTType);    // DHT 객체 생성
String frameCmd = "";        // parseFrame 결과: 명령
String frameVal = "";        // parseFrame 결과: 값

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
  delay(300);   // 전송 완료 대기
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

// [자체] 프레임 만들기: makeFrame("WAKE", "24.5,40.1,DS") → "@WAKE#24.5,40.1,DS!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// [자체] 프레임 해석: "@ACK#WAKE!" → frameCmd="ACK", frameVal="WAKE". 형식이 아니면 false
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

// [자체] 깨어난 이유를 짧은 문자로 (교재에 없는 함수 사용)
String wakeReason() {
  int r = ESP.getResetInfoPtr()->reason;   // rst_info 구조체의 reason
  Serial.println("깨어난 이유: " + ESP.getResetReason() + " (코드 " + String(r) + ")");
  if (r == 5) return "DS";                 // REASON_DEEP_SLEEP_AWAKE
  if (r == 6) return "EXT";                // REASON_EXT_SYS_RST (RST 핀)
  if (r == 0) return "PWR";                // REASON_DEFAULT_RST (전원 인가)
  return "R" + String(r);                  // 그 밖의 이유
}

// [자체] 전송 후 게이트웨이 ACK 확인. ACK 받으면 true
bool sendAndWaitAck(String msg) {
  // 교수님 sendData로 보내고 600ms 동안 모듈 응답을 모음 → "+OK" 면 모듈이 송신 접수
  String resp = sendData("AT+SEND=" + String(PEER_ADDRESS) + "," + String(msg.length()) + "," + msg + "\r\n", 600, false);
  if (resp.indexOf("+OK") >= 0) Serial.println("모듈 +OK (송신 접수)");
  else Serial.println("모듈 +OK 없음 (배선/설정 확인) 응답: " + resp);
  if (resp.indexOf("@ACK#WAKE!") >= 0) {          // ACK가 600ms 안에 이미 도착한 경우
    Serial.println("[수신] @ACK#WAKE! → 게이트웨이 확인 완료");
    return true;
  }
  unsigned long start = millis();
  while (millis() - start < ACK_TIMEOUT) {
    String rx = loraReceive();
    if (rx.length() > 0 && parseFrame(rx) && frameCmd == "ACK" && frameVal == "WAKE") {
      Serial.println("[수신] " + rx + " → 게이트웨이 확인 완료 (RSSI " + String(rxRSSI) + ")");
      return true;
    }
    delay(10);
  }
  Serial.println("[타임아웃] ACK 없음");
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  String reason = wakeReason();
  loraSetup();
  pinMode(DHTPin, INPUT);
  dht.begin();
  delay(2000);                        // DHT22 안정화

  float h = dht.readHumidity();       // 습도 읽기
  float t = dht.readTemperature();    // 온도 읽기
  String val;
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 값을 읽는데 실패 !");
    val = "ERR,ERR," + reason;
  } else {
    Serial.println("Humidity: " + String(h) + " %  Temperature: " + String(t) + " *C");
    val = String(t) + "," + String(h) + "," + reason;
  }
  String msg = makeFrame("WAKE", val);
  for (int i = 0; i <= MAX_RETRY; i++) {           // 첫 전송 + 재전송 MAX_RETRY회
    Serial.println("[송신] " + msg + " (" + String(i + 1) + "회째)");
    if (sendAndWaitAck(msg)) break;
  }

  Serial.println("RST 핀이 LOW일 때까지 무기한 수면모드로 들어 갑니다. (터치했다 떼면 깨어남)");
  delay(100);
  ESP.deepSleep(0);                   // 0 = 무기한 수면 (외부 깨우기 전용)
}

void loop() {
  // 사용하지 않음 (깨어나면 setup부터 다시 실행)
}
