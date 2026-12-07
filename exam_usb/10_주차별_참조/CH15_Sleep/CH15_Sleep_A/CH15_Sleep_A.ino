// ============================================================
// CH15 / 패턴 A — 부팅 시 센서 읽고 깊은 잠 후 재시작
// [키워드] Deep Sleep, DHT22, 주기 깨우기
// [동작] setup 측정 → deepSleep → 리셋
// [배선] DHT22 DATA D7, VCC/GND; D0→RST(시간 깨움)
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: "DHT.h"
// GLOBAL: DHTPin, DHTType, MAX_READ, SLEEP_US, dht
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); dht.begin(); dht.readHumidity(); dht.readTemperature(); Serial.flush(); ESP.deepSleep(SLEEP_US)
// LOOP: setup 측정 → deepSleep → 리셋 (해당 조건문과 처리 부분 복사).
// [수정] 수면 시간 단위 µs, 센서 핀 수정. 배선/센서 초기화 시간 확인.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "DHT.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define DHTPin     13          // D7 (교재) — D6(12)으로 바꾸려면 수정
#define DHTType    DHT22
#define MAX_READ    5          // 이 횟수만큼 읽은 뒤 deepSleep
#define SLEEP_US   30000000UL  // 30초 (µs 단위)
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  delay(100);  // 시리얼 안정화
  Serial.println("\n--- 웨이크업: setup() 시작 ---");
  dht.begin();

  int readingNum = 0;

  while (readingNum < MAX_READ) {
    delay(2000);  // DHT22 최소 샘플링 주기

    float h = dht.readHumidity();
    float t = dht.readTemperature();
    readingNum++;

    if (isnan(h) || isnan(t)) {
      Serial.println("[" + String(readingNum) + "] DHT 센서 읽기 실패 !");
    } else {
      Serial.print("[" + String(readingNum) + "] ");
      Serial.print("온도: "); Serial.print(t, 1); Serial.print(" °C  ");
      Serial.print("습도: "); Serial.print(h, 1); Serial.println(" %");
    }
  }

  Serial.println("→ deepSleep " + String(SLEEP_US / 1000000UL) + "초. D0↔RST 연결 필요.");
  Serial.flush();  // 시리얼 버퍼 비우기 (슬립 전 출력 완료)
  ESP.deepSleep(SLEEP_US);
  // deepSleep 후 아래 코드는 실행되지 않음
}


// ===== [5. LOOP] =====
void loop() {
  // deepSleep 사용 시 loop()는 실행되지 않음
}
