/*
 * ==================================================================
 * 코드명   : L01_00_ATConfigCheck
 * 분류     : [자체] 보충 — 교재 실험 14-1(AT 커맨드 설정) 확장
 * 구현 기능: (1) 설정 적용(선택) → (2) RYLR896 설정값 전부 조회해 표로 출력
 *            (VER, ADDRESS, NETWORKID, BAND, PARAMETER, IPR, CRFOP, MODE)
 *            (3) 이후 "?" 입력 시 다시 조회, "AT..." 입력 시 모듈로 그대로 전달
 *            → 시험장에서 두 보드에 각각 올려 배선·주소·NETWORKID 먼저 확인
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작. AT 명령표 = survey/CH14_LoRa.md §8 (강의 p.14~23, 교재 p.413~417)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14), NRST·NC 미연결
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR" (둘 다 동작)
 * 입력 예시: ?            (설정 다시 조회)
 *            AT+ADDRESS?  (임의 AT 명령 직접 전달)
 * 예상 출력: (A 보드 = 116 으로 올렸을 때)
 *   +OK ... LoRa Ready !!            ← APPLY_CONFIG true 일 때 설정 응답
 *   ====== RYLR896 설정 조회 ======
 *   AT 연결     : +OK              → OK
 *   펌웨어      : +VER=RYLR89C_V1.2.7
 *   주소        : +ADDRESS=116     → OK (기대값 116)
 *   네트워크ID  : +NETWORK=6       → OK (기대값 6)   ※ 응답 이름이 NETWORK
 *   주파수      : +BAND=920900000  → OK (기대값 920900000)
 *   RF 파라미터 : +PARAMETER=10,7,1,7 → OK (기대값 10,7,1,7)
 *   UART 속도   : +IPR=115200
 *   RF 출력     : +CRFOP=15
 *   모드        : +MODE=0
 *   ===============================
 *   (응답이 비어 있으면 "[응답 없음]" → 배선 TXD→D6, RXD→D5, 3.3V 확인)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → MY_ADDRESS(A=116 / B=115), NETWORK_ID, APPLY_CONFIG
 * 원본 대비: 자체 제작 (교수님 sendData() 그대로 사용, 조회 명령 "?" 추가)
 * A/B 대조 : A/B 프로토콜 대조 완료 — 단독 스케치(양쪽 보드에 각각 업로드, MY_ADDRESS만 다르게) — 주소 116/115, NETWORKID 6 확인용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A 보드 116 / B 보드 115)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (이 스케치에서는 표시용)
#define NETWORK_ID   6       // 두 보드 동일
#define APPLY_CONFIG true    // true: 먼저 loraSetup()으로 설정 후 조회 / false: 조회만 (현재 모듈 값 그대로)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 모든 LoRa 스케치 동일) =====
#include <SoftwareSerial.h>          // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                     // D6(GPIO12) ← LoRa TXD
#define TxPin 14                     // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);  // LoRa 모듈용 소프트웨어 시리얼 객체
#define DEBUG true                   // true: AT 응답(+OK 등)을 시리얼 모니터에 출력
String rcvString = "";               // LoRa 모듈에서 받은 한 줄
int rxAddress = 0;                   // 마지막으로 받은 메시지의 보낸 쪽 주소
int rxRSSI = 0;                      // 마지막 수신 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;                       // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";              // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);            // LoRa 모듈에 커맨드 전송
  long int time = millis();          // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {    // 수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read();       // 버퍼에서 1바이트 읽어오기
      response += c;                 // 응답 문자열 만들기
    }
  }
  if (debug) {                       // 디버그가 참이면
    Serial.print(response);          // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;                   // 응답 문자열 반환
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기 (교재 300~500ms). 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전 (교수님 원본은 세 번째 콤마 기준 → 데이터에 콤마 있으면 잘림)
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소 (전역 int)
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  // RSSI, SNR (필요 시)
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== 공통 코드 블록 끝 =====

// 조회 명령 하나를 보내고 결과를 한 줄로 출력. expect가 ""이 아니면 기대값과 비교
void queryAndPrint(String label, String cmd, String expect) {
  String res = sendData(cmd + "\r\n", 300, false);   // 화면 출력은 아래에서 직접
  res.trim();                                         // 앞뒤 \r\n 제거
  Serial.print(label + " : ");
  if (res.length() == 0) {
    Serial.println("[응답 없음] 배선(TXD→D6, RXD→D5)·3.3V·115200 확인");
    return;
  }
  Serial.print(res);
  if (expect.length() > 0) {
    if (res.indexOf(expect) >= 0) Serial.print("   → OK (기대값 " + expect + ")");
    else                          Serial.print("   → [불일치] 기대값 " + expect);
  }
  Serial.println();
}

// 설정값 전체 조회 (survey §8 AT 명령표의 조회(?) 명령)
void showConfig() {
  Serial.println();
  Serial.println("====== RYLR896 설정 조회 ======");
  queryAndPrint("AT 연결    ", "AT", "+OK");
  queryAndPrint("펌웨어     ", "AT+VER?", "");
  queryAndPrint("주소       ", "AT+ADDRESS?", String(MY_ADDRESS));
  queryAndPrint("네트워크ID ", "AT+NETWORKID?", String(NETWORK_ID));   // 응답은 +NETWORK=6
  queryAndPrint("주파수     ", "AT+BAND?", "920900000");
  queryAndPrint("RF 파라미터", "AT+PARAMETER?", "10,7,1,7");
  queryAndPrint("UART 속도  ", "AT+IPR?", "");
  queryAndPrint("RF 출력    ", "AT+CRFOP?", "");
  queryAndPrint("모드       ", "AT+MODE?", "");
  Serial.println("===============================");
  Serial.println("상대 보드 주소(PEER) = " + String(PEER_ADDRESS) + " / 두 보드 BAND·PARAMETER·NETWORKID 같아야 통신");
  Serial.println("입력: ?  → 다시 조회,  AT...  → 모듈로 직접 전달");
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  if (APPLY_CONFIG) {
    loraSetup();                     // 교수님 순서로 설정 (Serial2.begin 포함)
  } else {
    Serial2.begin(115200);           // 설정 없이 조회만
  }
  showConfig();
}

void loop() {
  // 모듈에서 오는 문자(+RCV 등)는 그대로 화면에 출력
  while (Serial2.available()) {
    Serial.write(Serial2.read());
  }
  // 시리얼 모니터 입력 처리
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();                      // \r 제거 → 줄끝 설정과 무관하게 동작
    if (cmd.length() == 0) return;
    if (cmd == "?") {
      showConfig();
    } else {
      Serial.println("> " + cmd);
      sendData(cmd + "\r\n", 500, DEBUG);   // AT 명령 직접 전달 (응답 출력)
    }
  }
}
