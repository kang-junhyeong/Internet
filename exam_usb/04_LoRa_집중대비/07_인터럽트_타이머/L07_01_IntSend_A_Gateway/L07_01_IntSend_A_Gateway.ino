/*
 * ==================================================================
 * 코드명   : L07_01_IntSend_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 8-4 attachInterrupt + 실험 14-3 LoRa 구조 결합)
 * 구현 기능: D4 터치/버튼/PIR 하드웨어 인터럽트 → ISR은 카운트+플래그만 → loop에서
 *            "@INT#카운트!" 를 LoRa로 엔드노드(115)에 전송 (ISR 안에서 LoRa 송신 금지)
 *            인터럽트 모드(FALLING/RISING/CHANGE)는 [시험 수정 구간]에서 선택
 * 장/주차  : 8장 하드웨어 인터럽트 + 14장 LoRa / 9주·13주
 * 출처     : original_code/CH08/CH08-06_TouchRGB_book.txt (attachInterrupt, IRAM_ATTR, volatile),
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt (sendData, AT 설정 순서)
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 또는 푸시버튼 또는 PIR 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치 S-D4(GPIO2), V-3V3, GND-GND  (터치 없으면 HIGH, 터치하면 LOW → FALLING)
 *            PIR 사용 시 OUT-D4 → 움직임 시 HIGH → RISING 선택
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (보드) D4 터치  /  (시리얼) reset → 카운트 0
 * 예상 출력:
 *   [A 모니터]                         [B 모니터]
 *   LoRa Ready !!                       LoRa Ready !!
 *   인터럽트 모드: FALLING
 *   [인터럽트] 1회 발생                  [수신] @INT#1! (from 116, RSSI -42)
 *   [송신] @INT#1!                       인터럽트 카운트 = 1 → LED ON
 *   [인터럽트] 2회 발생                  [수신] @INT#2! (from 116, RSSI -41)
 *   [송신] @INT#2!                       인터럽트 카운트 = 2 → LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 인터럽트 핀/모드, 디바운스 시간
 * 원본 대비: 교재 ISR은 Serial 출력(실험 8-2) → 여기서는 ISR에서 Serial/LoRa/delay 금지, 플래그만 세팅.
 *            LoRa 수신 파싱은 LORA_PROTOCOL §3 loraReceive()(길이 필드 사용) 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

#define INT_PIN      D4      // 인터럽트 입력 핀 (터치/버튼/PIR). D4=GPIO2
#define INT_MODE     FALLING // FALLING(터치 순간) / RISING(PIR 감지, 터치 뗄 때) / CHANGE(둘 다)
const unsigned long DEBOUNCE_MS = 200;   // 이 시간 안의 중복 인터럽트는 무시 (버튼 채터링 방지)

const char FRAME_START = '@';            // 프레임 시작 문자
const char FRAME_SEP   = '#';            // 명령/값 구분 문자
const char FRAME_END   = '!';            // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

// ISR과 loop가 같이 쓰는 변수는 반드시 volatile
volatile int intCount = 0;              // 인터럽트 발생 횟수
volatile boolean intFlag = false;       // 인터럽트 발생 표시 (loop에서 확인 후 false)
volatile unsigned long lastIntTime = 0; // 마지막 인터럽트 시각 (디바운스용)
int sentCount = 0;                      // 마지막으로 송신한 카운트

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

// [자체] 프레임 만들기: makeFrame("INT", "3") → "@INT#3!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// 하드웨어 인터럽트 서비스 루틴 (IRAM_ATTR 필수. 강의판은 ICACHE_RAM_ATTR = 같은 의미의 옛 이름)
// ★ ISR 안에서는 Serial, LoRa 송신, delay 금지 → 카운트와 플래그만 바꾼다
void IRAM_ATTR intOccur() {
  unsigned long now = millis();               // millis()는 ISR에서 읽기 가능
  if (now - lastIntTime < DEBOUNCE_MS) return; // 채터링 무시
  lastIntTime = now;
  intCount++;                                 // 횟수 증가
  intFlag = true;                             // loop에 알림
}

void setup() {
  Serial.begin(115200);
  loraSetup();

  pinMode(INT_PIN, INPUT);  // 터치/PIR은 출력이 있으므로 INPUT. 푸시버튼(→GND)이면 INPUT_PULLUP으로 변경
  // D4 핀, ISR 지정, 선택한 에지에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(INT_PIN), intOccur, INT_MODE);

  Serial.print("인터럽트 모드: ");
  if (INT_MODE == FALLING) Serial.println("FALLING");
  else if (INT_MODE == RISING) Serial.println("RISING");
  else Serial.println("CHANGE");
  Serial.println("D4를 터치하면 엔드노드로 @INT#횟수! 전송, 시리얼에 reset 입력 시 0으로");
}

void loop() {
  // 1) 인터럽트 플래그 확인 → 여기(loop)에서 LoRa 송신
  if (intFlag) {
    intFlag = false;                // 먼저 플래그를 내린다 (송신 중 새 인터럽트도 놓치지 않음)
    int count = intCount;           // volatile 값을 한 번 복사해서 사용
    Serial.println("[인터럽트] " + String(count) + "회 발생 (핀 상태 " + String(digitalRead(INT_PIN)) + ")");
    if (count != sentCount) {
      loraSend(PEER_ADDRESS, makeFrame("INT", String(count)));
      sentCount = count;
    }
  }

  // 2) LoRa 수신 (엔드노드가 보낸 것이 있으면 출력)
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  }

  // 3) 시리얼 명령: reset → 카운트 0
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      noInterrupts();               // ISR과 동시에 바꾸지 않도록 잠시 인터럽트 정지
      intCount = 0;
      interrupts();
      sentCount = 0;
      Serial.println("카운트 초기화 → 0");
      loraSend(PEER_ADDRESS, makeFrame("INT", "0"));
    }
  }
}
