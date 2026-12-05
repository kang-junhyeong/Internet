/*
 * ==================================================================
 * 코드명   : L08_07_Task14Int_A_Gateway
 * 분류     : [자체] 보충/응용 (과제 14주(1) 게이트웨이 — 터치 입력을 attachInterrupt FALLING으로 변형)
 * 구현 기능: 터치스위치 HIGH→LOW(터치 순간)마다 하드웨어 인터럽트로 숫자 1 증가 → loop에서
 *            엔드노드(1183)로 숫자 문자열 전송(예 "3"). 엔드노드가 "reset"을 보내면 카운트 0.
 *            (선택) USE_SLEEP true: IDLE_SEC 동안 터치가 없으면 SLEEP_SEC 초 깊은 수면(과제 15주식 타이머 깨우기),
 *            잠들기 전 카운트를 RTC 메모리에 저장 → 깨어나면 복원
 * 장/주차  : 14장 LoRa + 8장 인터럽트 (+15장 수면) / 과제 14주(1)
 * 출처     : survey/TASKS.md 14.png(과제 14주), 15.png(과제 15주),
 *            original_code/CH08/CH08-06_TouchRGB_book.txt (attachInterrupt FALLING, IRAM_ATTR),
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt (sendData, AT 설정)
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1, (수면 사용 시) 점퍼선 D0↔RST
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치 S-D4(GPIO2), V-3V3, GND-GND (터치 없으면 HIGH, 터치하면 LOW)
 *            USE_SLEEP true일 때만: D0(GPIO16) ↔ RST (업로드 후 연결, 다시 올릴 때 빼기)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: D4 터치 (반복) / 엔드노드 시리얼에서 reset
 * 예상 출력:
 *   [A(게이트웨이 1184) 모니터]            [B(엔드노드 1183) 모니터]
 *   LoRa Ready !!                          LoRa Ready !!
 *   [터치] 카운트 1                         [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB RED
 *   [송신] 1
 *   [터치] 카운트 2                         [수신] 2 (from 1184, RSSI -40) → LCD 2, RGB GREEN
 *   [송신] 2
 *   [수신] reset (from 1183) → 카운트 0      > reset → LCD 0, RGB 꺼짐 / [송신] reset
 *   (USE_SLEEP) 60초 동안 터치 없음 → 40초 깊은 수면 (카운트 2 저장)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(전화번호), NETWORK_ID(6/7/8), 수면 사용 여부·시간
 * 원본 대비: 과제는 폴링/인터럽트 지정 없음 → 인터럽트 FALLING 사용(ISR은 카운트+플래그만, LoRa 송신은 loop).
 *            RTC 메모리(ESP.rtcUserMemoryWrite/Read)는 교재에 없는 기능(깊은 수면 후에도 값 유지용).
 *            ★ 잠든 동안 게이트웨이는 "reset" 수신도, 터치 감지도 못 함.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 게이트웨이 주소 (과제: 전화번호+1)
#define PEER_ADDRESS 1183    // 엔드노드 주소 (과제: 전화번호 끝 4자리)
#define NETWORK_ID   6       // 과제 "6,7,8" 중 분반 값 — 두 보드 동일

const int touchSensorPin = D4;           // 터치스위치 (GPIO2)
const unsigned long DEBOUNCE_MS = 200;   // 중복 인터럽트 무시 시간

#define USE_SLEEP false                  // true: 무입력 시 깊은 수면 사용 (D0↔RST 필요)
const unsigned long IDLE_SEC  = 60;      // 이 시간(초) 동안 터치 없으면 수면
const unsigned long SLEEP_SEC = 40;      // 수면 시간(초) (과제 15주 = 40초)
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
extern "C" {
#include "user_interface.h"  // rst_info(깨어난 이유) 정의
}
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

volatile int touchInputNum = 0;          // 터치 횟수 (ISR에서 증가)
volatile boolean touchFlag = false;      // 터치 발생 표시
volatile unsigned long lastTouchTime = 0;
unsigned long lastActivity = 0;          // 마지막 터치/수신 시각 (수면 판단용)
const uint32_t RTC_MAGIC = 0x14C0FFEE;   // RTC 메모리 값이 유효한지 확인하는 표식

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

// 터치 하드웨어 ISR (FALLING = 터치 순간). Serial/LoRa/delay 금지 → 카운트와 플래그만
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastTouchTime < DEBOUNCE_MS) return;
  lastTouchTime = now;
  touchInputNum++;
  touchFlag = true;
}

// [자체] RTC 메모리에 카운트 저장 (깊은 수면 중에도 RTC 메모리는 유지됨, 교재에 없는 기능)
void saveCountRTC(int count) {
  uint32_t data[2] = { RTC_MAGIC, (uint32_t)count };
  ESP.rtcUserMemoryWrite(0, data, sizeof(data));
}

// [자체] 깊은 수면에서 깨어났고 표식이 맞으면 카운트 복원
void restoreCountRTC() {
  uint32_t data[2] = { 0, 0 };
  ESP.rtcUserMemoryRead(0, data, sizeof(data));
  if (ESP.getResetInfoPtr()->reason == REASON_DEEP_SLEEP_AWAKE && data[0] == RTC_MAGIC) {
    touchInputNum = (int)data[1];
    Serial.println("깊은 수면에서 깨어남 → 카운트 " + String(touchInputNum) + " 복원");
  } else {
    touchInputNum = 0;       // 전원 인가/일반 리셋이면 0부터
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  restoreCountRTC();
  loraSetup();

  pinMode(touchSensorPin, INPUT);
  // D4 핀, ISR 지정, 하강 에지(HIGH→LOW, 터치 순간)에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);
  lastActivity = millis();
  Serial.println("게이트웨이 준비: 터치할 때마다 숫자를 엔드노드(" + String(PEER_ADDRESS) + ")로 전송");
}

void loop() {
  // 1) 터치 인터럽트 발생 → loop에서 LoRa 송신
  if (touchFlag) {
    touchFlag = false;
    int count = touchInputNum;
    Serial.println("[터치] 카운트 " + String(count));
    loraSend(PEER_ADDRESS, String(count));
    lastActivity = millis();
  }

  // 2) 엔드노드에서 "reset" 수신 → 카운트 초기화
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx == "reset") {
      noInterrupts();
      touchInputNum = 0;
      interrupts();
      Serial.println("터치 입력 초기화 → 카운트 0");
    }
    lastActivity = millis();
  }

  // 3) (선택) 무입력 시 깊은 수면
  if (USE_SLEEP && millis() - lastActivity > IDLE_SEC * 1000UL) {
    Serial.println(String(IDLE_SEC) + "초 동안 터치 없음 → " + String(SLEEP_SEC) + "초 깊은 수면 (카운트 " +
                   String(touchInputNum) + " 저장, 잠든 동안 reset 수신·터치 감지 불가)");
    saveCountRTC(touchInputNum);
    delay(100);
    ESP.deepSleep(SLEEP_SEC * 1000000ULL);   // 단위 µs, D0↔RST 연결 필요
  }
}
