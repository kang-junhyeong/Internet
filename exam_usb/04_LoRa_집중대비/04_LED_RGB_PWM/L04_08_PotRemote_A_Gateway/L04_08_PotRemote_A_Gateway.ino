/*
 * ==================================================================
 * 코드명   : L04_08_PotRemote_A_Gateway
 * 분류     : [자체] 교재 7장 가변저항→PWM/서보 실습을 LoRa 원격으로 (센서 측 = 게이트웨이)
 * 구현 기능: 게이트웨이(A, 주소 116)에 가변저항(A0). SEND_INTERVAL(500ms)마다 analogRead 하고
 *            지난번 보낸 값과 CHANGE_THRESHOLD(10) 이상 차이 날 때만 "@POT#0~1023!" 을 엔드노드(115)로 전송.
 *            (변하지 않으면 보내지 않음 → 전파 낭비·충돌 방지. 시작 직후 1회는 무조건 전송)
 *            시리얼 모니터에 문자열을 치면 그대로 B로 전송(예: STATUS), B 응답은 그대로 출력.
 * 장/주차  : 14장 LoRa + 6장 아날로그 입력 + 7장 PWM·서보 / 7주·13주
 * 출처     : original_code/CH07/CH07-02_VarR_PWM_LED_lec.txt, CH07/CH07-04_Servo_Lib_lec.txt,
 *            LORA_PROTOCOL.md §3·§5(가변저항 A0)
 * 준비 부품: NodeMCU 1, RYLR896 1, 가변저항(10kΩ) 1   (짝: L04_08_PotRemote_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치              | NodeMCU 핀        |
 *            | LoRa TXD / RXD    | D6 (GPIO12) / D5 (GPIO14) |
 *            | LoRa VDD          | 3V3               |
 *            | 가변저항 양끝     | 3V3 , GND         |
 *            | 가변저항 가운데   | A0                |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (가변저항을 돌림)  /  STATUS (B 현재 값 묻기)
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   가변저항 = 0                            [수신] @POT#0! (보낸 주소 116, RSSI -41)
 *   [송신] @POT#0!                          LED PWM = 0, 서보 = 0도
 *   (돌림) 가변저항 = 517                   [수신] @POT#517! (보낸 주소 116, RSSI -41)
 *   [송신] @POT#517!                        LED PWM = 517, 서보 = 90도
 *   > STATUS                                [수신] STATUS …
 *   [송신] STATUS                           [송신] @STATUS#PWM=517,SERVO=90!
 *   [수신] @STATUS#PWM=517,SERVO=90! (RSSI -40)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 전송 주기, 변화 임계값, 프레임 이름
 * 원본 대비: 강의 [실습 2]·[실습 4]의 "같은 보드에서 가변저항→LED/서보"를 두 보드로 분리 (원본 없음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : NodeMCU A0는 0~3.3V → 0~1023. 가변저항을 5V(Vin)에 물리지 말 것.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int varRPin = A0;                      // 가변저항 핀
const unsigned long SEND_INTERVAL = 500;     // 측정 주기(ms)
const int CHANGE_THRESHOLD = 10;             // 이만큼 이상 바뀌어야 전송 (ADC 떨림 무시)
const String POT_NAME = "POT";               // 프레임 이름 (B 와 같아야 함)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로 — 수정하지 말 것) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 쪽 주소 (loraReceive()가 채움)
int rxRSSI = 0;              // 마지막 수신 신호세기 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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

int getVarR = 0;               // 현재 ADC 값
int lastSentValue = -1000;     // 마지막으로 보낸 값 (처음엔 무조건 보내도록 큰 차이)
unsigned long lastTime = 0;    // 마지막 측정 시각

// B 응답 출력 (STATUS 응답 등)
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
}

void setup() {
  Serial.begin(115200);
  loraSetup();               // LoRa 모듈 설정 (주소 116)
  Serial.println("=== 가변저항 원격 제어 (A 게이트웨이) — 가변저항을 돌려 보세요 ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 500ms마다 가변저항 측정 → 바뀌었을 때만 전송
  if (millis() - lastTime >= SEND_INTERVAL) {
    lastTime = millis();
    getVarR = analogRead(varRPin);                         // 0~1023
    if (abs(getVarR - lastSentValue) >= CHANGE_THRESHOLD) {
      Serial.println("가변저항 = " + String(getVarR));
      loraSend(PEER_ADDRESS, "@" + POT_NAME + "#" + String(getVarR) + "!");
      lastSentValue = getVarR;
    }
  }

  // 시리얼 입력은 그대로 B로 (예: STATUS)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      loraSend(PEER_ADDRESS, cmd);
    }
  }
}
