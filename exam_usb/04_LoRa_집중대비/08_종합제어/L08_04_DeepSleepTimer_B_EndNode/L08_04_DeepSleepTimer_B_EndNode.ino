/*
 * ==================================================================
 * 코드명   : L08_04_DeepSleepTimer_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 15-1 깊은 수면 타이머 깨우기 + 실험 14-3 LoRa 결합)
 * 구현 기능: 깨어나면(setup부터 재시작) DHT22 온습도 + 가변저항(A0) 읽기 → "@DATA#T,H,POT!" LoRa 전송
 *            → 게이트웨이의 "@ACK#DATA!" 응답 대기(없으면 1회 재전송) → SLEEP_SEC 초 깊은 수면
 *            (배터리형 센서노드 시나리오. loop()는 비어 있음)
 * 장/주차  : 15장 수면모드 + 14장 LoRa / 14주·13주
 * 출처     : original_code/CH15/CH15-02_DeepSleepTimerWake_book.txt (ESP.deepSleep, D0↔RST),
 *            original_code/CH14/CH14-05_TxBiDirection_book.txt (sendData, AT 설정, DHT22 D7)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, 가변저항 1, 점퍼선(D0↔RST)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / 가변저항 양끝 3V3·GND, 가운데-A0
 *            ★ D0(GPIO16) ↔ RST 점퍼: 업로드한 "후에" 연결 (연결된 채로는 업로드 실패 가능 → 다시 올릴 때 빼기)
 *            (D0은 깨우기 전용이므로 DHT는 D7 사용)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (이 보드는 입력 없음)
 * 입력 예시: 없음 (전원 인가/깨어남 → 자동 측정·전송)
 * 예상 출력:
 *   [B 모니터]                               [A 모니터]
 *   깨어난 이유: Deep-Sleep Wake
 *   LoRa Ready !!
 *   [송신] @DATA#24.50,40.10,512! (1회째)     [수신] @DATA#24.50,40.10,512! (from 115, RSSI -45)
 *   모듈 +OK (송신 접수)                        수신 #3, 이전 수신 후 31.2초
 *   [수신] @ACK#DATA! → 게이트웨이 확인 완료      온도 24.50 / 습도 40.10 / POT 512
 *   30초 동안 깊은 수면 (잠든 동안 LoRa 수신 불가)  [송신] @ACK#DATA!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 수면 시간, ACK 대기 시간, 재전송 횟수
 * 원본 대비: 교재는 2초마다 5회 읽고 30초 수면 → 여기서는 1회 측정·LoRa 전송 후 바로 수면.
 *            ESP.deepSleep 인수 단위 = 마이크로초(µs) → SLEEP_SEC * 1000000ULL.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const unsigned long SLEEP_SEC = 30;      // 깊은 수면 시간(초). 과제 15주 = 40
const unsigned long ACK_TIMEOUT = 3000;  // 게이트웨이 ACK 대기 시간(ms)
const int MAX_RETRY = 1;                 // ACK가 없을 때 재전송 횟수
const int DHTPin = 13;                   // D7(GPIO13) DHT22 DATA
#define DHTType DHT22                    // DHT22 (DHT11이면 DHT11)
#define POT_PIN A0                       // 가변저항

const char FRAME_START = '@';            // 프레임 시작 문자
const char FRAME_SEP   = '#';            // 명령/값 구분 문자
const char FRAME_END   = '!';            // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include "DHT.h"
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

// [자체] 프레임 만들기: makeFrame("DATA", "24.5,40.1,512") → "@DATA#24.5,40.1,512!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// [자체] 프레임 해석: "@ACK#DATA!" → frameCmd="ACK", frameVal="DATA". 형식이 아니면 false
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

// [자체] 측정값 프레임 만들기 (DHT 실패 시 ERR)
String readSensorFrame() {
  float h = dht.readHumidity();       // 습도 읽기
  float t = dht.readTemperature();    // 온도 읽기
  int pot = analogRead(POT_PIN);      // 0~1023
  String val;
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 값을 읽는데 실패 !");
    val = "ERR,ERR," + String(pot);
  } else {
    val = String(t) + "," + String(h) + "," + String(pot);
  }
  return makeFrame("DATA", val);
}

// [자체] 전송 후 게이트웨이 ACK 확인. ACK 받으면 true
bool sendAndWaitAck(String msg) {
  // 교수님 sendData로 보내고 600ms 동안 모듈 응답을 모음 → "+OK" 면 모듈이 송신 접수
  String resp = sendData("AT+SEND=" + String(PEER_ADDRESS) + "," + String(msg.length()) + "," + msg + "\r\n", 600, false);
  if (resp.indexOf("+OK") >= 0) Serial.println("모듈 +OK (송신 접수)");
  else Serial.println("모듈 +OK 없음 (배선/설정 확인) 응답: " + resp);
  if (resp.indexOf("@ACK#DATA!") >= 0) {          // ACK가 600ms 안에 이미 도착한 경우
    Serial.println("[수신] @ACK#DATA! → 게이트웨이 확인 완료");
    return true;
  }
  unsigned long start = millis();
  while (millis() - start < ACK_TIMEOUT) {        // 나머지는 loraReceive로 기다림
    String rx = loraReceive();
    if (rx.length() > 0 && parseFrame(rx) && frameCmd == "ACK" && frameVal == "DATA") {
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
  Serial.println("깨어난 이유: " + ESP.getResetReason());  // 타이머 깨우기면 "Deep-Sleep Wake"
  // ★ 깊은 수면에서 깨어나면 RAM이 지워지고 setup()부터 다시 시작 → 전역변수 값 유지 안 됨
  loraSetup();
  pinMode(DHTPin, INPUT);
  dht.begin();
  delay(2000);                        // DHT22는 전원 후 약 2초 안정화 필요

  String msg = readSensorFrame();
  for (int i = 0; i <= MAX_RETRY; i++) {           // 첫 전송 + 재전송 MAX_RETRY회
    Serial.println("[송신] " + msg + " (" + String(i + 1) + "회째)");
    if (sendAndWaitAck(msg)) break;
  }

  Serial.println(String(SLEEP_SEC) + "초 동안 깊은 수면 (잠든 동안 LoRa 수신 불가 → A가 보낸 명령은 사라짐)");
  delay(100);                         // 시리얼 출력 완료 대기
  ESP.deepSleep(SLEEP_SEC * 1000000ULL);  // 단위 µs. 시간이 되면 D0가 LOW → RST → 재시작
}

void loop() {
  // 사용하지 않음 (깊은 수면 → 깨어나면 setup부터 다시 실행)
}
