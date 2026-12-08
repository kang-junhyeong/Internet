/*
 * ==================================================================
 * 코드명   : L01_02_Chat
 * 분류     : [자체] 보충 — 교재 실험 14-3 게이트웨이 구조를 양쪽 대칭으로 확장
 * 구현 기능: 시리얼 모니터 창 2개로 두 보드가 대화하는 대칭 채팅
 *            - 두 보드에 같은 코드, MY_ADDRESS / PEER_ADDRESS 만 맞바꿔 업로드
 *            - 입력한 한 줄 → 상대에게 전송, 받은 메시지는 보낸 주소·RSSI·SNR과 함께 출력
 *            ("시리얼 모니터 창 두 개 열어서 보드끼리 대화" 문제의 기본 답)
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작 (교재 p.436~438 실험 14-3 게이트웨이 송신부 + 공통 loraReceive)
 * 준비 부품: NodeMCU 2, RYLR896 2, PC USB 포트 2 (또는 PC 2대)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) (두 보드 동일)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 권장 ("Both NL & CR"도 trim으로 동작)
 * 입력 예시: 안녕 B / hello
 * 예상 출력:
 *   [A 모니터 (116)]                      [B 모니터 (115)]
 *   > hello                               [115 ← 116] hello  (RSSI -40, SNR 11)
 *   [송신] hello                          > hi A
 *   [116 ← 115] hi A  (RSSI -41, SNR 10)  [송신] hi A
 *   (한글도 전송 가능: UTF-8이라 한 글자 3바이트, 최대 240바이트)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → B 보드는 MY_ADDRESS 115, PEER_ADDRESS 116 으로 맞바꿈
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — 같은 코드, A(116→115) / B(115→116), 평문, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================
 * [시험 문제에서 이 코드를 선택하는 상황]
 * - "창 두 개 열어 두 보드가 대화" 형태 문제
 * - 두 보드에 같은 파일을 업로드하되 MY_ADDRESS/PEER_ADDRESS만 맞바꿔 올리는 대칭 구조
 * - 추가 출력 장치(LCD 등) 없이 시리얼 모니터만으로 통신 확인할 때
 *
 * [시험 조건별 수정 방법]
 * 1. A 보드: MY_ADDRESS=116, PEER_ADDRESS=115 (기본값 그대로)
 *    B 보드: MY_ADDRESS=115, PEER_ADDRESS=116 으로 수정 후 각각 업로드
 * 2. 과제 주소 사용 시(예: 1183/1184):
 *    A 보드: MY_ADDRESS=1184, PEER_ADDRESS=1183
 *    B 보드: MY_ADDRESS=1183, PEER_ADDRESS=1184
 * 3. NETWORKID 변경: NETWORK_ID 수정 (두 보드 동일)
 * 4. LCD에 수신 메시지 표시 추가 시:
 *    - 상단에 #include <LiquidCrystal_I2C.h> 추가
 *    - 전역: LiquidCrystal_I2C lcd(0x27, 16, 2);
 *    - setup(): lcd.init(); lcd.backlight();
 *    - loop()의 rx.length() > 0 블록 안에: lcd.clear(); lcd.print(rx); 추가
 *
 * [건드리지 않아도 되는 부분]
 * - sendData(), loraSetup(), loraReceive(), loraSend() 함수 내부
 * - AT 명령 순서
 *
 * [관련 코드]
 * - L01_00_ATConfigCheck.ino — 주소 확인 먼저
 * - L02_01_ReqResp_A_Gateway.ino / _B_EndNode.ino — 명령/응답 구조로 발전
 * ==================================================
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // [수정] 이 보드의 LoRa 주소. A 보드=116, B 보드=115.
                             // [연동 수정] 반드시 상대 보드의 PEER_ADDRESS와 같아야 통신됨.
#define PEER_ADDRESS 115     // [수정] 상대 보드 주소. A 보드→115, B 보드→116.
                             // [연동 수정] 상대 보드의 MY_ADDRESS 값과 반드시 일치.
#define NETWORK_ID   6       // [수정] 두 보드 반드시 동일. 과제 지정 값(6/7/8) 사용.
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

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 = MY_ADDRESS)
  Serial.println("=== LoRa 채팅: 나 " + String(MY_ADDRESS) + " ↔ 상대 " + String(PEER_ADDRESS) + " ===");
  Serial.println("보낼 문장을 입력하고 Enter");
}

void loop() {
  // 1) 받은 메시지 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[" + String(MY_ADDRESS) + " ← " + String(rxAddress) + "] " + rx +
                   "  (RSSI " + String(rxRSSI) + ", SNR " + String(rxSNR) + ")");
    // [추가] LCD에 수신 메시지를 표시해야 하는 경우 여기에 lcd.clear(); lcd.print(rx); 추가
    // LCD 추가 시 전제: include, 전역 선언, setup()의 lcd.init()/backlight() 필요
  }

  // 2) 입력한 문장 전송
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();                      // \r 제거
    if (msg.length() > 0) {
      Serial.println("> " + msg);
      loraSend(PEER_ADDRESS, msg);   // [수정] 특정 주소로 보내야 하면 PEER_ADDRESS → 해당 주소
    }
  }
}
