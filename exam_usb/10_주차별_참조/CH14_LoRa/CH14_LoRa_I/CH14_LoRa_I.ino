// CH14_LoRa_I.ino — [패턴 I: 과제14 게이트웨이 1184 (터치카운트+reset)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 표시 측에 CH14_LoRa_H.ino (패턴 H, 주소 1183) 업로드
// 시리얼: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈, 터치스위치
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14), TOUCH_PIN=D4(GPIO2)
// 예상 출력: 터치 시 "카운트: N" / reset 시 "reset 전송"
//
// 원본: CH14_LoRa.ino 패턴 I
// 수정할 곳: [시험 수정 구간] 검색 — MY_ADDRESS, PEER_ADDRESS, TOUCH_PIN
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [주의] TOUCH_PIN=D4(GPIO2) 부팅시 HIGH 필요 (터치=LOW 출력 센서와 호환)
//        delay(50)은 디바운스 최소화용
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 GLOBAL]   TOUCH_PIN, int count, bool lastTouch
// [추가 FUNCTION] 없음
// (MY_ADDRESS=1184, PEER_ADDRESS=1183 — LoRa_Common.ino 의 [시험 수정 구간] 에서 수정)

// ===== [시험 수정 구간: 핀·주소] =====
// MY_ADDRESS / PEER_ADDRESS / NETWORK_ID 는 LoRa_Common.ino 의 [시험 수정 구간] 에서 수정
// (기본값: MY_ADDRESS=115 → 과제14: MY_ADDRESS=1184, PEER_ADDRESS=1183)
#define TOUCH_PIN 2         // D4(GPIO2). [수정] 다른 핀으로 변경 시 GPIO 번호 사용
// ===== [수정 구간 끝] =====

int count = 0;
bool lastTouch = false;

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);   // 터치센서 자체 출력 → INPUT (INPUT_PULLUP 아님)
  loraSetup();                 // LoRa_Common.ino 의 함수 호출
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}

void loop() {
  // 터치 상승 엣지 감지 (뗄 때 카운트)
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);  // 터치 시 LOW (센서 사양 확인)
  // ===== [시험 수정 구간: 터치 감지 조건] =====
  if (!nowTouch && lastTouch) {   // [수정] 뗄 때 카운트. "누를 때"면: if (nowTouch && !lastTouch)
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  // ===== [수정 구간 끝] =====
  lastTouch = nowTouch;

  // 모니터에서 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: reset 명령] =====
    if (cmd == "reset") {        // [수정] reset 명령어 변경 가능. 패턴 H 의 rx == "reset" 과 일치시킬 것
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
    // ===== [수정 구간 끝] =====
  }

  // 엔드노드 응답 확인 (옵션)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);   // 터치 디바운스 최소화. 인터럽트 방식으로 대체 시 제거 가능
}

// ================================================================
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_I_STANDALONE.ino — 패턴 I 단독 완성 코드
// 시리얼: 115200 / 부품: RYLR896, 터치스위치
// 핀: D6(GPIO12)←LoRa TXD, D5(GPIO14)→LoRa RXD, TOUCH=D4(GPIO2)

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184
#define PEER_ADDRESS 1183
#define NETWORK_ID   6
#define TOUCH_PIN 2
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

int count = 0;
bool lastTouch = false;

String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  loraSetup();
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}

void loop() {
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);
  // ===== [시험 수정 구간: 터치 감지 조건] =====
  if (!nowTouch && lastTouch) {
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  // ===== [수정 구간 끝] =====
  lastTouch = nowTouch;

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: reset 명령] =====
    if (cmd == "reset") {
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
    // ===== [수정 구간 끝] =====
  }

  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);
}
*/
