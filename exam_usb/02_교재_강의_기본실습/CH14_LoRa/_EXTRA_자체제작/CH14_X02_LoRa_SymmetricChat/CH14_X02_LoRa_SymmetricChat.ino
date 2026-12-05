/*
 * ==================================================================
 * 코드명   : CH14_X02_LoRa_SymmetricChat
 * 분류     : [자체] 보충 — 시리얼 모니터 두 개로 하는 LoRa 양방향 채팅 (수업 14-3 게이트웨이 구조 응용)
 * 구현 기능: 두 보드에 "같은 코드"를 올리고 수정 구간의 MY_ADDRESS / PEER_ADDRESS 만 서로 바꿔 줌.
 *            시리얼 모니터에 한 줄 입력 → AT+SEND=PEER,길이,문장 송신 → 상대 모니터에
 *            "[수신] 문장  (RSSI -40, SNR 11, 보낸 주소 115)" 출력. 콤마가 들어간 문장도 길이 필드로 정확히 분리.
 * 장/주차  : 14장 LoRa / 13주 (보충)
 * 출처     : 자체 제작. 구조 근거: 교재 실험 14-3 게이트웨이(CH14_06), +RCV 형식 survey/CH14_LoRa.md §8~9
 * 준비 부품: NodeMCU 2, RYLR896 2 (각 보드 PC USB 연결, 시리얼 모니터 2개)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)  (두 보드 동일)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR" (trim()으로 둘 다 됨)
 * 입력 예시: 안녕 / HELLO, WORLD / AT+ADDRESS?  (AT로 시작하면 모듈에 직접 전달 — RAW_AT 설정)
 * 예상 출력: (내 창)   [송신 → 116] HELLO, WORLD
 *                      (+OK)
 *            (상대 창) [수신] HELLO, WORLD  (RSSI -38, SNR 12, 보낸 주소 115)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → MY_ADDRESS, PEER_ADDRESS (보드 A: 115/116, 보드 B: 116/115)
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 (모듈 TXD)
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 (모듈 RXD)
SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

// ===== [시험 수정 구간] =====
const String MY_ADDRESS   = "115";        // 보드 A: "115"  /  보드 B: "116"
const String PEER_ADDRESS = "116";        // 보드 A: "116"  /  보드 B: "115"   (0 = 전체 브로드캐스트)
const String NETWORK_ID   = "6";          // 두 보드 같게
const String BAND         = "920900000";  // 두 보드 같게
const String PARAMETER    = "10,7,1,7";   // 두 보드 같게
const bool   RAW_AT       = true;         // true: "AT"로 시작하는 줄은 채팅이 아니라 AT 명령으로 모듈에 전달
const bool   SHOW_OK      = true;         // true: 송신 후 모듈의 +OK 응답 표시
// ===== [수정 구간 끝] =====

#define DEBUG true // LoRa 응답 디버깅 용도
String rcvString = ""; // LoRa 모듈로부터 수신된 문자열

// AT 명령을 보내고 timeout(ms) 동안 응답을 모아 반환 (수업 코드와 같은 함수)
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
  if (debug) {
    Serial.print(response);
  }
  return response;
}

// 초기화: 수정 구간 값으로 LoRa 설정
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  delay(300);
  Serial.println();
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=" + PARAMETER + "\r\n", 300, DEBUG);
  sendData("AT+BAND=" + BAND + "\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + MY_ADDRESS + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + NETWORK_ID + "\r\n", 300, DEBUG);
  Serial.println("LoRa Chat Ready !!  내 주소 " + MY_ADDRESS + " → 상대 " + PEER_ADDRESS);
  Serial.println("문장을 입력하고 Enter (최대 240바이트, 한글 1자 = 3바이트)");
}

// +ERR 코드 뜻 (강의 p.23 / 교재 p.417)
String errMeaning(String line) {
  int code = line.substring(line.indexOf("=") + 1).toInt(); // "+ERR=13" → 13
  if (code == 1)  return "명령 끝 \\r\\n 없음";
  if (code == 2)  return "명령이 AT로 시작 안 함";
  if (code == 3)  return "'=' 없음";
  if (code == 4)  return "알 수 없는 명령";
  if (code == 10) return "TX 시간 초과";
  if (code == 11) return "RX 시간 초과";
  if (code == 12) return "CRC 오류";
  if (code == 13) return "240바이트 초과";
  if (code == 15) return "알 수 없는 오류";
  return "";
}

// +RCV=주소,길이,데이터,RSSI,SNR 를 길이 필드로 파싱해서 출력 (데이터 안 콤마 안전)
void printRCV(String line) {
  int fstCommaPosi = line.indexOf(",");                          // 첫번째 콤마
  int sndCommaPosi = line.indexOf(",", fstCommaPosi + 1);        // 두번째 콤마
  if (fstCommaPosi < 0 || sndCommaPosi < 0) {
    Serial.println("[수신 형식 오류] " + line);
    return;
  }
  String TxAddress  = line.substring(line.indexOf("=") + 1, fstCommaPosi);
  String dataLength = line.substring(fstCommaPosi + 1, sndCommaPosi);
  int len = dataLength.toInt();

  int dataStart = sndCommaPosi + 1;
  int dataEnd   = dataStart + len;                 // 길이만큼 자르기
  int snrComma  = line.lastIndexOf(",");           // 마지막 콤마 (SNR 앞)
  int rssiComma = line.lastIndexOf(",", snrComma - 1); // 끝에서 두번째 콤마 (RSSI 앞)
  if (rssiComma <= sndCommaPosi) {                 // 콤마가 4개 미만 → 형식 오류
    Serial.println("[수신 형식 오류] " + line);
    return;
  }
  if (dataEnd > rssiComma) dataEnd = rssiComma;    // 길이가 이상하면 뒤에서 두번째 콤마로 대체

  String rxData = line.substring(dataStart, dataEnd);
  String rssi   = line.substring(rssiComma + 1, snrComma);
  String snr    = line.substring(snrComma + 1);
  rxData.trim();                                   // 상대가 \r 섞어 보냈을 때 대비
  rssi.trim();
  snr.trim();

  Serial.println("[수신] " + rxData + "  (RSSI " + rssi + ", SNR " + snr + ", 보낸 주소 " + TxAddress + ")");
}

// 반복: 모니터 입력 → 송신 / LoRa 수신 → 출력
void loop() {
  // 1) 시리얼 모니터 → LoRa
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();                                   // '\r' 제거 (줄 끝 설정 무관)
    if (msg.length() > 0) {
      if (RAW_AT && msg.startsWith("AT")) {       // AT 명령 직접 전달
        Serial.println(">> " + msg);
        Serial2.print(msg + "\r\n");
      } else if (msg.length() > 240) {
        Serial.println("[송신 안 함] 240바이트 초과 (" + String(msg.length()) + ")");
      } else {
        Serial2.print("AT+SEND=" + PEER_ADDRESS + "," + String(msg.length()) + "," + msg + "\r\n");
        Serial.println("[송신 → " + PEER_ADDRESS + "] " + msg);
      }
    }
  }

  // 2) LoRa → 시리얼 모니터
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    rcvString.trim();                             // 끝의 '\r' 제거
    if (rcvString.length() == 0) return;

    if (rcvString.startsWith("+RCV=")) {
      printRCV(rcvString);
    } else if (rcvString.startsWith("+OK")) {
      if (SHOW_OK) Serial.println("  (+OK)");
    } else if (rcvString.startsWith("+ERR")) {
      Serial.println("[오류] " + rcvString + "  " + errMeaning(rcvString));
    } else {
      Serial.println(rcvString);                  // +ADDRESS=115 등 조회 응답
    }
  }
}
