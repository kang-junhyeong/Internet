// ============================================================
// CH15_Sleep — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: Deep Sleep, DHT22, 주기 깨우기 → CH15_Sleep_A/CH15_Sleep_A.ino
// B: Deep Sleep, 타이머, 재부팅 → CH15_Sleep_B/CH15_Sleep_B.ino
// C: Deep Sleep, 외부 깨움, 버튼 → CH15_Sleep_C/CH15_Sleep_C.ino
// D: Deep Sleep, RTC 메모리, 센서 → CH15_Sleep_D/CH15_Sleep_D.ino
// E: 모뎀 슬립, WiFi 절전 → CH15_Sleep_E/CH15_Sleep_E.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// ============================================================

#include "DHT.h"

// ===== [시험 수정 구간] =====
// [주의] D0은 DeepSleep 복귀용(D0↔RST), RGB B 사용 불가
#define DHTPin     2           // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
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
// 부품: DHT22 D4(GPIO2), 외부LED D5(GPIO14)
// ================================================================
/*
#include "DHT.h"

// ===== [시험 수정 구간] =====
// [주의] D0은 DeepSleep 복귀용(D0↔RST), RGB B 사용 불가
#define DHTPin  2      // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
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
