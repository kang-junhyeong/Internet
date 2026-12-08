// ============================================================
// CH14 / 패턴 A — 시리얼 모니터에서 AT 명령 직접 입력
// [키워드] LoRa, AT, 초기 설정 확인
// [동작] USB 입력 → LoRa 전달 → 응답 출력
// [배선] LoRa VDD 3V3 GND GND TXD D6 RXD D5
// [물리적 배선 — LoRa RYLR896]
// 모듈 기판 핀 레이블 기준 (안테나 반대쪽에 핀 배치):
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//   NC   → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <SoftwareSerial.h>
// GLOBAL: RxPin, TxPin, Serial2
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Serial2.begin(115200);
// LOOP: 수동 AT: Serial.available() → Serial2.print(cmd), Serial2.available() → Serial.write().
// [수정] Both NL & CR; AT→RESET→PARAMETER→BAND→ADDRESS→NETWORKID. 공통 불필요.
// [선택/제외] AT 명령은 직접 입력. 자동 송수신이면 B~M 선택.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL] =====
#define RxPin 12    // D6(GPIO12) ← LoRa TXD
#define TxPin 14    // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  Serial.println("AT 터미널 준비. 모니터 줄끝 Both NL & CR");
  Serial.println("예시: AT / AT+RESET / AT+ADDRESS=115 / AT+NETWORKID=6");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial2.available()) {        // LoRa → 모니터
    Serial.write(Serial2.read());
  }
  if (Serial.available()) {         // 모니터 → LoRa
    String cmd = "";
    while (Serial.available()) cmd += (char)Serial.read();
    Serial2.print(cmd);
  }
}
