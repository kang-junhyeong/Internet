/*
 * ==================================================================
 * 코드명   : L05_06_TMP36_B_EndNode
 * 분류     : [자체] LoRa TMP36 온도 요청/응답 (교재 실험 6-1 공식 사용)
 * 구현 기능: 엔드노드(115). "TMP36"(또는 "TEMP") 요청 → A0 를 SAMPLES 번 읽어 평균,
 *            V = adc*3.3/1023, T = V*100 - 50 으로 환산해 "@TMP36#23.1!" 회신 (요청한 이름 그대로 되돌림)
 *            "RAW" 요청 → "@RAW#226,0.729!" (ADC값, 전압V) — 배선 점검용
 * 장/주차  : 14장 LoRa + 6장 아날로그 입력 / 6·14주
 * 출처     : 자체 제작 (근거: original_code/CH06/CH06-01_TMP36_book.txt, CH14-05_TxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1, TMP36 1 (짝: L05_06_TMP36_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            TMP36 (평평한 면을 보고 왼쪽부터) +Vs-3V3, Vout-A0, GND-GND  ※ 거꾸로 꽂으면 뜨거워짐
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" — B 모니터 입력은 로컬 테스트(송신 안 함)
 * 입력 예시: [A 모니터] TMP36
 * 예상 출력: [B 모니터] [수신] @GET#TMP36! (from 116, RSSI -40)
 *                       TMP36: adc=226 V=0.729 T=22.9C
 *                       [송신] @TMP36#22.9!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, 평균 횟수, 기준전압
 * 원본 대비: 자체 제작 (교재 공식 그대로, 평균 처리 추가)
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
const int tmp36TempPin = A0; // TMP36 Vout (교재 변수명)
const float VREF = 3.3;      // 교재 공식 기준전압 (V)
const int SAMPLES = 10;      // 평균 낼 측정 횟수 (1이면 교재와 동일)
const int DECIMALS = 1;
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

int lastAdc = 0;             // 마지막 평균 ADC 값
float lastVoltage = 0;       // 마지막 전압(V)

// TMP36 온도 (교재 실험 6-1: voltage = adc*3.3/1023, tempC = voltage*100 - 50)
float readTMP36() {
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(tmp36TempPin);
    delay(5);
  }
  lastAdc = sum / SAMPLES;
  lastVoltage = lastAdc * VREF / 1023.0;
  float tempC = lastVoltage * 100 - 50;
  Serial.println("TMP36: adc=" + String(lastAdc) + " V=" + String(lastVoltage, 3) + " T=" + String(tempC, 1) + "C");
  return tempC;
}

// 요청 이름 → 응답 프레임
String makeReply(String item) {
  if (item == "TMP36" || item == "TEMP") return makeFrame(item, String(readTMP36(), DECIMALS));
  if (item == "RAW") {
    readTMP36();
    return makeFrame("RAW", String(lastAdc) + "," + String(lastVoltage, 3));
  }
  return makeFrame("ERR", "UNKNOWN");
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("L05_06 B: TMP36 / TEMP / RAW 요청 대기");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    loraSend(PEER_ADDRESS, makeReply(requestItem(rx)));
  }
  if (Serial.available()) {  // 로컬 테스트
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬 테스트] 응답 = " + makeReply(requestItem(cmd)));
  }
}
