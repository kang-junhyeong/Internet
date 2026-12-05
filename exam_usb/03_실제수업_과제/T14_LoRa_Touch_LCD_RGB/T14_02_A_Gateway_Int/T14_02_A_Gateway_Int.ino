/*
 * ==================================================================
 * 코드명   : T14_02_A_Gateway_Int
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) 게이트웨이 (하드웨어 인터럽트 FALLING 판)
 * 구현 기능: 터치스위치 HIGH→LOW(터치 순간)를 attachInterrupt(FALLING)으로 검출 → ISR 은 카운트+플래그만,
 *            loop 에서 엔드노드(1183)로 숫자 전송. 엔드노드가 "reset" 을 보내면 카운트 0.
 *            ISR 안에서 millis() 비교로 디바운스(DEBOUNCE_MS 이내 재인터럽트 무시)
 * 장/주차  : 14장 LoRa + 8장 하드웨어 인터럽트 / 과제 14주(1) (task/14.png)
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3·§5,
 *            original_code/CH08/CH08-06_TouchRGB_book.txt (touchSensorPin, attachInterrupt FALLING, touchOccur),
 *            original_code/CH14 sendData()/AT 설정
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1   (상대 보드: T14_01_B_EndNode — 엔드노드는 폴링판과 같음)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치스위치 S-D4(GPIO2), V-3V3, R(GND)-GND  (D0 은 인터럽트 불가 → 쓰지 말 것)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1184 / 상대 1183 / NETWORKID 6
 * 메시지   : A→B 숫자 문자열 "1","2",...  /  B→A "reset"
 * 입력 예시/예상 출력:
 *   [게이트웨이 1184 모니터]                 [엔드노드 1183 모니터]
 *   (터치) [터치] 카운트 1 / [송신] 1         [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB 빨강(R)
 *   (빠르게 2번) [터치] 카운트 3 / [송신] 3   [수신] 3 ... → LCD 3, RGB 파랑(B)   ← 송신 중 들어온 터치도 카운트됨
 *   [수신] reset (from 1183) / 터치 입력 초기화 → 카운트 0
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 터치 핀, DEBOUNCE_MS, 에지 종류(FALLING/RISING)
 * 원본 대비: 해당 없음(자체 작성). ISR 은 IRAM_ATTR + volatile, ISR 안 Serial/delay/LoRa 금지 (ESP8266 규칙).
 *            ISR 에서 터치가 2번 쌓이면 마지막 값 하나만 보냄(엔드노드는 받은 숫자를 그대로 표시하므로 결과 동일).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 게이트웨이 주소
#define PEER_ADDRESS 1183    // 엔드노드 주소
#define NETWORK_ID   6       // 두 보드 동일 (6/7/8 중 하나)
const int touchSensorPin = D4;           // 터치스위치 S (GPIO2)
#define TOUCH_EDGE FALLING               // HIGH→LOW(터치 순간). 손을 뗄 때 세려면 RISING
const unsigned long DEBOUNCE_MS = 200;   // 이 시간 안의 중복 인터럽트 무시
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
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
// ===== LoRa 공통 코드 블록 끝 =====

volatile int touchInputNum = 0;          // 터치 횟수 (ISR 에서 증가)
volatile boolean touchFlag = false;      // 터치 발생 표시 (loop 에서 송신)
volatile unsigned long lastTouchTime = 0;// 마지막으로 인정한 터치 시각

// 터치 하드웨어 ISR (FALLING = 터치 순간). Serial/LoRa/delay 금지 → 카운트와 플래그만
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastTouchTime < DEBOUNCE_MS) return;   // 채터링 무시
  lastTouchTime = now;
  touchInputNum++;
  touchFlag = true;
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  loraSetup();
  pinMode(touchSensorPin, INPUT);   // 터치센서를 입력으로 설정
  // D4 핀, ISR 지정, 하강 에지(HIGH→LOW, 터치 순간)에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, TOUCH_EDGE);
  Serial.println("게이트웨이(" + String(MY_ADDRESS) + ") 준비 [인터럽트]: 터치마다 숫자를 엔드노드(" +
                 String(PEER_ADDRESS) + ")로 전송");
}

void loop() {
  // 1) 터치 인터럽트 발생 → loop 에서 LoRa 송신
  if (touchFlag) {
    noInterrupts();                 // 공유 변수 복사하는 동안 인터럽트 잠시 금지
    touchFlag = false;
    int count = touchInputNum;
    interrupts();
    Serial.println("[터치] 카운트 " + String(count));
    loraSend(PEER_ADDRESS, String(count));
  }

  // 2) 엔드노드에서 "reset" 수신 → 카운트 초기화
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx.equalsIgnoreCase("reset")) {
      noInterrupts();
      touchInputNum = 0;
      touchFlag = false;            // 초기화 직전에 쌓인 터치는 버림
      interrupts();
      Serial.println("터치 입력 초기화 → 카운트 0");
    }
  }
}
