/*
 * ==================================================================
 * 코드명   : L01_04_OneWayBtoA_B_EndNode
 * 분류     : [자체] 보충 — 교재 실험 14-2 엔드 노드(주기 송신) 응용
 * 구현 기능: B(115) → A(116) 단방향 송신 (센서 없이 가능)
 *            (1) AUTO_SEND true면 INTERVAL(3초)마다 "COUNT=n,BTN=0" 송신 (n 1씩 증가, BTN=현재 버튼 상태)
 *            (2) USE_BUTTON true면 버튼을 누르는/떼는 순간 "BTN=PRESSED" / "BTN=RELEASED" 즉시 송신
 *            (3) 시리얼 모니터에 입력한 한 줄도 송신 (B측에서 테스트용)
 *            버튼 = NodeMCU 보드의 FLASH 버튼(D3/GPIO0, 누르면 LOW) → 추가 부품 불필요
 *            짝: L01_04_OneWayBtoA_A_Gateway (받아서 출력 + 누락 개수 표시)
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작 (교재 p.425~427 실험 14-2 엔드 노드 송신 루프 참고)
 * 준비 부품: NodeMCU 1, RYLR896 1 (버튼은 보드 내장 FLASH 버튼 사용)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 버튼: 보드 FLASH 버튼(D3, 배선 없음)
 *            ※ 외부 터치센서(눌림=HIGH)로 바꾸려면 BUTTON_PIN D4, PRESSED_LEVEL HIGH, pinMode INPUT
 *            ※ D3(GPIO0)은 부팅 시 HIGH여야 함 → 리셋/전원 켤 때 FLASH 버튼 누르지 말 것
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (없음 — 자동 송신) / FLASH 버튼 누르기
 * 예상 출력:
 *   [B 모니터 (115)]                       [A 모니터 (116)]
 *   [송신] COUNT=1,BTN=0                   [수신 #1 from 115] COUNT=1,BTN=0  (RSSI -39)
 *   [송신] BTN=PRESSED                     [수신 #2 from 115] BTN=PRESSED  (RSSI -39)
 *                                            → 버튼 눌림!
 *   [송신] BTN=RELEASED                    [수신 #3 from 115] BTN=RELEASED  (RSSI -40)
 *   [송신] COUNT=2,BTN=0                   [수신 #4 from 115] COUNT=2,BTN=0  (RSSI -39)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, AUTO_SEND, INTERVAL, USE_BUTTON, BUTTON_PIN, PRESSED_LEVEL
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — B 115 → A 116, 메시지 "COUNT=n,BTN=x" / "BTN=PRESSED|RELEASED", NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
#define AUTO_SEND    true    // true: 주기적으로 카운터 송신
#define USE_BUTTON   true    // true: 버튼 상태가 바뀌면 즉시 송신
const unsigned long INTERVAL = 3000;   // 카운터 송신 주기 (ms)
#define BUTTON_PIN    D3     // FLASH 버튼 (GPIO0)
#define PRESSED_LEVEL LOW    // 눌렸을 때 읽히는 값 (FLASH 버튼 = LOW)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 모든 LoRa 스케치 동일) =====
#include <SoftwareSerial.h>          // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                     // D6(GPIO12) ← LoRa TXD
#define TxPin 14                     // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);  // LoRa 모듈용 소프트웨어 시리얼 객체
#define DEBUG true                   // true: AT 응답(+OK 등)을 시리얼 모니터에 출력
String rcvString = "";               // LoRa 모듈에서 받은 한 줄
int rxAddress = 0;                   // 마지막으로 받은 메시지의 보낸 쪽 주소
int rxRSSI = 0;                      // 마지막 수신 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;                       // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";              // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);            // LoRa 모듈에 커맨드 전송
  long int time = millis();          // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {    // 수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read();       // 버퍼에서 1바이트 읽어오기
      response += c;                 // 응답 문자열 만들기
    }
  }
  if (debug) {                       // 디버그가 참이면
    Serial.print(response);          // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;                   // 응답 문자열 반환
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

unsigned long lastTime = 0;          // 마지막 카운터 송신 시각
int value = 0;                       // 카운터
int lastButton = 0;                  // 이전 버튼 상태 (1 = 눌림)
unsigned long lastButtonTime = 0;    // 디바운스용 시각

// 버튼이 눌려 있으면 1, 아니면 0
int readButton() {
  return (digitalRead(BUTTON_PIN) == PRESSED_LEVEL) ? 1 : 0;
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  pinMode(BUTTON_PIN, INPUT_PULLUP); // FLASH 버튼: 풀업 (터치센서면 INPUT)
  loraSetup();                       // LoRa 설정 (주소 115)
  lastButton = readButton();
  Serial.println("B(115) → A(116) 단방향 송신 시작");
}

void loop() {
  // (1) 주기 카운터 송신
  if (AUTO_SEND && millis() - lastTime > INTERVAL) {
    lastTime = millis();
    ++value;
    loraSend(PEER_ADDRESS, "COUNT=" + String(value) + ",BTN=" + String(readButton()));
  }

  // (2) 버튼 상태 변화 송신 (50ms 디바운스)
  if (USE_BUTTON && millis() - lastButtonTime > 50) {
    int now = readButton();
    if (now != lastButton) {
      lastButton = now;
      lastButtonTime = millis();
      loraSend(PEER_ADDRESS, now ? "BTN=PRESSED" : "BTN=RELEASED");
    }
  }

  // (3) 입력한 줄 송신 (테스트용)
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.length() > 0) loraSend(PEER_ADDRESS, msg);
  }

  // A는 회신하지 않지만, 혹시 온 메시지가 있으면 표시
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
