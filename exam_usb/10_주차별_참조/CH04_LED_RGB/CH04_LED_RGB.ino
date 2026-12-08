// ============================================================
// CH04_LED_RGB — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: RGB, 0~4, 색 선택 → CH04_LED_RGB_A/CH04_LED_RGB_A.ino
// B: LED ON, LED OFF, 외부 LED → CH04_LED_RGB_B/CH04_LED_RGB_B.ino
// C: MQTT, RGB 구독 → CH04_LED_RGB_C/CH04_LED_RGB_C.ino
// D: millis, 블링크, 주기 → CH04_LED_RGB_D/CH04_LED_RGB_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// [실행 방법] 각 패턴 폴더 참조 (CH04_LED_RGB_A / B / C / D)
// ============================================================

#define rLedPin 13  // R — D7 (GPIO13)
#define gLedPin 15  // G — D8 (GPIO15)
#define bLedPin 16  // B — D0 (GPIO16)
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

#define rLedPin 13  // D7 (GPIO13)
#define gLedPin 15  // D8 (GPIO15)
#define bLedPin 16  // D0 (GPIO16)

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
