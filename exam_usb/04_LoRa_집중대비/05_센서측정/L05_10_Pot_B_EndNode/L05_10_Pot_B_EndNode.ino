/*
 * ==================================================================
 * 코드명   : L05_10_Pot_B_EndNode
 * 분류     : [자체] LoRa 가변저항 값 주기 전송 + 변화 시 전송 + 요청 응답 (교재 실험 6-4 응용)
 * 구현 기능: 엔드노드(115). A0 가변저항 ADC(0~1023)를
 *              ① POT_INTERVAL 마다 "@POT#512!" 푸시 (0이면 끔)
 *              ② 직전 전송값과 POT_DELTA 이상 차이 나면 즉시 푸시 (0이면 끔)
 *              ③ A의 "POT" 요청에 회신
 *            A가 "@INT#2000!" 보내면 주기 변경, "@DELTA#30!" 보내면 변화 기준 변경 → "@ACK#INT=2000!" 회신
 * 장/주차  : 14장 LoRa + 6장 아날로그 입력 / 6·14주
 * 출처     : 자체 제작 (근거: original_code/CH06/CH06-02_VarR_book.txt, CH14-05_TxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1, 가변저항(10kΩ) 1 (짝: L05_10_Pot_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            가변저항 양끝 3V3·GND, 가운데(와이퍼) A0
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (가변저항 돌림)  /  [A 모니터] POT  /  INT 2  /  DELTA 30
 * 예상 출력: [B 모니터] ADC 값 : 512 ===> input voltage : 1651 mV
 *                       [송신] @POT#512!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, 전송 주기, 변화 기준
 * 원본 대비: 자체 제작 (교재 getVarR, voltage_mV 계산식 사용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
const int varRPin = A0;                 // 가변저항 (교재 변수명)
unsigned long POT_INTERVAL = 5000;      // 주기 전송 간격(ms), 0=끔. LoRa 특성상 1000 이상 권장
int POT_DELTA = 30;                     // 이만큼 변하면 즉시 전송, 0=끔
const unsigned long CHECK_MS = 200;     // 변화 검사 간격(ms)
String CMD_POT = "POT";
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// 요청 해석 (B측): "@GET#TEMP!" / "TEMP" / "GET TEMP" / "temp" → "TEMP"
//   GET 이외 프레임(@SET#28! 등)은 명령 이름("SET")을 반환, 값은 frameVal 에 남음
String requestItem(String rx) {
  rx.trim();
  if (parseFrame(rx)) {
    String c = frameCmd;
    c.toUpperCase();
    if (c == "GET") {
      String v = frameVal;
      v.toUpperCase();
      return v;
    }
    return c;
  }
  frameVal = "";
  rx.toUpperCase();
  if (rx.startsWith("GET ")) {     // "GET TEMP" 평문도 허용
    rx = rx.substring(4);
    rx.trim();
  }
  return rx;
}

int lastSentValue = -1000;       // 마지막으로 보낸 값
unsigned long lastSendTime = 0;  // 마지막 전송 시각
unsigned long lastCheckTime = 0; // 마지막 검사 시각

// 가변저항 읽고 출력 (교재 6-4 계산식)
int readPot() {
  int getVarR = analogRead(varRPin);
  int voltage_mV = getVarR * 3300 / 1023;
  Serial.println("ADC 값 : " + String(getVarR) + " ===> input voltage : " + String(voltage_mV) + " mV");
  return getVarR;
}

// 값 전송 + 기록
void sendPot(int v) {
  loraSend(PEER_ADDRESS, makeFrame(CMD_POT, String(v)));
  lastSentValue = v;
  lastSendTime = millis();
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("L05_10 B: 가변저항 주기 " + String(POT_INTERVAL) + "ms, 변화기준 " + String(POT_DELTA));
}

void loop() {
  if (POT_INTERVAL > 0 && millis() - lastSendTime >= POT_INTERVAL) {        // ① 주기 전송
    sendPot(readPot());
  }
  if (POT_DELTA > 0 && millis() - lastCheckTime >= CHECK_MS) {              // ② 변화 시 전송
    lastCheckTime = millis();
    int v = analogRead(varRPin);
    if (abs(v - lastSentValue) >= POT_DELTA && millis() - lastSendTime >= 1000) {   // 최소 1초 간격
      Serial.println("값 변화 감지");
      sendPot(readPot());
    }
  }

  String rx = loraReceive();                                                 // ③ 요청/설정
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    String item = requestItem(rx);
    if (item == CMD_POT) {
      sendPot(readPot());
    } else if (item == "INT") {
      POT_INTERVAL = frameVal.toInt();
      loraSend(PEER_ADDRESS, makeFrame("ACK", "INT=" + String(POT_INTERVAL)));
    } else if (item == "DELTA") {
      POT_DELTA = frameVal.toInt();
      loraSend(PEER_ADDRESS, makeFrame("ACK", "DELTA=" + String(POT_DELTA)));
    } else {
      loraSend(PEER_ADDRESS, makeFrame("ERR", "UNKNOWN"));
    }
  }
}
