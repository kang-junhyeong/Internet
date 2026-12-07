// CH14_LoRa_E.ino — [패턴 E: 양방향 게이트웨이 (명령 전송 A 보드)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 수신·처리 측에 CH14_LoRa_D.ino (패턴 D) 업로드
// 시리얼: 115200
// 모니터 줄끝: "새 줄" 권장 (trim() 덕분에 "Both NL&CR"도 가능)
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14)
//
// 원본: CH14_LoRa.ino 패턴 E
// 수정할 곳: [시험 수정 구간] 검색 — MY_ADDRESS, PEER_ADDRESS
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [주의] trim() 없으면 "DHT\r" 가 "DHT"와 불일치 → 반드시 포함
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 GLOBAL]   없음
// [추가 FUNCTION] 없음
// (MY_ADDRESS=116, PEER_ADDRESS=115 — LoRa_Common.ino 의 [시험 수정 구간] 에서 수정)

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa_Common.ino 의 함수 호출
  Serial.println("명령 입력 (예: DHT / LED ON / LED OFF)");
  Serial.println("모니터 줄끝: 새 줄");
}

void loop() {
  // 모니터 → 엔드노드 전송
  while (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();     // [유지 권장] 개행·공백 제거
    if (command.length() == 0) continue;
    Serial.println(command);
    // ===== [시험 수정 구간: 전송] =====
    loraSend(PEER_ADDRESS, command);  // [수정] 명령어 가공 필요 시 여기서 변환
    // ===== [수정 구간 끝] =====
  }
  // 엔드노드 → 수신 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    // ===== [시험 수정 구간: 수신 처리] =====
    Serial.println("----------------------------");
    Serial.println("Rx Data (Payload) : " + rx);
    // [추가 예시] RSSI 출력: Serial.println("RSSI: " + String(rxRSSI));
    // [추가 예시] LCD 출력: lcd.clear(); lcd.setCursor(0,0); lcd.print(rx.substring(0,16));
    Serial.println("----------------------------");
    // ===== [수정 구간 끝] =====
  }
}

// ================================================================
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_E_STANDALONE.ino — 패턴 E 단독 완성 코드
// 시리얼: 115200 / 부품: RYLR896 / 핀: D6(GPIO12)←LoRa TXD, D5(GPIO14)→LoRa RXD

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116
#define PEER_ADDRESS 115
#define NETWORK_ID   6
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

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
  loraSetup();
  Serial.println("명령 입력 (예: DHT / LED ON / LED OFF)");
  Serial.println("모니터 줄끝: 새 줄");
}

void loop() {
  while (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (command.length() == 0) continue;
    Serial.println(command);
    // ===== [시험 수정 구간: 전송] =====
    loraSend(PEER_ADDRESS, command);
    // ===== [수정 구간 끝] =====
  }
  String rx = loraReceive();
  if (rx.length() > 0) {
    // ===== [시험 수정 구간: 수신 처리] =====
    Serial.println("----------------------------");
    Serial.println("Rx Data (Payload) : " + rx);
    Serial.println("----------------------------");
    // ===== [수정 구간 끝] =====
  }
}
*/
