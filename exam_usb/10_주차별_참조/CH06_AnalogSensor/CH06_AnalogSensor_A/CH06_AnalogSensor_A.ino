// ============================================================
// CH06 / 패턴 A — 2초마다 온습도 측정 및 출력
// [키워드] DHT22, 온도, 습도, 2초
// [동작] 시간 확인 → 센서 측정 → isnan → 출력
// [배선] DHT22 DATA D4, VCC 3.3V/GND, 필요 시 풀업(10kΩ)
// [물리적 배선 — DHT22 단품 4핀]
// 격자무늬 센서 면이 나를 바라보도록 세울 때, 왼쪽부터:
//   1번(VCC)  → 3.3V + 10kΩ 풀업 저항(VCC↔DATA 사이)
//   2번(DATA) → D4(GPIO2)
//   3번(NC)   → 연결 안 함
//   4번(GND)  → GND
// 모듈형(3핀)이면: 모듈 레이블(VCC / DATA / GND) 기준으로 연결
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 2초마다 자동 측정)
// 결과: 시리얼에 "온도: XX.X °C  습도: XX.X %" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: "DHT.h"
// GLOBAL: DHTPin, DHTType, dht, prevMillis, interval
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); dht.begin()
// LOOP: 시간 확인 → 센서 측정 → isnan → 출력
// [수정] 온도만이면 h 선언/출력 제외, 실패 확인 유지. 전송이면 출력 대신 loraSend. DHT22는 2초 이상.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → DHTPin 상수 수정
// 센서 종류 변경     → #define DHTType DHT11 / DHT22
// 측정 주기 변경     → interval 변수 (DHT22 최소 2000ms)
// [주의] isnan() 으로 유효성 반드시 확인. 센서 오류 시 NaN 반환
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "DHT.h"

// ===== [2. GLOBAL] =====
// [수정] 핀/센서 종류 변경 시 여기만 수정
const int DHTPin = 2;     // [수정] D4(GPIO2). 교재 기준 D7(13)에서 변경
#define DHTType DHT22     // [수정] DHT11 또는 DHT22

DHT dht(DHTPin, DHTType);

unsigned long prevMillis = 0;
const long    interval   = 2000; // [수정] 2초 (DHT22 최소 샘플링 주기)


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(DHTPin, INPUT);
  dht.begin();
  Serial.println("DHT22 온습도 센서 시작");
}


// ===== [5. LOOP] =====
void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();    // 습도 읽기 (0~100%)
    float t = dht.readTemperature(); // 온도 읽기 (섭씨)

    // [주의] isnan() 으로 유효성 반드시 확인. 센서 오류 시 NaN 반환
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    // [예시] h=55.2, t=23.4 → "습도: 55.20 %  온도: 23.40 °C"
    Serial.print("습도: ");
    Serial.print(h);
    Serial.print(" %  온도: ");
    Serial.print(t);
    Serial.println(" °C");
  }
}
