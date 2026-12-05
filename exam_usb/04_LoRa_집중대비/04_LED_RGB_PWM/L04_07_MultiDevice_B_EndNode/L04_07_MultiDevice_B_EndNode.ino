/*
 * ==================================================================
 * 코드명   : L04_07_MultiDevice_B_EndNode
 * 분류     : [자체] "여러 출력 장치 선택 제어" 범용 엔드노드 (프레임 @이름#값!)
 * 구현 기능: 엔드노드(B, 주소 115). 프레임 이름으로 장치를 골라 제어하고 결과 회신.
 *              @LED#ON! / @LED#OFF! (1/0 도 가능)  → 온보드 LED(D4, 부논리)
 *              @RGB#RED! (GREEN BLUE WHITE OFF, 0~4) → RGB 단색 (RGBLED_Display 번호 체계)
 *              @RGB#255,0,128!                       → RGB PWM 혼합 (각 0~255)
 *              @PWM#0~1023!                          → 외부 LED(D7) 밝기
 *              @SERVO#0~180!                         → 서보(D8) 각도
 *              @ALL#OFF!                             → 전부 끄기(서보는 0도)
 *              @GET#STATUS!                          → @STATUS#LED=..,RGB=r/g/b,PWM=..,SERVO=..!
 *              rgba(255, 0, 128, 1)                  → @RGB#255,0,128! 와 같게 처리 (과제 8주 포맷)
 *            회신: @ACK#이름=값!  /  @ERR#FRAME! @ERR#UNKNOWN! @ERR#VALUE! @ERR#RANGE!
 *            analogWriteRange(1023) — RGB 0~255 값은 map()으로 0~1023 변환.
 * 장/주차  : 14장 LoRa + 4·7장 출력 + 12·13장 프레임 / 13주·14주
 * 출처     : LORA_PROTOCOL.md §3·§4·§5, original_code/CH04/CH04-05(RGBLED_Display),
 *            CH07/CH07-02(analogWriteRange), CH07/CH07-04(attach(pin,500,2400)), survey/TASKS.md 4·8·13·14
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통)+220Ω 3, LED+220Ω 1, SG90 서보 1
 *            (짝: L04_07_MultiDevice_A_Gateway)
 * 라이브러리: SoftwareSerial, Servo (코어 내장)
 * 핀 연결  : (D5·D6=LoRa, D7=PWM LED 이므로 서보는 D8로 이동 — §5 표에서 벗어남)
 *            | 장치            | NodeMCU 핀                         |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)          |
 *            | LoRa VDD        | 3V3                                |
 *            | RGB R / G / B   | D1(GPIO5) / D2(GPIO4) / D3(GPIO0) 각 220Ω, 공통 GND |
 *            | PWM LED (+)     | D7 (GPIO13) → 220Ω → LED → GND     |
 *            | 서보 신호       | D8 (GPIO15),  서보 VCC=Vin(5V), GND |
 *            | 온보드 LED      | D4 (GPIO2) 내장, LOW=켜짐          |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) LED ON / RGB 2 / RGB 0,0,255 / PWM 800 / SERVO 120 / ALL OFF / GET STATUS
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > RGB 0,0,255                           [수신] @RGB#0,0,255! (보낸 주소 116, RSSI -40)
 *   [송신] @RGB#0,0,255!                    RGB 혼합 = 0,0,255
 *   [수신] @ACK#RGB=0,0,255! (RSSI -39)     [송신] @ACK#RGB=0,0,255!
 *   결과: 성공 → RGB=0,0,255
 *   > RGB PINK                              [수신] @RGB#PINK! … 값 오류
 *   [송신] @RGB#PINK!                       [송신] @ERR#VALUE!
 *   [수신] @ERR#VALUE! (RSSI -39)
 *   > BUZZER 1                              [수신] @BUZZER#1! … 알 수 없는 장치
 *   [송신] @BUZZER#1!                       [송신] @ERR#UNKNOWN!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 각 장치 핀, 프레임 문자 / [명령 처리] → 장치 추가
 * 원본 대비: 원본 없음 (자체 제작). RGBLED_Display 번호 체계(0 끄기~4 백색)는 교재와 같음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D3(GPIO0)는 부팅 시 HIGH, D8(GPIO15)는 부팅 시 LOW 필요. 서보 신호선은 보통 문제 없으나
 *            부팅이 안 되면 서보 신호선을 잠시 빼고 리셋. 서보 전원은 3V3 말고 Vin(5V).
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int ledPin    = LED_BUILTIN; // D4 온보드 LED (부논리)
const int rLedPin   = 5;           // D1 RGB 빨강
const int gLedPin   = 4;           // D2 RGB 초록
const int bLedPin   = 0;           // D3 RGB 파랑
const int pwmLedPin = 13;          // D7 PWM LED
const int servoPin  = 15;          // D8 서보 (D7은 PWM LED가 사용)
const String FRAME_START = "@";
const String FRAME_SEP   = "#";
const String FRAME_END   = "!";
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

#include <Servo.h>
Servo myServo;                 // 서보 객체

String frameName = "";         // 프레임 이름
String frameValue = "";        // 프레임 값
// 현재 상태 (STATUS 회신용)
boolean ledState = false;
int rValue = 0, gValue = 0, bValue = 0;
int pwmValue = 0;
int pos = 90;
int parsedR, parsedG, parsedB; // parseRGB() 결과

// "@이름#값!" 이면 true, frameName/frameValue 에 저장
boolean parseFrame(String s) {
  if (!s.startsWith(FRAME_START) || !s.endsWith(FRAME_END)) return false;
  int sep = s.indexOf(FRAME_SEP, FRAME_START.length());
  if (sep < 0) return false;
  frameName  = s.substring(FRAME_START.length(), sep);
  frameValue = s.substring(sep + FRAME_SEP.length(), s.length() - FRAME_END.length());
  frameName.trim();  frameName.toUpperCase();
  frameValue.trim();
  return true;
}

// 문자열이 정수인지 (맨 앞 - 허용 → 음수는 범위 오류)
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (i == 0 && c == '-' && s.length() > 1) continue;
    if (c < '0' || c > '9') return false;
  }
  return true;
}

// "r,g,b" 또는 "r, g, b, 1" → parsedR/G/B. 반환 0 성공, 1 형식 오류, 2 범위 오류
int parseRGB(String list) {
  int c1 = list.indexOf(',');
  int c2 = list.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return 1;
  int c3 = list.indexOf(',', c2 + 1);
  String sr = list.substring(0, c1);
  String sg = list.substring(c1 + 1, c2);
  String sb = (c3 < 0) ? list.substring(c2 + 1) : list.substring(c2 + 1, c3);
  sr.trim(); sg.trim(); sb.trim();
  if (!isNumber(sr) || !isNumber(sg) || !isNumber(sb)) return 1;
  parsedR = sr.toInt(); parsedG = sg.toInt(); parsedB = sb.toInt();
  if (parsedR < 0 || parsedR > 255 || parsedG < 0 || parsedG > 255 || parsedB < 0 || parsedB > 255) return 2;
  return 0;
}

// RGB 출력 (0~255 값을 analogWriteRange(1023)에 맞게 변환)
void setRGB(int r, int g, int b) {
  rValue = r; gValue = g; bValue = b;
  analogWrite(rLedPin, map(r, 0, 255, 0, 1023));
  analogWrite(gLedPin, map(g, 0, 255, 0, 1023));
  analogWrite(bLedPin, map(b, 0, 255, 0, 1023));
}

// 교수님 RGBLED_Display() 번호 체계 (0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색, 4:백색) — PWM 버전
void RGBLED_Display(int Num){
  switch (Num) {
    case 0 : setRGB(0, 0, 0);       Serial.println("LED 끄기");      break;
    case 1 : setRGB(255, 0, 0);     Serial.println("빨간색 LED ON"); break;
    case 2 : setRGB(0, 255, 0);     Serial.println("초록색 LED ON"); break;
    case 3 : setRGB(0, 0, 255);     Serial.println("파란색 LED ON"); break;
    case 4 : setRGB(255, 255, 255); Serial.println("백색 LED ON");   break;
  }
}

// 색 이름/번호 → 0~4, 모르면 -1
int colorToNum(String s) {
  s.toUpperCase();
  if (s == "OFF"   || s == "0") return 0;
  if (s == "RED"   || s == "1") return 1;
  if (s == "GREEN" || s == "2") return 2;
  if (s == "BLUE"  || s == "3") return 3;
  if (s == "WHITE" || s == "4") return 4;
  return -1;
}

// 상태 문자열 만들기 (STATUS 회신용, RGB는 / 로 구분)
String makeStatus() {
  return "LED=" + String(ledState ? "ON" : "OFF") +
         ",RGB=" + String(rValue) + "/" + String(gValue) + "/" + String(bValue) +
         ",PWM=" + String(pwmValue) + ",SERVO=" + String(pos);
}

// ===== [시험 수정 구간: 명령 처리] =====
// 장치별 처리. 회신할 문자열을 반환
String handleFrame() {
  String v = frameValue;
  String vu = frameValue;
  vu.toUpperCase();

  if (frameName == "LED") {                                   // 온보드 LED
    if (vu == "ON" || vu == "1")       { ledState = true; }
    else if (vu == "OFF" || vu == "0") { ledState = false; }
    else return "@ERR#VALUE!";
    digitalWrite(ledPin, ledState ? LOW : HIGH);              // 부논리
    Serial.println(ledState ? "온보드 LED 켜기" : "온보드 LED 끄기");
    return "@ACK#LED=" + String(ledState ? "ON" : "OFF") + "!";
  }
  if (frameName == "RGB") {                                   // RGB LED
    if (v.indexOf(',') >= 0) {                                // r,g,b 혼합
      int res = parseRGB(v);
      if (res == 1) return "@ERR#VALUE!";
      if (res == 2) return "@ERR#RANGE!";
      setRGB(parsedR, parsedG, parsedB);
      Serial.println("RGB 혼합 = " + String(rValue) + "," + String(gValue) + "," + String(bValue));
      return "@ACK#RGB=" + String(rValue) + "," + String(gValue) + "," + String(bValue) + "!";
    }
    int n = colorToNum(v);
    if (n < 0) return isNumber(v) ? "@ERR#RANGE!" : "@ERR#VALUE!";
    RGBLED_Display(n);
    return "@ACK#RGB=" + vu + "!";
  }
  if (frameName == "PWM" || frameName == "LEDPWM") {          // 외부 LED 밝기
    if (!isNumber(v)) return "@ERR#VALUE!";
    long p = v.toInt();
    if (p < 0 || p > 1023 || v.length() > 5) return "@ERR#RANGE!";
    pwmValue = (int)p;
    analogWrite(pwmLedPin, pwmValue);
    Serial.println("PWM LED = " + String(pwmValue));
    return "@ACK#PWM=" + String(pwmValue) + "!";
  }
  if (frameName == "SERVO") {                                 // 서보 각도
    if (!isNumber(v)) return "@ERR#VALUE!";
    long a = v.toInt();
    if (a < 0 || a > 180 || v.length() > 4) return "@ERR#RANGE!";
    pos = (int)a;
    myServo.write(pos);
    Serial.println("서보 각도 = " + String(pos));
    return "@ACK#SERVO=" + String(pos) + "!";
  }
  if (frameName == "ALL" && vu == "OFF") {                    // 전부 끄기
    ledState = false; digitalWrite(ledPin, HIGH);
    RGBLED_Display(0);
    pwmValue = 0; analogWrite(pwmLedPin, 0);
    pos = 0; myServo.write(pos);
    return "@ACK#ALL=OFF!";
  }
  if (frameName == "GET" && vu == "STATUS") {                 // 상태 조회
    return "@STATUS#" + makeStatus() + "!";
  }
  Serial.println("알 수 없는 장치: " + frameName);
  return "@ERR#UNKNOWN!";
}
// ===== [명령 처리 끝] =====

// 받은 메시지 처리 → 회신
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  String low = rx;
  low.toLowerCase();
  if (low.startsWith("rgba(") && rx.endsWith(")")) {          // Color Picker 포맷 → RGB 프레임으로 처리
    frameName = "RGB";
    frameValue = rx.substring(rx.indexOf('(') + 1, rx.length() - 1);
  } else if (!parseFrame(rx)) {
    Serial.println("프레임 오류");
    loraSend(PEER_ADDRESS, "@ERR#FRAME!");
    return;
  }
  String reply = handleFrame();
  if (reply.startsWith("@ERR")) Serial.println("오류 → " + reply);
  loraSend(PEER_ADDRESS, reply);
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);                 // PWM 0~1023 (코어 3.x 기본 255)
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH);             // 온보드 LED 끄기(부논리)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  setRGB(0, 0, 0);
  pinMode(pwmLedPin, OUTPUT);
  analogWrite(pwmLedPin, 0);
  myServo.attach(servoPin, 500, 2400);    // 강의 [실습 4]와 같은 펄스 폭
  myServo.write(pos);
  loraSetup();                            // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
