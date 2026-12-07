// CH14_LoRa_E.ino — [패턴 E: 양방향 게이트웨이 (명령 전송 A 보드)]
// 원본: CH14_LoRa.ino 패턴 E
// 활성화 방법: 이 파일 그대로 열어서 업로드
// 수정할 곳: [시험 수정 구간] 검색 — MY_ADDRESS, PEER_ADDRESS
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// 용도: 모니터 한 줄 입력 → 엔드노드(B, 패턴 D)로 전송, 응답 출력
//       수신·처리 측에는 CH14_LoRa_D.ino (패턴 D) 업로드
// 시리얼 속도: 115200
// 모니터 줄끝: "새 줄" 권장 (trim() 덕분에 "Both NL&CR"도 가능)
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14)
//
// ============================================================
// [기능 조립 가이드: 양방향 게이트웨이 (A 보드)]
// 시험 키워드: "A 보드 명령 전송", "창 2개 띄워 서로 통신", "게이트웨이 역할"
//
// [수정 조건] MY_ADDRESS(=116), PEER_ADDRESS(=115), 응답 출력 형식
// [주의] trim() 없으면 "DHT\r" 가 "DHT"와 불일치 → 반드시 포함
// A 보드 역할: 이 보드 (명령 입력·전송·응답 출력, 게이트웨이 116)
// B 보드 역할: CH14_LoRa_D (명령 처리·응답, 엔드노드 115)
// [결합] 응답 LCD 출력:
//   #include <LiquidCrystal_I2C.h>  LiquidCrystal_I2C lcd(0x27,16,2);
//   SETUP: lcd.init(); lcd.backlight();
//   LOOP 수신 후: lcd.clear(); lcd.setCursor(0,0); lcd.print(rx.substring(0,16));
// [결합] 타임아웃 추가: CH14_LoRa_F 의 waiting/sendTime/REPLY_TIMEOUT 구조 복사
// ============================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 이 보드 주소 (게이트웨이)
#define PEER_ADDRESS 115    // [수정] 엔드노드 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;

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
