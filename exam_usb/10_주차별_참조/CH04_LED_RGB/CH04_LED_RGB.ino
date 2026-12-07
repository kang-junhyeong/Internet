// ==============================================================
// [CH04 기능 구성표]
// ┌──────────┬─────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                            │ 분리파일     │
// ├──────────┼─────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ 시리얼 숫자 0~4 → RGB 색상 제어                │ _A/          │
// │ 패턴 B   │ "LED ON"/"LED OFF" → 외부 단일 LED 토글        │ _B/          │
// │ 패턴 C   │ MQTT subscribe → RGB (인터넷 필요, 시험장 불가) │ 없음         │
// │ 패턴 D   │ millis 2초 주기 LED 블링크 (비차단)             │ _D/          │
// └──────────┴─────────────────────────────────────────────────┴──────────────┘
// 시험 전략: RGB 색상 제어 → 패턴 A (RGBLED_Display() 함수 재사용 패턴)
//            단일 LED 토글 → 패턴 B  / 비차단 블링크 → 패턴 D
// ==============================================================

// CH04_LED_RGB.ino — LED/RGB 제어 패턴 참조 (4장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [패턴 목록]
//   A  시리얼 명령 0~4 → RGB LED 색상 제어 (활성)
//   B  시리얼 "LED ON"/"LED OFF" → 외부 단일 LED 토글
//   C  MQTT subscribe → RGB 제어 (인터넷 필요 — 시험장 사용 불가)
//   D  millis() 기반 2초 주기 LED 블링크 (비차단)
//
// [시험 조건별 수정 요점]
//   RGB 핀 교재 기본(D1/D2/D3) 사용 중. LoRa와 함께 쓰면 LCD(D1/D2) 충돌
//   → LoRa + LCD + RGB 결합 시 RGB를 D7/D8/D3로 이동 (CH14 패턴 H 참조)
//   단일 LED → RGB: 패턴 B에 RGBLED_Display() 추가
//   digitalWrite → analogWrite: PWM 밝기 제어 (CH07 패턴 참조)
//   명령 문자열 "LED ON" → LoRa 수신: rx == "LED ON" 조건문 그대로 사용

// =====================================================================
// [필기 개념]
// ─ 디지털 출력: pinMode(핀, OUTPUT) → digitalWrite(핀, HIGH/LOW)
// ─ 온보드 LED : D4 (GPIO2) — 부논리! LOW=켜짐, HIGH=꺼짐
//                D0 (GPIO16)도 부논리 온보드 LED
// ─ 외부 LED   : D5 (GPIO14) — 양논리 (HIGH=켜짐)
// ─ RGB LED (캐소드 공통, 220Ω 직렬):
//     R = D1 (GPIO5)
//     G = D2 (GPIO4)
//     B = D3 (GPIO0)  ※ D3(GPIO0)은 부팅 스트래핑 핀 — HIGH 필요
// ─ ESP8266 D-라벨 ↔ GPIO 대응:
//     D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15
// ─ analogWrite 범위: 코어 2.x 기본 0~1023
//   (analogWriteRange(1023) 으로 명시 권장)
// =====================================================================

// ============================================================
// [기능 조립 가이드: RGB LED 색상 제어]
// 시험 키워드: "RGB", "RGBLED_Display", "빨강/초록/파랑", "LED 색상"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   #define rLedPin 5  // D1 — [수정] LoRa+LCD 조합: 13(D7)
//               #define gLedPin 4  // D2 — [수정] LoRa+LCD 조합: 15(D8)
//               #define bLedPin 0  // D3 — 주의: 부팅 스트래핑 HIGH 필요
// [3. FUNCTION] void RGBLED_Display(int Num) { switch(Num) ... }
//               [결합] CH05·CH08·CH14 등에서 그대로 복사 사용
// [4. SETUP]    pinMode(rLedPin, OUTPUT); ... RGBLED_Display(0);
// [5. LOOP]     input = readStringUntil('\n'); RGBLED_Display(input.toInt());
//
// [주의] LoRa(D5/D6) + LCD(D1/D2) 함께 사용 시 RGB 핀:
//   R=D7(GPIO13), G=D8(GPIO15), B=D3(GPIO0) — 과제 14주 구성
// [주의] D8(GPIO15) 부팅 시 LOW 필요 → G를 D8 사용 시 부팅 중 RGB G 켜짐 가능
// [수정 예시] LoRa 수신 명령으로 색 변경:
//   if (rx == "RED") RGBLED_Display(1);
//   else if (rx == "GREEN") RGBLED_Display(2);
//   else if (rx == "BLUE") RGBLED_Display(3);
// ============================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 시리얼 명령(0~4)으로 RGB LED 색상 제어
//       0=끄기 1=빨강 2=초록 3=파랑 4=백색
//       시리얼 모니터: 115200, Newline
// ================================================================
// ================================================================
// [패턴 A 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "시리얼 입력 숫자로 RGB 색상을 제어하라" (기본 RGB 제어)
//   2. LoRa 수신 메시지로 RGB 색상 변경하는 B 보드에서 RGBLED_Display() 재사용
//   3. 터치 카운트에 따라 색 순환 — CH05 패턴 A와 함께 사용
// 활성화 방법: 현재 활성 상태. 다른 패턴 사용 시 이 setup/loop를 /* */ 로 감싸기
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] LoRa 수신 명령으로 색 변경:
//            if (rx == "RED") RGBLED_Display(1);
//            else if (rx == "GREEN") RGBLED_Display(2);
// [수정 예시] RGB 핀 D7/D8/D3으로 이동 (LCD+LoRa 함께 사용 시):
//            #define rLedPin 13  #define gLedPin 15  #define bLedPin 0
// [추가 예시] PWM 밝기 제어로 전환:
//            analogWrite(rLedPin, 128) — 0~1023(코어 2.x 기본)
//            setup에 analogWriteRange(1023) 추가 권장
// ================================================================

// ===== [시험 수정 구간] =====
#define rLedPin 5   // R — D1 (GPIO5)
#define gLedPin 4   // G — D2 (GPIO4)
#define bLedPin 0   // B — D3 (GPIO0)
// ===== [수정 구간 끝] =====

void RGBLED_Display(int Num) {
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
      break;
    case 1:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
      break;
    case 2:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
      break;
    case 3:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
      break;
    case 4:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, HIGH);
      Serial.println("백색 LED ON");
      break;
    default:
      Serial.println("0~4 사이 숫자를 입력하세요");
      break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0); // 초기: 모두 끄기
  Serial.println("시리얼 RGB 제어 준비 완료");
  Serial.println("명령: 0=끄기 1=빨강 2=초록 3=파랑 4=백색");
}

void loop() {
  if (Serial.available() > 0) {
    String inputStr = Serial.readStringUntil('\n');
    inputStr.trim();
    int cmd = inputStr.toInt();
    RGBLED_Display(cmd);
  }
}

// ================================================================
// 패턴 B (비활성)
// 용도: 시리얼 "LED ON" / "LED OFF" 명령으로 외부 단일 LED 토글
//       외부 LED: D5 (GPIO14)
// ================================================================
// ================================================================
// [패턴 B 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "LED ON / LED OFF 문자열 명령으로 단일 LED를 제어하라"
//   2. LoRa 원격 LED 제어에서 명령 문자열이 "LED ON"/"LED OFF"인 경우
//   3. CH14 패턴 D 의 명령 처리 부분 확인용
// 활성화 방법:
//   1. 위 패턴 A setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// [수정 예시] LoRa 수신으로 연동: Serial.readStringUntil() → loraReceive() 로 교체
// [주의] D5(GPIO14)는 LoRa TxPin. LoRa와 함께 쓰면 충돌 → D7(GPIO13)로 변경
// ================================================================
/*
#define ledPin 14  // D5

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("LED ON / LED OFF 입력");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "LED ON") {
      digitalWrite(ledPin, HIGH);
      Serial.println("LED 켜짐");
    } else if (cmd == "LED OFF") {
      digitalWrite(ledPin, LOW);
      Serial.println("LED 꺼짐");
    } else {
      Serial.println("알 수 없는 명령: " + cmd);
    }
  }
}
*/

// ================================================================
// 패턴 C (비활성)
// 용도: MQTT subscribe callback 에서 RGB 제어
//       ※ 인터넷(WiFi + MQTT 브로커) 필요
//       토픽 예: "iot/rgb"  페이로드: "1"~"4" or "0"
//       WiFi·MQTT 설정은 CH03_MQTT 참조
// ================================================================
/*
// ★ 인터넷 의존 — 시험장에서 WiFi 없으면 사용 불가
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASS";
const char* mqttServer = "broker.hivemq.com";
const int   mqttPort   = 1883;
const char* subTopic   = "iot/rgb";
// ===== [수정 구간 끝] =====

#define rLedPin 5
#define gLedPin 4
#define bLedPin 0

WiFiClient   espClient;
PubSubClient client(espClient);

// RGBLED_Display() 함수 — 패턴 A와 동일하게 선언

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("수신 토픽: " + String(topic) + "  페이로드: " + msg);
  int cmd = msg.toInt();
  RGBLED_Display(cmd);
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결됨");

  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    while (!client.connect("ESP8266_RGB")) { delay(500); }
    client.subscribe(subTopic);
    Serial.println("MQTT 구독 완료: " + String(subTopic));
  }
  client.loop();
}
*/

// ================================================================
// 패턴 D (비활성)
// 용도: millis() 기반 2초 주기 LED 블링크 (delay 없이 비차단)
//       외부 LED D5, 온보드 LED D4(부논리) 동시 반전
// ================================================================
/*
#define extLedPin 14  // D5 — 외부 LED (양논리)
#define builtinLed 2  // D4 — 온보드 LED (부논리)

unsigned long prevMillis = 0;
const long    interval   = 2000; // 2초
bool          ledState   = false;

void setup() {
  Serial.begin(115200);
  pinMode(extLedPin, OUTPUT);
  pinMode(builtinLed, OUTPUT);
  digitalWrite(extLedPin, LOW);
  digitalWrite(builtinLed, HIGH); // 부논리 — 초기 꺼짐
}

void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;
    ledState = !ledState;
    digitalWrite(extLedPin, ledState ? HIGH : LOW);
    digitalWrite(builtinLed, ledState ? LOW : HIGH); // 부논리 반전
    Serial.println(ledState ? "LED ON" : "LED OFF");
  }
  // ← 여기서 다른 작업(센서 읽기 등) 병행 가능
}
*/
