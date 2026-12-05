/*
 * ==================================================================
 * 코드명   : L01_04_OneWayBtoA_A_Gateway
 * 분류     : [자체] 보충 — 교재 실험 14-2 게이트웨이(수신 출력) 응용
 * 구현 기능: B(115)가 보낸 카운터/버튼 상태를 받아 출력 (회신 없음)
 *            - "COUNT=n,..." 이면 n을 꺼내 앞 번호와 비교 → 빠진 개수 [누락] 표시
 *            - "BTN=PRESSED" 이면 "→ 버튼 눌림!" 표시 (온보드 LED도 켬)
 *            짝: L01_04_OneWayBtoA_B_EndNode
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작 (교재 p.428~430 실험 14-2 게이트웨이 참고)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 온보드 LED D4(부논리, 배선 없음)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: (없음 — B 보드가 보냄)
 * 예상 출력:
 *   [B 모니터 (115)]                       [A 모니터 (116)]
 *   [송신] COUNT=1,BTN=0                   [수신 #1 from 115] COUNT=1,BTN=0  (RSSI -39)
 *   [송신] BTN=PRESSED                     [수신 #2 from 115] BTN=PRESSED  (RSSI -39)
 *                                            → 버튼 눌림!
 *   [송신] COUNT=3,BTN=0  (2번 손실 시)    [수신 #3 from 115] COUNT=3,BTN=0  (RSSI -40)
 *                                            [누락] 카운터 1개 빠짐
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — B 115 → A 116, 메시지 "COUNT=n,BTN=x" / "BTN=PRESSED|RELEASED", NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
#define LED_PIN      LED_BUILTIN   // 온보드 LED (D4, LOW=켜짐)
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

int rxCount = 0;                     // 받은 메시지 수
int lastCount = 0;                   // 마지막으로 받은 COUNT 값

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);       // 온보드 LED 끄기 (부논리)
  loraSetup();                       // LoRa 설정 (주소 116)
  Serial.println("A(116) 수신 대기 중... (B가 카운터/버튼 상태를 보냄)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;

  rxCount++;
  Serial.println("[수신 #" + String(rxCount) + " from " + String(rxAddress) + "] " + rx +
                 "  (RSSI " + String(rxRSSI) + ")");

  if (rx.startsWith("COUNT=")) {
    int comma = rx.indexOf(',');                       // 없으면 -1 → 끝까지
    int n = (comma < 0) ? rx.substring(6).toInt() : rx.substring(6, comma).toInt();
    if (lastCount > 0 && n > lastCount + 1) {
      Serial.println("  [누락] 카운터 " + String(n - lastCount - 1) + "개 빠짐");
    }
    lastCount = n;
  } else if (rx == "BTN=PRESSED") {
    Serial.println("  → 버튼 눌림!");
    digitalWrite(LED_PIN, LOW);      // LED 켜기
  } else if (rx == "BTN=RELEASED") {
    Serial.println("  → 버튼 뗌");
    digitalWrite(LED_PIN, HIGH);     // LED 끄기
  }
}
