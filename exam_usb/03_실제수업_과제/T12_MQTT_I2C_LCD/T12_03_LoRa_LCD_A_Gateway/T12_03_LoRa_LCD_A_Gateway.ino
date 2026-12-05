/*
 * ==================================================================
 * 코드명   : T12_03_LoRa_LCD_A_Gateway
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 12주(1) LoRa 판 (명령측 A: MQTT Text Input 대신 시리얼 → LoRa)
 * 구현 기능: 시리얼 모니터에 "문자열 행 열" (예 koreatech 1 2 / GetTemp 2 3 / clear) 입력 → 엔드노드(B)로 LoRa 전송
 *            B 의 처리 결과 "OK LCD 1R 2C : koreatech" / "ERR ROW 1~2" 를 받아 출력. 3초 안에 응답 없으면 "[타임아웃]"
 * 장/주차  : 14장 LoRa + 10장 I2C / 과제 12주(1) 변형 (MQTT 불가 시험장 대비)
 * 출처     : survey/TASKS.md 12.png ("MQTT 불가 시 시리얼 또는 LoRa 로 수신해 LCD 제어"), LORA_PROTOCOL.md §3·§6,
 *            original_code/CH14 sendData()/AT 설정, original_code/CH14-05 (시리얼 입력 → AT+SEND)
 * 준비 부품: NodeMCU 1, RYLR896 1   (상대 보드: T12_03_LoRa_LCD_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 116(A) / 상대 115(B) / NETWORKID 6
 * 메시지   : A→B "koreatech 1 2", "GetLight 1 0", "clear" (입력 그대로)   /   B→A "OK LCD 1R 2C : koreatech", "ERR <이유>"
 * 입력 예시/예상 출력:
 *   [A 모니터] > koreatech 1 2              [B 모니터] [LoRa] koreatech 1 2 -> LCD 1R 2C : koreatech
 *              [송신] koreatech 1 2                    [송신] OK LCD 1R 2C : koreatech
 *              [수신] OK LCD 1R 2C : koreatech (RSSI -40)
 *   > GetTemp 2 3  → [수신] OK LCD 2R 3C : 24.5°C   (B LCD 2행 3열에 24.5°C — A 모니터에는 ° 가 깨져 보일 수 있음)
 *   > hello 5 1    → [수신] ERR ROW 1~2
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, REPLY_TIMEOUT
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B, LCD 보드)
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long REPLY_TIMEOUT = 3000;   // 응답 대기(ms)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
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
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== LoRa 공통 코드 블록 끝 =====

boolean waitingReply = false;   // 응답 기다리는 중
unsigned long requestTime = 0;  // 요청 보낸 시각

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  loraSetup();
  Serial.println("A(" + String(MY_ADDRESS) + ") 준비. 형식: 문자열 행(1~2) 열(1~16)  예) koreatech 1 2 / GetLight 1 0 / GetTemp 2 3 / GetHumi 1 2 / clear");
}

void loop() {
  // 1) 시리얼 명령 → B 로 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      loraSend(PEER_ADDRESS, cmd);
      waitingReply = true;
      requestTime = millis();
    }
  }

  // 2) B 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx.startsWith("OK")) Serial.println("   → B LCD 표시 완료");
    else if (rx.startsWith("ERR")) Serial.println("   → B 가 거부: " + rx.substring(4));
    waitingReply = false;
  }

  // 3) 타임아웃
  if (waitingReply && millis() - requestTime > REPLY_TIMEOUT) {
    waitingReply = false;
    Serial.println("[타임아웃] B 응답 없음 (B 전원·주소·NETWORKID 확인)");
  }
}
