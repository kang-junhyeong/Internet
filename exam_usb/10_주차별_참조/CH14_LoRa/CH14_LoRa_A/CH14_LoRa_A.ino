// CH14_LoRa_A.ino — [패턴 A: AT 터미널 — 모듈 직접 초기화용]
// 원본: CH14_LoRa.ino 패턴 A
// 활성화 방법: 이 파일 그대로 열어서 업로드
// 수정할 곳: [시험 수정 구간] 검색 — 없음 (그대로 사용)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// 용도: 시리얼 모니터 ↔ LoRa 모듈 직접 중계. 손으로 AT 명령 입력.
//        시험장 첫 번째 단계 — 모듈 응답·주소·NETWORKID 직접 확인용.
// 모니터 줄끝: "Both NL & CR" (반드시)
// 시리얼 속도: 115200
// 인터넷 의존: 없음
//
// ============================================================
// [기능 조립 가이드: AT 터미널]
// 시험 키워드: "AT 명령 직접 입력", "모듈 초기 설정 확인"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   #define RxPin 12 / #define TxPin 14
//   SoftwareSerial Serial2(RxPin, TxPin);
//
// [3. FUNCTION]  없음
//
// [4. SETUP]
//   Serial.begin(115200);
//   Serial2.begin(115200);
//
// [5. LOOP]
//   Serial2 → Serial (LoRa 응답 모니터 출력)
//   Serial → Serial2 (모니터 입력 LoRa 전달)
//
// [필수] 모니터 줄끝 반드시 "Both NL & CR"
// [수정 조건] 없음
// [주의] loraSetup() 호출 불필요 — AT 직접 타이핑
// A 보드 역할: 두 보드 모두 각자 이 패턴 올려 직접 AT 입력
// B 보드 역할: 두 보드 모두 각자 이 패턴 올려 직접 AT 입력
// ============================================================
//
// [AT 명령 순서 (손으로 직접 입력)]
//   AT                        → +OK
//   AT+RESET                  → +RESET +READY
//   AT+PARAMETER=10,7,1,7    → +OK
//   AT+BAND=920900000         → +OK
//   AT+ADDRESS=115            → +OK  (한 보드는 115, 다른 보드는 116)
//   AT+NETWORKID=6            → +OK  (두 보드 반드시 동일)
//   AT+ADDRESS?               → +ADDRESS=115  (확인용)
//   AT+SEND=116,5,Hello       → +OK  (115→116으로 Hello 전송)
// ================================================================

#include <SoftwareSerial.h>

#define RxPin 12    // D6(GPIO12) ← LoRa TXD
#define TxPin 14    // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  Serial.println("AT 터미널 준비. 모니터 줄끝 Both NL & CR");
  Serial.println("예시: AT / AT+RESET / AT+ADDRESS=115 / AT+NETWORKID=6");
}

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
