/*
 * ==================================================================
 * 코드명   : S11_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET11 문제1 B 보드(수면 센서 노드) [예상]
 * 구현 기능: 깨어날 때마다(리셋으로 setup 부터 실행) LoRa 설정 → DHT22 측정(실패 시 최대 3회 재시도)
 *            → "@DHT#온도,습도!" (실패면 "@ERR#DHT!") 를 A(116)로 송신 → 15초 깊은 절전(ESP.deepSleep)
 *            타이머 깨우기: D0(GPIO16) ↔ RST 연결 (업로드 후 연결!)
 * 장/주차  : 15장 수면모드(14주) + 6장 DHT22 + 14장 LoRa(13주)
 * 출처     : 교재 15장 ESP.deepSleep(µs) + D0↔RST 타이머 깨우기, 과제 15주(1)(task/15.png) 구조,
 *            교재 실험 14-3 엔드노드(DHT22 D7) — LORA_PROTOCOL.md §3·§5, L08_04_DeepSleepTimer_B_EndNode 참고
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, 점퍼선(D0-RST)   (상대 보드: S11_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 DATA-D7(GPIO13), VCC-3V3, GND-GND
 *            ★ D0(GPIO16) ─ RST 점퍼 (업로드할 때는 빼고, 업로드 끝난 뒤 연결)
 * 시리얼   : 115200 bps (깨어날 때마다 부팅 메시지 + 측정값 출력, 입력 없음)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : B→A "@DHT#24.5,40.1!" 또는 "@ERR#DHT!"  (데이터에 콤마 → A는 길이 기반 loraReceive 필수)
 * 입력 예시/예상 출력:
 *   [B 모니터 115] (15초마다 반복)
 *   ===== 깨어남 (리셋 원인: Deep-Sleep Wake) =====
 *   +OK ... LoRa Ready !!
 *   측정: 온도 24.5 C, 습도 40.1 %
 *   [송신] @DHT#24.5,40.1!
 *   15초 깊은 절전 시작 (D0-RST 연결 필요)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 수면 시간(SLEEP_SEC), DHT 핀/종류
 * 원본 대비: 해당 없음(자체 작성). 깊은 절전 중에도 LoRa 모듈은 3V3 로 켜져 있음(수신 불가 — B는 명령을 받을 수 없음).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'
#define FRAME_SEP    '#'
#define FRAME_END    '!'
#define SLEEP_SEC    15      // 깊은 절전 시간(초)
#define DHTPin  D7           // DHT22 DATA (GPIO13)
#define DHTType DHT22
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

#include "DHT.h"
DHT dht(DHTPin, DHTType);    // DHT 객체 생성

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println("===== 깨어남 (리셋 원인: " + ESP.getResetReason() + ") =====");
  dht.begin();
  loraSetup();               // 깨어날 때마다 다시 설정 (약 1.8초)

  // DHT22 측정 — 실패하면 2.1초 간격으로 최대 3회
  float t = NAN, h = NAN;
  for (int i = 0; i < 3; i++) {
    h = dht.readHumidity();
    t = dht.readTemperature();
    if (!isnan(t) && !isnan(h)) break;
    Serial.println("DHT22 읽기 실패 → 재시도 " + String(i + 1));
    delay(2100);
  }

  // ===== [시험 수정 구간: 송신 내용] =====
  if (isnan(t) || isnan(h)) {
    loraSend(PEER_ADDRESS, makeFrame("ERR", "DHT"));
  } else {
    Serial.println("측정: 온도 " + String(t, 1) + " C, 습도 " + String(h, 1) + " %");
    loraSend(PEER_ADDRESS, makeFrame("DHT", String(t, 1) + "," + String(h, 1)));
  }
  // ===== [송신 내용 끝] =====

  delay(500);                // 무선 송신이 끝날 때까지 여유
  Serial.println(String(SLEEP_SEC) + "초 깊은 절전 시작 (D0-RST 연결 필요)");
  Serial.flush();
  ESP.deepSleep(SLEEP_SEC * 1000000ULL);   // 단위 µs. 시간이 되면 D0 → RST → setup 부터 다시
}

void loop() {
  // 깊은 절전에서 깨어나면 setup 부터 다시 실행되므로 loop 는 쓰지 않음
}
