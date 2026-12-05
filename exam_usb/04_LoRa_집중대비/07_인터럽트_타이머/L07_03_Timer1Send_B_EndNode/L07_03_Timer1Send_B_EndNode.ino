/*
 * ==================================================================
 * 코드명   : L07_03_Timer1Send_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 9-3 하드웨어 Timer1 + 실험 14-3 LoRa 구조 결합)
 * 구현 기능: 하드웨어 Timer1을 1초 주기로 설정 → ISR에서 초를 세다가 SEND_SEC초마다 플래그 →
 *            loop에서 "@T1#번호,경과초!" 를 게이트웨이(116)로 송신, 매초 온보드 LED 토글
 * 장/주차  : 9장 타이머 인터럽트 + 14장 LoRa / 10주·13주
 * 출처     : original_code/CH09/CH09-03_PIRHWTimer1_book.txt (timer1_attachInterrupt/enable/write/disable),
 *            original_code/CH09/CH09-06_StopWatchHWTimer10ms_book.txt (timer1_write(50000)=10ms)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장), Timer1 함수는 ESP8266 코어 내장(include 불필요)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 온보드 LED D4(부논리)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (시리얼) stop → Timer1 정지(timer1_disable)  /  start → 다시 시작
 * 예상 출력:
 *   [B 모니터]                          [A 모니터]
 *   LoRa Ready !!                        LoRa Ready !!
 *   Timer1 시작: 1초 틱, 5초마다 송신
 *   [송신] @T1#1,5!                      [수신] @T1#1,5!  번호=1 경과=5초
 *                                        간격 = 첫 수신 / RSSI -40 dBm
 *   [송신] @T1#2,10!                     [수신] @T1#2,10!  번호=2 경과=10초
 *                                        간격 = 5.00초 (기대 5초) / RSSI -41 dBm
 *   > stop → Timer1 정지
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, SEND_SEC, (틱 값 바꾸려면 TIMER1_TICKS 계산식 참고)
 * 원본 대비: 교재 ISR(printCounter)은 Serial 출력 → 여기서는 ISR에서 카운트·플래그만.
 *            교재 원문 "#define timeSeconds10"(공백 누락 오류)과 무관하게 새로 작성.
 * 주의     : ESP8266 코어 3.x에서는 analogWrite(PWM)·Servo·tone이 내부적으로 Timer1을 쓴다 →
 *            이 스케치처럼 Timer1을 직접 쓰면 같은 보드에서 analogWrite/Servo 사용 금지(충돌).
 *            PWM이 필요하면 Ticker(L07_02)를 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const int SEND_SEC = 5;      // 몇 초마다 송신할지 (Timer1은 1초마다 인터럽트)

// ---- Timer1 틱 계산 (교재 p.238) ----
// 클럭 80MHz ÷ 분주기 = 타이머 주파수, 원하는 주기(초) × 타이머 주파수 = ticks
//   TIM_DIV1   : 80MHz    → 1 tick = 0.0125us → 1초 = 80,000,000 (최대 8,388,607 초과 → 불가, 최대 약 0.105초)
//   TIM_DIV16  : 5MHz     → 1 tick = 0.2us    → 1초 = 5,000,000 (교재), 10ms = 50,000, 최대 약 1.67초
//   TIM_DIV256 : 312.5kHz → 1 tick = 3.2us    → 1초 = 312,500, 최대 8,388,607 tick ≈ 26.8초
// timer1_write()의 최대값은 8388607 (2^23 - 1)
#define TIMER1_DIV   TIM_DIV16   // 교재와 같은 16분주
#define TIMER1_TICKS 5000000     // 5MHz × 1초 = 5,000,000 → 1초마다 인터럽트

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

volatile int secCount = 0;          // Timer1 ISR이 세는 경과 초
volatile boolean secFlag = false;   // 1초 지남 (LED 토글용)
volatile boolean sendFlag = false;  // SEND_SEC초 지남 (송신용)
int sendCount = 0;                  // 송신 번호
boolean ledOn = false;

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
  delay(300);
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

// [자체] 프레임 만들기: makeFrame("T1", "1,5") → "@T1#1,5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// Timer1 인터럽트 서비스 루틴 (교재 printCounter 자리) — 카운트·플래그만
void IRAM_ATTR onTimer1() {
  secCount++;                              // 1초 경과
  secFlag = true;
  if (secCount % SEND_SEC == 0) sendFlag = true;
}

// Timer1 시작 (교재: timer1_enable → timer1_write 순서)
void timer1Start() {
  timer1_enable(TIMER1_DIV, TIM_EDGE, TIM_LOOP);  // 16분주, 에지 인터럽트, 자동 반복
  timer1_write(TIMER1_TICKS);                     // 주기 설정 및 타이머 시작
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);         // 온보드 LED 끄기(부논리)

  timer1_attachInterrupt(onTimer1);        // 타이머 ISR 지정
  timer1Start();
  Serial.println("Timer1 시작: 1초 틱, " + String(SEND_SEC) + "초마다 송신 (stop/start 입력 가능)");
}

void loop() {
  // 1) 매초 LED 토글 (Timer1 동작 눈으로 확인)
  if (secFlag) {
    secFlag = false;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? LOW : HIGH);
  }

  // 2) SEND_SEC초마다 LoRa 송신
  if (sendFlag) {
    sendFlag = false;
    sendCount++;
    loraSend(PEER_ADDRESS, makeFrame("T1", String(sendCount) + "," + String(secCount)));
  }

  // 3) 수신 출력 (확장용)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");

  // 4) 시리얼 명령: stop / start
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "stop") {
      timer1_disable();                    // 타이머 해제 (교재 함수)
      Serial.println("Timer1 정지");
    } else if (cmd == "start") {
      timer1Start();
      Serial.println("Timer1 재시작");
    }
  }
}
