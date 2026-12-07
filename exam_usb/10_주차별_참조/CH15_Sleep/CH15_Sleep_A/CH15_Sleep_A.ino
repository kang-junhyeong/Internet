// ============================================================
// CH15 / 패턴 A — 부팅 시 센서 읽고 깊은 잠 후 재시작
// [키워드] Deep Sleep, DHT22, 주기 깨우기
// [동작] setup 측정 → deepSleep → 리셋
// [배선] DHT22 DATA D4, VCC/GND; D0→RST(시간 깨움)
// [주의] D0은 DeepSleep 복귀용(D0↔RST), RGB B 사용 불가
// [물리적 배선 — DHT22 단품 4핀]
// 격자무늬 센서 면이 나를 바라보도록 세울 때, 왼쪽부터:
//   1번(VCC)  → 3.3V + 10kΩ 풀업 저항(VCC↔DATA 사이)
//   2번(DATA) → D4(GPIO2)
//   3번(NC)   → 연결 안 함
//   4번(GND)  → GND
// 모듈형(3핀)이면: 모듈 레이블(VCC / DATA / GND) 기준으로 연결
// [물리적 배선 — Deep Sleep 시간 깨우기 배선]
//   D0(GPIO16) → RST 핀  (업로드 후 연결; 업로드 중에는 반드시 분리)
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
// [주의] D0은 DeepSleep 복귀용(D0↔RST), RGB B 사용 불가
#define DHTPin     2           // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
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
