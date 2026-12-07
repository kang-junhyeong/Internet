// CH14_LoRa_C.ino — [패턴 C: 수신파싱 게이트웨이 (단방향 수신)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 송신 측에 CH14_LoRa_B.ino (패턴 B) 업로드
// 시리얼: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14)
//
// 원본: CH14_LoRa.ino 패턴 C
// 수정할 곳: [시험 수정 구간] 검색 — MY_ADDRESS, 수신 처리
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [주의] 이 패턴은 콤마 기준 직접 파싱 (c3 째 콤마).
//        데이터에 콤마 포함 시 잘림 → 콤마 포함이면 loraReceive() 함수 사용 권장
//        rxData 비교 전 rxData.trim() 추가 권장
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 GLOBAL]   없음
// [추가 FUNCTION] 없음
// (MY_ADDRESS=116, PEER_ADDRESS=115 — LoRa_Common.ino 의 [시험 수정 구간] 에서 수정)

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa_Common.ino 의 함수 호출
}

void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      // ===== [시험 수정 구간: 수신 처리] =====
      // [수정] 아래 Serial.println을 lcd.print 등으로 교체
      rxData.trim();   // [권장] 개행 문자 제거 — trim() 없으면 비교 오류 가능
      Serial.println("송신자 주소 : " + TxAddress);
      Serial.println("Rx Data (Payload) : " + rxData);
      // [추가 예시] 조건별 처리: if (rxData.startsWith("TEMP:")) { ... }
      // ===== [수정 구간 끝] =====
      Serial.println("----------------------------");
    }
  }
}

// ================================================================
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_C_STANDALONE.ino — 패턴 C 단독 완성 코드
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
}

void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      // ===== [시험 수정 구간: 수신 처리] =====
      rxData.trim();
      Serial.println("송신자 주소 : " + TxAddress);
      Serial.println("Rx Data (Payload) : " + rxData);
      // ===== [수정 구간 끝] =====
      Serial.println("----------------------------");
    }
  }
}
*/
