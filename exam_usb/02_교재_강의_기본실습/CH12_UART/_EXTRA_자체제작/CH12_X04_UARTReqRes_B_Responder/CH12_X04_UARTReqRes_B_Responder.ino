/*
 * ==================================================================
 * 코드명   : CH12_X04_UARTReqRes_B_Responder
 * 분류     : [자체] 보충 — NodeMCU↔NodeMCU UART 요청/응답 (B = 응답 보드)
 * 구현 기능: A(CH12_X03)에서 온 요청 한 줄을 분석해 응답 한 줄 회신
 *            "TEMP?"   → "TEMP=24.5" (TMP36 on A0, 교재 13-3 환산식. 센서 없으면 USE_DUMMY true)
 *            "LED ON"  → 외부 LED 켜고 "OK LED ON"  /  "LED OFF" → "OK LED OFF"
 *            그 외     → "ERR UNKNOWN:<받은 문자열>"
 *            받은 요청과 보낸 응답을 B 의 시리얼 모니터에도 표시
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 자체 작성. 온도 환산식: 교재 실험 13-3 GetResponse() (V=AD*3.3/1023, T=V*100-50)
 * 준비 부품: NodeMCU 2, (선택) TMP36 1, (선택) LED 1 + 1KΩ 1, 점퍼선
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : B D6(RX) ← A D7(TX) / B D7(TX) → A D6(RX) / GND 공통
 *            LED D5(GPIO14)-1K-GND / TMP36 Vcc=3.3V, 출력=A0, GND
 * 시리얼   : 시리얼 모니터 115200 bps / 보드 간 링크 9600 bps
 * 입력 예시: (A 보드에서) TEMP?
 * 예상 출력: [수신] TEMP?  →  [응답] TEMP=24.5
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 속도, 더미값 사용 여부 / [시험 수정 구간: 명령 처리]
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12                  // D6(GPIO12) ← 상대 TX
#define TxPin 13                  // D7(GPIO13) → 상대 RX
#define LED_PIN D5                // 외부 LED (정논리)
#define TEMP_PIN A0               // TMP36 출력
const bool USE_DUMMY = false;     // true: 센서 없이 24.5 고정값 응답
const long SERIAL_BAUD = 115200;  // PC 시리얼 모니터 속도
const long LINK_BAUD = 9600;      // 보드 간 링크 속도 (A 와 같게)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // 상대 보드 링크

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.begin(SERIAL_BAUD);
  Serial3.begin(LINK_BAUD);
  Serial3.setTimeout(100);  // readStringUntil 최대 대기 100 ms (기본 1000)
  Serial.println();
  Serial.println("응답 보드 B 준비");
}

// TMP36 온도 읽기 (교재 13-3 환산식)
float readTempC() {
  if (USE_DUMMY) return 24.5;
  int ad = analogRead(TEMP_PIN);       // 0~1023
  float voltage = ad * 3.3 / 1023.0;   // 전압 환산
  return voltage * 100 - 50;           // TMP36: 10mV/℃, 0.5V = 0℃
}

// 요청 문자열 → 응답 문자열 만들기
String makeResponse(String req) {
  // ===== [시험 수정 구간: 명령 처리] =====
  if (req == "TEMP?") {
    return "TEMP=" + String(readTempC(), 1);
  }
  else if (req == "LED ON") {
    digitalWrite(LED_PIN, HIGH);
    return "OK LED ON";
  }
  else if (req == "LED OFF") {
    digitalWrite(LED_PIN, LOW);
    return "OK LED OFF";
  }
  // ===== [명령 처리 끝] =====
  return "ERR UNKNOWN:" + req;
}

void loop() {
  if (Serial3.available()) {                 // A 에서 요청 도착
    String req = Serial3.readStringUntil('\n');
    req.trim();                              // '\r'·공백 제거
    if (req.length() == 0) return;
    Serial.println("[수신] " + req);
    String resp = makeResponse(req);
    Serial3.print(resp + "\n");              // 응답 한 줄 회신
    Serial.println("[응답] " + resp);
  }
}
