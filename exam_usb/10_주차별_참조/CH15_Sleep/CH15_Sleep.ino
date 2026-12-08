// ============================================================
// [코드명] CH15_Sleep (통합 참조)
// [패턴]   15장 수면 모드 — 패턴 A(활성) + B~E(비활성 참조)
// [키워드] Deep Sleep, 모뎀 슬립, DHT22, 주기 깨우기, 타이머, 외부 깨우기
// [동작]   부팅→DHT22 N회 측정→deepSleep→자동 재부팅(D0↔RST)
//
// 실기 사용 시: 아래 독립 패턴 폴더를 먼저 열기.
//   A: Deep Sleep, DHT22, 주기 깨우기    → CH15_Sleep_A/CH15_Sleep_A.ino
//   B: Deep Sleep, TMP36, 1회 측정 후 슬립 → CH15_Sleep_B/CH15_Sleep_B.ino
//   C: Deep Sleep, 외부 RST 버튼 깨우기  → CH15_Sleep_C/CH15_Sleep_C.ino
//   D: Deep Sleep, DHT22, 타이머+외부 복합 → CH15_Sleep_D/CH15_Sleep_D.ino
//   E: 모뎀 슬립, WiFi 절전              → CH15_Sleep_E/CH15_Sleep_E.ino
// 이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [물리적 배선 — 패턴 A 기준]
//   DHT22 단품 4핀: VCC→3.3V+10kΩ풀업, DATA→D4(GPIO2), GND→GND
//   D0(GPIO16) → RST  (업로드 후 연결; 업로드 중 반드시 분리)
//
// [Deep Sleep 공통 주의]
//   D0↔RST 배선: 타이머 깨우기 패턴(A/B/D)에서 필수
//               업로드 중 연결 상태면 업로드 실패 → 업로드 후 연결
//   deepSleep(us) 단위는 마이크로초 (1초=1000000, 60초=60000000UL)
//   deepSleep(0): 타이머 없는 무한 슬립 → 외부 RST로만 깨어남
//   deepSleep 후 재부팅 시 항상 setup()부터 다시 실행됨; loop() 미실행
//
// [Deep Sleep vs 모뎀 슬립]
//   Deep Sleep: CPU 완전 정지, WiFi 꺼짐 → 재부팅으로 복귀
//   모뎀 슬립:  CPU 계속 동작, WiFi 모뎀만 꺼짐 → loop() 계속 실행
//
// [시험 조건 변경 → 수정 위치]
//   수면 시간   → SLEEP_US
//   측정 횟수   → MAX_READ
//   DHT22 핀    → DHTPin
//
// [검증] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================

// ===== [1. INCLUDE] =====
#include "DHT.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
// [주의] D0(GPIO16)은 deepSleep 타이머 복귀 전용 → D0↔RST 연결
//        업로드 중에는 D0↔RST 반드시 분리
// [수정] 아래 세 값을 시험 조건에 맞게 변경
#define DHTPin     2           // D4(GPIO2) — 교재 기준 D7(13)이지만 표준은 D4
#define DHTType    DHT22
#define MAX_READ    5          // [수정] N회 측정 후 deepSleep
#define SLEEP_US   30000000UL  // [수정] 30초 (µs 단위; 1초=1000000)
// ===== [수정 구간 끝] =====

// [공통] DHT 객체 초기화
DHT dht(DHTPin, DHTType);


// ===== [3. FUNCTION] =====
// [추가] 필요 시 LoRa 전송 함수 등을 여기에 추가


// ===== [4. SETUP] =====
// 패턴 A (활성): DHT22 N회 측정 후 deepSleep
// [주의] deepSleep 패턴에서 재부팅 후 항상 setup()부터 다시 실행됨
void setup() {
  Serial.begin(115200);
  delay(100);  // [공통] 시리얼 안정화
  Serial.println("\n--- 웨이크업: setup() 시작 ---");
  dht.begin();

  int readingNum = 0;

  // [공통] MAX_READ 횟수만큼 측정 반복
  while (readingNum < MAX_READ) {
    delay(2000);  // [공통] DHT22 최소 샘플링 주기 2초

    float h = dht.readHumidity();
    float t = dht.readTemperature();
    readingNum++;

    if (isnan(h) || isnan(t)) {
      // [주의] NaN 반환 시 센서 배선/풀업저항 확인
      Serial.println("[" + String(readingNum) + "] DHT 센서 읽기 실패 !");
    } else {
      // [예시] 출력: "[1] 온도: 25.3 °C  습도: 60.1 %"
      Serial.print("[" + String(readingNum) + "] ");
      Serial.print("온도: "); Serial.print(t, 1); Serial.print(" °C  ");
      Serial.print("습도: "); Serial.print(h, 1); Serial.println(" %");
    }
  }

  // [공통] deepSleep 진입 전 시리얼 버퍼 비우기
  Serial.println("→ deepSleep " + String(SLEEP_US / 1000000UL) + "초. D0↔RST 연결 필요.");
  Serial.flush();

  // [주의] deepSleep(us) 단위는 마이크로초
  //        SLEEP_US 경과 후 D0→RST 신호로 자동 재부팅됨 → D0↔RST 배선 필수
  ESP.deepSleep(SLEEP_US);
  // [주의] deepSleep 호출 후 아래 코드는 절대 실행되지 않음
}


// ===== [5. LOOP] =====
// [공통] deepSleep 패턴에서 loop()는 호출되지 않음
//        setup()→deepSleep→재부팅→setup() 사이클이 반복됨
void loop() {
  // deepSleep 사용 시 loop()는 실행되지 않음
}


// ================================================================
// 패턴 B (비활성 참조)
// 용도: 타이머 웨이크업 단순 버전
//       setup()에서 TMP36 1회 측정 후 deepSleep(10초)
//       웨이크업마다 1회 측정만 수행
// 부품: TMP36 A0 (또는 DHT22로 교체 가능)
// 배선: D0(GPIO16)↔RST 연결 필수 (업로드 후 연결)
// 독립파일: CH15_Sleep_B/CH15_Sleep_B.ino
//
// void setup() {
//   Serial.begin(115200); delay(100);
//   Serial.println("\n--- 웨이크업 ---");
//   int   raw     = analogRead(A0);           // [수정] 센서 교체 시 변경
//   float voltage = raw * 3.3 / 1023.0;
//   float tempC   = (voltage - 0.5) * 100.0;
//   Serial.print("온도: "); Serial.print(tempC, 1); Serial.println(" °C");
//   Serial.println("→ deepSleep 10초"); Serial.flush();
//   ESP.deepSleep(10000000);                  // [수정] 슬립 시간(µs)
// }
// void loop() {}
// ================================================================


// ================================================================
// 패턴 C (비활성 참조)
// 용도: 외부 깨우기 — deepSleep(0), 버튼→RST로 재부팅
//       D0↔RST 연결 불필요 (타이머 없음)
//       버튼: RST핀↔GND 사이에 연결
// 부품: 외부LED D5(GPIO14), 버튼→RST
// 독립파일: CH15_Sleep_C/CH15_Sleep_C.ino
//
// #define ledPin 14  // D5
// void setup() {
//   Serial.begin(115200); delay(100);
//   Serial.println("\n--- 터치로 깨어남 ---");
//   pinMode(ledPin, OUTPUT);
//   digitalWrite(ledPin, HIGH); delay(2000); digitalWrite(ledPin, LOW);
//   Serial.println("작업 완료. 무한 deepSleep. 터치스위치로 깨우세요.");
//   Serial.flush();
//   ESP.deepSleep(0);  // 무한 슬립 — deepSleep(0)=타이머 없음
// }
// void loop() {}
// ================================================================


// ================================================================
// 패턴 D (비활성 참조)
// 용도: 타이머(D0↔RST, 40초) + 외부(버튼→RST) 복합 깨우기
//       두 경로가 RST로 연결되어 OR 동작
//       [응용] ESP.rtcUserMemoryRead/Write 로 슬립 간 카운트 보존 가능
// 부품: DHT22 D4(GPIO2), 외부LED D5(GPIO14)
// 배선: D0↔RST + 버튼→RST
// 독립파일: CH15_Sleep_D/CH15_Sleep_D.ino
//
// #include "DHT.h"
// #define DHTPin 2   // [수정] D4
// #define ledPin 14  // [수정] D5
// #define SLEEP_US 40000000UL  // [수정] 40초
// DHT dht(DHTPin, DHT22);
// void setup() {
//   Serial.begin(115200); delay(100);
//   Serial.println("\n--- 웨이크업 (타이머 40초 or 터치) ---");
//   dht.begin(); pinMode(ledPin, OUTPUT);
//   delay(2000);
//   float h = dht.readHumidity(), t = dht.readTemperature();
//   if (isnan(h) || isnan(t)) { Serial.println("DHT 읽기 실패"); digitalWrite(ledPin, LOW); }
//   else {
//     Serial.print("온도: "); Serial.print(t, 1); Serial.print(" °C  ");
//     Serial.print("습도: "); Serial.print(h, 1); Serial.println(" %");
//     for (int i = 0; i < 3; i++) { digitalWrite(ledPin, HIGH); delay(100); digitalWrite(ledPin, LOW); delay(100); }
//   }
//   Serial.println("→ deepSleep 40초"); Serial.flush();
//   ESP.deepSleep(SLEEP_US);
// }
// void loop() {}
// ================================================================


// ================================================================
// 패턴 E (비활성 참조)
// 용도: 모뎀 슬립 (Modem Sleep) — WiFi만 끄고 CPU 계속 동작
//       loop()가 계속 실행되며 WiFi ON/OFF를 반복
//       Deep Sleep과 달리 재부팅 없음
// 인터넷 의존: WiFi 사용 (모뎀 슬립 중엔 비활성)
// 독립파일: CH15_Sleep_E/CH15_Sleep_E.ino
//
// #include <ESP8266WiFi.h>
// const char* ssid = "YOUR_SSID";      // [수정]
// const char* password = "YOUR_PASS";  // [수정]
// void setup() {
//   Serial.begin(115200);
//   WiFi.begin(ssid, password);
//   while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
//   Serial.println("\nWiFi 연결됨: " + WiFi.localIP().toString());
// }
// void loop() {
//   Serial.println("전송 작업 중..."); delay(1000);
//   WiFi.forceSleepBegin(); delay(1);  // [주의] delay(1) 필수
//   Serial.println("모뎀 수면 중 (WiFi OFF)..."); delay(5000);
//   WiFi.forceSleepWake(); delay(1);   // [주의] delay(1) 필수
//   Serial.println("모뎀 깨어남 (WiFi ON)");
//   while (WiFi.status() != WL_CONNECTED) { delay(200); }
//   Serial.println("WiFi 재연결됨");
// }
// ================================================================
