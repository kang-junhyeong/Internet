// CH14_LoRa_C.ino — [패턴 C: 수신파싱 게이트웨이 (단방향 수신)]
// 원본: CH14_LoRa.ino 패턴 C
// 활성화 방법: 이 파일 그대로 열어서 업로드
// 수정할 곳: [시험 수정 구간] 검색 — MY_ADDRESS
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// 용도: 엔드노드(B, 패턴 B)가 보낸 메시지를 +RCV 파싱해서 Payload 출력
//       송신 측에는 CH14_LoRa_B.ino (패턴 B) 업로드
// 시리얼 속도: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14)
//
// ============================================================
// [기능 조립 가이드: 수신파싱 게이트웨이]
// 시험 키워드: "수신 출력", "단방향 수신", "+RCV 파싱", "게이트웨이"
//
// [주의] 이 패턴은 콤마 기준 직접 파싱 (c3 째 콤마).
//        데이터에 콤마 포함 시 잘림 → 콤마 포함이면 loraReceive() 함수 사용 권장
//        rxData 비교 전 rxData.trim() 추가 권장
// [결합] LCD 출력: Serial.println(rxData) → lcd.print(rxData.substring(0,16))
// A 보드 역할: 이 보드 (게이트웨이 116) — 수신 출력
// B 보드 역할: CH14_LoRa_B (엔드노드 115) — 주기 송신
// ============================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 이 보드 주소 (게이트웨이)
#define PEER_ADDRESS 115    // [수정] 엔드노드 주소 (참고용, 이 패턴에서 직접 사용 안 함)
#define NETWORK_ID   6      // [수정] 두 보드 동일
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";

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
