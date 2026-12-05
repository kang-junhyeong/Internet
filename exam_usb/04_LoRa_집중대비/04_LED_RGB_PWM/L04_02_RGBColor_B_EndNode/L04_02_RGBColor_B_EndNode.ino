/*
 * ==================================================================
 * 코드명   : L04_02_RGBColor_B_EndNode
 * 분류     : [자체] 교재 실험 4-5 RGBLED_Display() + 14-3 엔드노드 결합
 * 구현 기능: 엔드노드(B, 주소 115). LoRa로 받은 색 이름/번호로 RGB LED 색 표시 후 회신.
 *            OFF/0 끄기 · RED/1 빨강 · GREEN/2 초록 · BLUE/3 파랑 · WHITE/4 백색 (대소문자 무시)
 *            회신: @ACK#<색이름>!  /  0~4 밖 숫자 @ERR#RANGE!  /  모르는 단어 @ERR#UNKNOWN!
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 4주·13주
 * 출처     : original_code/CH04/CH04-05_SerialRGBCtrl_book.txt (RGBLED_Display switch 그대로 구조),
 *            CH14/CH14-05_TxBiDirection_book.txt, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: L04_02_RGBColor_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : (LORA_PROTOCOL §5 "LoRa 단독 결합" — RGB는 교재 핀 D1/D2/D3)
 *            | 장치         | NodeMCU 핀              |
 *            | LoRa TXD     | D6 (GPIO12)             |
 *            | LoRa RXD     | D5 (GPIO14)             |
 *            | LoRa VDD     | 3V3                     |
 *            | RGB R        | D1 (GPIO5) → 220Ω       |
 *            | RGB G        | D2 (GPIO4) → 220Ω       |
 *            | RGB B        | D3 (GPIO0) → 220Ω       |
 *            | RGB 공통(−)  | GND                     |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) RED / 3 / WHITE / OFF
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > 3                                     [수신] 3 (보낸 주소 116, RSSI -40)
 *   [송신] 3                                파란색 LED ON
 *   [수신] @ACK#BLUE! (RSSI -39)            [송신] @ACK#BLUE!
 *   결과: 성공 → BLUE
 *   > PINK                                  [수신] PINK (보낸 주소 116, RSSI -40)
 *   [송신] PINK                             알 수 없는 색
 *   [수신] @ERR#UNKNOWN! (RSSI -39)         [송신] @ERR#UNKNOWN!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, RGB 핀 / [명령 처리] → 색 이름
 * 원본 대비: 교재 4-5는 시리얼 숫자만 → LoRa 수신 + 색 이름 지원 + 범위 검사 + ACK 회신
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D3(GPIO0)은 부팅 시 HIGH여야 함 → 리셋 순간 파랑 LED 쪽이 핀을 LOW로 끌면 부팅 실패 가능
 *            (교재 회로와 동일, 보통 문제 없음. 부팅 안 되면 B선을 잠시 빼고 리셋)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int rLedPin = 5;  // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호
const int gLedPin = 4;  // D2 3색 LED 중 초록색 LED와 연결된 핀 번호
const int bLedPin = 0;  // D3 3색 LED 중 파란색 LED와 연결된 핀 번호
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

// 번호(0~4)에 해당하는 색 이름 — 회신에 사용
String colorName[5] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};

// 교수님 RGBLED_Display() 그대로 구조 (0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
void RGBLED_Display(int Num){
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("LED 끄기");
    break;
    case 1 :
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("빨간색 LED ON");
    break;
    case 2 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("초록색 LED ON");
    break;
    case 3 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("파란색 LED ON");
    break;
    case 4 :
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("백색 LED ON");
    break;
  }
}

// 문자열이 숫자로만 되어 있는지 검사 ("12" → true, "1a" → false)
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s.charAt(i) < '0' || s.charAt(i) > '9') return false;
  }
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// 색 이름/번호 → 0~4 번호로 바꿈. 숫자 범위 밖이면 -2, 모르는 단어면 -1
int colorToNum(String s) {
  s.toUpperCase();
  if (isNumber(s)) {
    int n = s.toInt();
    if (n >= 0 && n <= 4) return n;
    return -2;                       // 범위 오류
  }
  if (s == "OFF")   return 0;
  if (s == "RED")   return 1;
  if (s == "GREEN") return 2;
  if (s == "BLUE")  return 3;
  if (s == "WHITE") return 4;
  return -1;                         // 모르는 색
}
// ===== [명령 처리 끝] =====

// 받은 명령 실행 후 회신
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  int num = colorToNum(rx);
  if (num >= 0) {
    RGBLED_Display(num);
    loraSend(PEER_ADDRESS, "@ACK#" + colorName[num] + "!");
  } else if (num == -2) {
    Serial.println("범위 오류 (0~4)");
    loraSend(PEER_ADDRESS, "@ERR#RANGE!");
  } else {
    Serial.println("알 수 없는 색");
    loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);  // rLED를 출력 설정
  pinMode(gLedPin, OUTPUT);  // gLED를 출력 설정
  pinMode(bLedPin, OUTPUT);  // bLED를 출력 설정
  RGBLED_Display(0);         // 시작은 꺼짐
  loraSetup();               // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
