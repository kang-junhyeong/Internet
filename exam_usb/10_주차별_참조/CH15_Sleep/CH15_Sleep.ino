// ==============================================================
// [CH15 기능 구성표]
// ┌──────────┬──────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                             │ 분리파일     │
// ├──────────┼──────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ N번 DHT22 읽은 뒤 deepSleep 30초               │ 없음         │
// │ 패턴 B   │ 타이머 웨이크업 단순버전 (1회 측정 후 10초)     │ 없음         │
// │ 패턴 C   │ 외부 깨우기 (무한 deepSleep, 터치→RST)          │ 없음         │
// │ 패턴 D   │ 타이머(40초)+외부 깨우기 조합                   │ 없음         │
// │ 패턴 E   │ 모뎀 수면 (WiFi only, CPU 동작 유지)            │ 없음         │
// └──────────┴──────────────────────────────────────────────────┴──────────────┘
// 시험 전략: deepSleep 주기 측정 → 패턴 A/B  / 외부 깨우기 → 패턴 C
// [주의] D0↔RST 연결 필수 (업로드 후 연결) — 연결 상태 업로드 불가
// ==============================================================

// CH15_Sleep.ino — 절전(딥슬립·모뎀수면) 패턴 참조 (15장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
// ─ ESP.deepSleep(µs):
//     µs 단위로 깊은 수면. 깨어나면 setup()부터 재실행 (loop 이어가기 불가).
//     1초  = 1000000  µs
//     30초 = 30000000 µs
//     0    = 무한 수면 (외부 RST 신호로만 깨남)
//     → D0(GPIO16) ↔ RST 연결 필수 (업로드 완료 후 연결할 것)
//
// ─ 타이머 웨이크업:
//     ESP.deepSleep(30000000);  // 30초 후 D0→RST 펄스 → 재부팅
//     → D0↔RST 연결 필요
//
// ─ 외부 웨이크업 (RST 직접):
//     ESP.deepSleep(0);  // 무한 수면
//     터치스위치 한쪽 → RST, 다른 쪽 → GND 연결
//     (D0↔RST 연결 불필요, 단 D0↔RST 연결 시 충돌 주의)
//
// ─ WAKE_RF_DISABLED:
//     ESP.deepSleep(0, WAKE_RF_DISABLED);
//     → 깨어난 후에도 WiFi 비활성. WiFi 필요 없는 센서 노드에 유리.
//
// ─ 모뎀 수면 (Modem Sleep):
//     WiFi.forceSleepBegin(); delay(1); // WiFi 모뎀만 끔 (CPU 동작 유지)
//     WiFi.forceSleepEnd();   delay(1); // WiFi 다시 켜기
//     → delay(1) 필수 (내부 처리 시간)
//
// ─ GPIO16(D0) 주의:
//     인터럽트 사용 불가 / PWM 사용 불가
//     온보드 LED 겸용 (부논리, LOW=켜짐)
//     딥슬립 웨이크업 전용
//
// ─ 업로드 절차 (D0↔RST 연결 시):
//     D0↔RST 연결 해제 → 업로드 → 업로드 완료 후 연결
//     (연결 상태에서는 보드가 계속 리셋되어 업로드 불가)
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13
// ─ DHT22: D7(GPIO13) [교재] 또는 D6(GPIO12) [14주 강의]
// =====================================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: N번 DHT22 읽은 뒤 deepSleep(30초)
//       깨어날 때마다 setup()부터 재실행 → readingNum은 항상 0에서 시작
//       → 카운터 유지 필요 시 RTC 메모리(ESP.rtcUserMemoryRead/Write) 사용
// 부품: DHT22 D7(GPIO13)
// 하드웨어: D0(GPIO16) ↔ RST 연결 필수 (업로드 후 연결)
// 시리얼: 115200
// 인터넷 의존: 없음
// ================================================================

#include "DHT.h"

// ===== [시험 수정 구간] =====
#define DHTPin     13          // D7 (교재) — D6(12)으로 바꾸려면 수정
#define DHTType    DHT22
#define MAX_READ    5          // 이 횟수만큼 읽은 뒤 deepSleep
#define SLEEP_US   30000000UL  // 30초 (µs 단위)
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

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

void loop() {
  // deepSleep 사용 시 loop()는 실행되지 않음
}


// ================================================================
// 패턴 B (비활성)
// 용도: 타이머 웨이크업 단순 버전
//       setup()에서 센서 1회 읽고 바로 deepSleep(10초)
//       웨이크업마다 1회 측정만 수행
// 부품: TMP36 A0 (또는 DHT22로 교체 가능)
// 하드웨어: D0(GPIO16) ↔ RST 연결 필수
// ================================================================
/*
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- 웨이크업 ---");

  // ===== [시험 수정 구간] =====
  // TMP36 온도 1회 측정
  int   raw     = analogRead(A0);
  float voltage = raw * 3.3 / 1023.0;
  float tempC   = (voltage - 0.5) * 100.0;
  Serial.print("온도: "); Serial.print(tempC, 1); Serial.println(" °C");

  // 여기에 추가 작업 (센서 전송 등) 가능
  // ===== [수정 구간 끝] =====

  Serial.println("→ deepSleep 10초");
  Serial.flush();
  ESP.deepSleep(10000000);  // 10초
}

void loop() {}
*/


// ================================================================
// 패턴 C (비활성)
// 용도: 외부 깨우기 — 무한 deepSleep(0), 터치스위치로 RST
//       배선: 터치스위치 S → RST, GND → GND
//       (D0↔RST 연결 불필요. D0 핀은 여기서 사용 안 함)
// 부품: 외부LED D5(GPIO14), 터치스위치 → RST 직결
// ================================================================
/*
#define ledPin 14  // D5

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- 터치로 깨어남 ---");

  // ===== [시험 수정 구간] =====
  // 깨어난 후 수행할 작업
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH);  // LED ON
  delay(2000);                 // 2초 켜 있다가
  digitalWrite(ledPin, LOW);   // LED OFF
  Serial.println("작업 완료. 무한 deepSleep. 터치스위치로 깨우세요.");
  // ===== [수정 구간 끝] =====

  Serial.flush();
  ESP.deepSleep(0);  // 무한 수면 (터치스위치 RST로만 깨남)
}

void loop() {}
*/


// ================================================================
// 패턴 D (비활성)
// 용도: 과제 15주 — 외부 깨우기(터치스위치→RST) + 타이머 깨우기(D0→RST, 40초)
//       두 방법을 조합: 평소엔 40초 타이머로 주기 측정,
//       터치스위치로도 즉시 깨울 수 있음
//
// 배선:
//   타이머 깨우기: D0(GPIO16) ↔ RST 연결 (업로드 후 연결)
//   외부 깨우기:   터치스위치 S → RST  (D0↔RST 연결과 OR 관계)
//   ※ 두 경로가 모두 RST로 연결됨 → 어느 쪽이든 깨울 수 있음
//
// 부품: DHT22 D7(GPIO13), 외부LED D5(GPIO14)
// ================================================================
/*
#include "DHT.h"

// ===== [시험 수정 구간] =====
#define DHTPin  13     // D7
#define ledPin  14     // D5
#define SLEEP_US 40000000UL  // 40초
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHT22);

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- 웨이크업 (타이머 40초 or 터치) ---");

  dht.begin();
  pinMode(ledPin, OUTPUT);

  // 측정
  delay(2000);
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 읽기 실패");
    digitalWrite(ledPin, LOW);
  } else {
    Serial.print("온도: "); Serial.print(t, 1); Serial.print(" °C  ");
    Serial.print("습도: "); Serial.print(h, 1); Serial.println(" %");
    // LED 점멸로 측정 완료 표시
    for (int i = 0; i < 3; i++) {
      digitalWrite(ledPin, HIGH); delay(100);
      digitalWrite(ledPin, LOW);  delay(100);
    }
  }

  // ===== [시험 수정 구간: 추가 작업 (전송 등)] =====
  // 여기에 LoRa 전송 등 추가 가능
  // ===== [수정 구간 끝] =====

  Serial.println("→ deepSleep 40초. D0↔RST + 터치스위치→RST 연결 필요.");
  Serial.flush();
  ESP.deepSleep(SLEEP_US);
}

void loop() {}
*/


// ================================================================
// 패턴 E (비활성)
// 용도: 모뎀 수면 (Modem Sleep) — WiFi만 끄고 CPU는 계속 동작
//       WiFi 필요 없는 구간에서 전력 절감
// 인터넷 의존: WiFi 사용 (모뎀 수면 중엔 비활성)
// ================================================================
/*
#include <ESP8266WiFi.h>

// ===== [시험 수정 구간] =====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASS";
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("WiFi 연결 중");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결됨: " + WiFi.localIP().toString());
}

void loop() {
  // 데이터 전송 구간 (WiFi 활성)
  Serial.println("전송 작업 중...");
  delay(1000);

  // 모뎀 수면 (WiFi 끄기)
  WiFi.forceSleepBegin();
  delay(1);  // 반드시 필요
  Serial.println("모뎀 수면 중 (WiFi OFF)...");
  delay(5000);  // 5초 절전

  // 모뎀 깨우기
  WiFi.forceSleepEnd();
  delay(1);  // 반드시 필요
  Serial.println("모뎀 깨어남 (WiFi ON)");

  // 재연결 대기
  while (WiFi.status() != WL_CONNECTED) { delay(200); }
  Serial.println("WiFi 재연결됨");
}
*/
