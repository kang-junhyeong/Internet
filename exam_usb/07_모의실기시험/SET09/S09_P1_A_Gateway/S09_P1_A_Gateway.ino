/*
 * ==================================================================
 * 코드명   : S09_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET09 문제1 A 보드 [예상]
 * 구현 기능: (A→B) 터치스위치 하강에지(터치 순간) 하드웨어 인터럽트 → 터치 횟수 n 증가 → "@TOUCH#n!" 송신
 *            (B→A) B가 보낸 "@POT#값!"(0~1023) 수신 → 외부 LED(D7) PWM 밝기 = 값, "@RGB#색!" 수신 → 시리얼 출력
 *            시리얼 "RESET" → n=0 으로 하고 "@TOUCH#0!" 송신(B RGB 꺼짐)
 * 장/주차  : 8장 하드웨어 인터럽트(9주) + 7장 PWM(7주) + 14장 LoRa(13주)
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4·§5("LoRa 단독 결합": 터치 D4, 외부 LED D7),
 *            교재 8장 attachInterrupt(FALLING)·IRAM_ATTR, 교재 7장 analogWrite
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1, LED 1 + 220Ω   (상대 보드: S09_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치스위치 S-D4(GPIO2), V-3V3, G-GND (터치=LOW → FALLING)
 *            LED (+)-220Ω-D7(GPIO13), (-)-GND   (D5는 LoRa TX라 LED를 D7로 이동)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : A→B "@TOUCH#3!"  /  B→A "@RGB#BLUE!", "@POT#512!"
 * 입력 예시/예상 출력:
 *   [A 모니터 116]                         [B 모니터 115]
 *   (터치) 터치 #1                          [수신] @TOUCH#1! (RSSI -40)
 *   [송신] @TOUCH#1!                        RGB → RED
 *   [수신] @RGB#RED! → B 색 = RED           [송신] @RGB#RED!
 *                                           (가변저항 돌림) POT 512
 *   [수신] @POT#512! → LED PWM 512 (50%)    [송신] @POT#512!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 터치/LED 핀, 디바운스 시간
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
#define TOUCH_PIN    D4      // 터치스위치 S (GPIO2), 터치=LOW
#define LED_PIN      D7      // PWM LED (GPIO13)
const unsigned long DEBOUNCE_MS = 200;    // 터치 떨림 무시 시간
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

volatile boolean touchFlag = false;       // ISR → loop
volatile unsigned long lastTouchTime = 0; // 디바운스용
int touchCount = 0;                       // 터치 횟수

// 터치 하강에지 ISR: 디바운스 후 플래그만 세움 (Serial/LoRa 송신 금지)
void IRAM_ATTR touchISR() {
  unsigned long now = millis();
  if (now - lastTouchTime > DEBOUNCE_MS) {
    lastTouchTime = now;
    touchFlag = true;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);               // 터치 모듈 출력 (평소 HIGH)
  pinMode(LED_PIN, OUTPUT);
  analogWriteRange(1023);                  // PWM 범위 0~1023 (코어 3.x 기본 255 → 통일)
  analogWrite(LED_PIN, 0);
  delay(200);
  Serial.println();
  loraSetup();
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);   // 터치 순간
  Serial.println("A 준비: 터치 → B RGB 변경 / B 가변저항 → A LED 밝기. 시리얼 RESET = 횟수 0");
}

void loop() {
  // 1) 터치 이벤트 → B로 전송
  if (touchFlag) {
    touchFlag = false;
    touchCount++;
    Serial.println("터치 #" + String(touchCount));
    loraSend(PEER_ADDRESS, makeFrame("TOUCH", String(touchCount)));
  }

  // 2) B에서 온 프레임 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 3) 시리얼 RESET
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("RESET")) {
      touchCount = 0;
      Serial.println("> RESET → 터치 횟수 0");
      loraSend(PEER_ADDRESS, makeFrame("TOUCH", "0"));
    } else if (cmd.length() > 0) {
      Serial.println("명령: RESET");
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// B 프레임: POT → LED PWM, RGB → 색 출력
void processRx(String rx) {
  Serial.print("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) { Serial.println(" → 프레임 아님"); return; }
  if (frameCmd == "POT") {
    int v = constrain(frameVal.toInt(), 0, 1023);
    analogWrite(LED_PIN, v);
    Serial.println(" → LED PWM " + String(v) + " (" + String(v * 100 / 1023) + "%)");
  } else if (frameCmd == "RGB") {
    Serial.println(" → B 색 = " + frameVal);
  } else {
    Serial.println(" → 알 수 없는 명령");
  }
}
// ===== [명령 처리 끝] =====
