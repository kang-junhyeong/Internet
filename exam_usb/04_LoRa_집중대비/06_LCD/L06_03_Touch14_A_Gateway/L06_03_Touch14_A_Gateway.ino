/*
 * ==================================================================
 * 코드명   : L06_03_Touch14_A_Gateway
 * 분류     : [자체] 과제 14주(1) "LoRa를 사용한 센서 제어" 재현 — 게이트웨이 (기본판)
 * 구현 기능: 게이트웨이(A, 주소 1184 = 전화번호 끝4자리+1). 터치스위치(D4)가 HIGH→LOW 될 때마다
 *            (하드웨어 인터럽트 FALLING) 숫자를 1 증가시켜 엔드노드(1183)로 전송 (데이터 = "1","2","3"…).
 *            엔드노드에서 "reset" 을 받으면 터치 카운트를 0으로 초기화.
 * 장/주차  : 14장 LoRa + 5장 디지털 입력(터치) + 8장 하드웨어 인터럽트 / 과제 14주
 * 출처     : survey/TASKS.md 14.png, original_code/CH05/CH05-02_Touch_RGB_book.txt(HIGH→LOW 터치 판정),
 *            CH08/CH08-04_PIRExtINT_book.txt(IRAM_ATTR ISR), CH14/CH14-06_RxBiDirection_book.txt,
 *            LORA_PROTOCOL.md §2(1183/1184)·§3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치 모듈 1   (짝: L06_03_Touch14_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : (LORA_PROTOCOL §5 — 터치 D4)
 *            | 장치                 | NodeMCU 핀                  |
 *            | LoRa TXD / RXD       | D6 (GPIO12) / D5 (GPIO14)   |
 *            | LoRa VDD / GND       | 3V3 / GND (5V 금지)         |
 *            | 터치 SIG(OUT)        | D4 (GPIO2)                  |
 *            | 터치 VCC / GND       | 3V3 / GND                   |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(NL) (이 보드는 입력 없음)
 * 입력 예시: 터치스위치를 터치 (3번)  /  엔드노드 모니터에서 reset
 * 예상 출력:
 *   [A 게이트웨이 모니터]              [B 엔드노드 모니터]                     [B LCD]   [B RGB]
 *   (터치) [송신] 1                    [수신] 1 (보낸 주소 1184, RSSI -42)     |Touch Count     |  R
 *                                      카운트 1 → 빨간색                       |1               |
 *   (터치) [송신] 2                    [수신] 2 … 카운트 2 → 초록색            |2               |  G
 *   (터치) [송신] 3                    [수신] 3 … 카운트 3 → 파란색            |3               |  B
 *   (터치) [송신] 4                    [수신] 4 … 카운트 4 → 꺼짐 (4%4=0)      |4               |  꺼짐
 *                                      > reset
 *                                      LCD 0, LED 꺼짐 → 게이트웨이로 reset 전송
 *   [수신] reset (RSSI -41)            [송신] reset                            |0               |  꺼짐
 *   터치 카운트 0으로 초기화
 *   (터치) [송신] 1                    [수신] 1 … 카운트 1 → 빨간색            |1               |  R
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → MY_ADDRESS(본인 번호+1), PEER_ADDRESS(본인 번호), NETWORK_ID(6/7/8),
 *            터치 핀, TOUCH_EDGE(FALLING/RISING), 디바운스 시간, reset 문자열
 * 원본 대비: 원본 없음 (과제 슬라이드 요구사항을 자체 구현). 교재 5-2의 "HIGH→LOW = 터치" 판정을 인터럽트로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D4(GPIO2)는 부팅 시 HIGH 필요 — 평소 HIGH인 터치 모듈은 OK, 리셋하는 순간 터치 금지.
 *            사용하는 터치 모듈이 "터치 = HIGH"(TTP223 기본형)이면 TOUCH_EDGE 를 RISING 으로.
 *            D4는 온보드 LED와 같은 핀이라 터치 중(LOW)에는 보드 파란 LED가 켜짐(정상).
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 내 LoRa 주소 (게이트웨이 = 전화번호 끝4자리 + 1)
#define PEER_ADDRESS 1183    // 상대 LoRa 주소 (엔드노드 = 전화번호 끝4자리)
#define NETWORK_ID   6       // 두 보드 동일 (과제: 6, 7, 8 중 분반 값)
const int touchSensorPin = 2;                  // D4 터치센서에 연결된 핀 번호
#define TOUCH_EDGE FALLING                     // HIGH→LOW(터치할 때). 터치=HIGH 모듈이면 RISING
const unsigned long DEBOUNCE_MS = 200;         // 떨림 방지: 이 시간 안의 두 번째 에지는 무시
const String RESET_CMD = "reset";              // 엔드노드가 보내는 초기화 문자열
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로 — 수정하지 말 것) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 쪽 주소 (loraReceive()가 채움)
int rxRSSI = 0;              // 마지막 수신 신호세기 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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

volatile int touchInputNum = 0;            // 터치 입력 횟수 (ISR에서 변경 → volatile)
volatile boolean touchFlag = false;        // 새 터치가 있었는지 (loop에서 전송)
volatile unsigned long lastTouchTime = 0;  // 마지막 터치 시각 (디바운스)

// 터치 인터럽트 서비스 루틴: 카운트만 올리고 플래그 세움 (ISR 안에서 Serial/LoRa 전송 금지)
void IRAM_ATTR touchISR() {
  unsigned long now = millis();
  if (now - lastTouchTime > DEBOUNCE_MS) {
    touchInputNum++;          // 터치입력 증가
    touchFlag = true;
    lastTouchTime = now;
  }
}

// 엔드노드에서 온 메시지 처리: "reset" 이면 카운트 0
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.equalsIgnoreCase(RESET_CMD)) {
    noInterrupts();           // ISR과 동시에 바꾸지 않도록 잠시 인터럽트 정지
    touchInputNum = 0;
    touchFlag = false;
    interrupts();
    Serial.println("터치 카운트 0으로 초기화");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);   // 터치센서를 입력으로 설정 (교재 5-2와 동일)
  loraSetup();                      // LoRa 모듈 설정 (주소 1184, NETWORKID 6)
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchISR, TOUCH_EDGE);
  Serial.println("게이트웨이 준비 — 터치하면 숫자를 엔드노드로 보냅니다");
}

void loop() {
  // 1) 엔드노드에서 온 reset 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 새 터치가 있으면 현재 카운트를 전송
  if (touchFlag) {
    noInterrupts();
    int count = touchInputNum;      // ISR 변수를 안전하게 복사
    touchFlag = false;
    interrupts();
    loraSend(PEER_ADDRESS, String(count));   // 예: AT+SEND=1183,1,3
  }
}
