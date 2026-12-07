// CH04_LED_RGB.ino — LED/RGB 제어 패턴 참조 (4장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요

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

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 시리얼 명령(0~4)으로 RGB LED 색상 제어
//       0=끄기 1=빨강 2=초록 3=파랑 4=백색
//       시리얼 모니터: 115200, Newline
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
