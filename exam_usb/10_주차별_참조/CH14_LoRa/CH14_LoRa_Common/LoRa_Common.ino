// ============================================================
// [파일명] LoRa_Common.ino (복사용 참조 파일)
// [중요] 이 파일은 직접 업로드하지 말 것. setup()/loop() 없음.
// [용도] 각 패턴 폴더 .ino 파일에 이미 인라인화 완료됨.
//        새 패턴 작성 시 이 파일에서 함수 블록을 복사하여 사용.
// [원본 헤더] 같은 폴더의 LoRa_Common.h (내용 동일)
// ============================================================

// ===== [1. INCLUDE] =====
// 패턴 파일 최상단에 아래 include 추가 필요:
// #include <SoftwareSerial.h>


// ===== [2. GLOBAL] =====
// 패턴 파일에서 #include 앞에 아래 define 필요:
// #define MY_ADDRESS   115    // [수정] 이 보드 주소
// #define PEER_ADDRESS 116    // [수정] 상대방 주소
// #define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;


// ===== [3. FUNCTION] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집 (교수님 원본 — 수정 금지)
// 입력: command(보낼 AT 명령), timeout(대기 시간ms), debug(시리얼 출력 여부)
// 반환: 모듈 응답 문자열
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);           // LoRa 모듈에 AT 명령 전송
  long int time = millis();         // 현재 시각 기록
  while ((time + timeout) > millis()) { // timeout(ms) 동안 반복
    while (Serial2.available()) {   // 모듈로부터 응답이 있으면
      char c = Serial2.read();      // 한 글자씩 읽기
      response += c;                // 응답 문자열에 누적
    }
  }
  if (debug) Serial.print(response); // debug=true면 시리얼 모니터에 출력
  return response;
}

// [공통] LoRa 초기 설정 — AT 명령 순서 고정, 수정 금지
// 호출: setup() 내에서 한 번 호출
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

// [공통] 상대방에게 문자열 전송
// 입력: toAddr(상대 주소), msg(보낼 문자열)
// [예시] loraSend(116, "Hello") → "AT+SEND=116,5,Hello\r\n"
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// [공통] +RCV 수신 → payload 반환
// 반환: 수신된 데이터 문자열. 수신 없거나 +OK/+ERR이면 "" 반환
// 길이 필드 기반 → 데이터에 콤마가 있어도 안전
// [예시] "+RCV=115,5,Hello,-45,8" → "Hello"
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');           // 첫 번째 콤마 위치 → 송신자 주소 끝
  int c2  = rcvString.indexOf(',', c1 + 1);  // 두 번째 콤마 위치 → 길이 끝
  rxAddress = rcvString.substring(5, c1).toInt();         // 송신자 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();      // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len); // 실제 데이터
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
