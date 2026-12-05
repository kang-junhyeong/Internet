/*
 * ==================================================================
 * 코드명   : TPL_D1_LoRa_DHT_to_LCD_B
 * 분류     : [자체] 블록 교체 데모 (수업 자료에 없는 보충 코드)
 *            receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님
 * 구현 기능: [B 엔드노드 115] DHT22 온습도를 5초마다 A(116)로 @DHT#24.5,40.1! 전송 + A의 요청(GET TEMP / GET HUMI / DHT / LED ON) 응답
 * 장/주차  : 14장 LoRa + 6장 DHT22 (교재 실험 14-3 엔드노드의 블록 교체판)
 * 출처     : TPL_04_LoRa_Master_B에서 블록 교체로 제작 (자체)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1 (상대: TPL_D1_LoRa_DHT_to_LCD_A)
 * 라이브러리: DHT sensor library + Adafruit Unified Sensor, SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / DHT22 1(VCC)-3V3, 2(DATA)-D7(GPIO13), 4(GND)-GND / 온보드 LED D4
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : B→A 자동 @DHT#24.5,40.1! (5초) / 요청 GET TEMP → @TEMP#24.5! / LED ON → @ACK#LED!
 * 교체 블록: TPL_04_LoRa_Master_B 복사 → USE_DHT 1, USE_AUTO 1(AUTO_ITEM "DHT"), USE_LED 1, 나머지 0 → 꺼진 블록 삭제
 *            명령 표·통신 블록은 손대지 않음 (코드 수정 0줄)
 * 입력 예시: (A에서) GET TEMP  /  DHT  /  LED ON
 * 예상 출력: [B 모니터] [송신] @DHT#24.5,40.1!  (5초마다)
 *            [A 모니터] [수신] @DHT#24.5,40.1! / [LCD] Temp: 24.5°C | Humi: 40.1 %
 * 인터넷   : 불필요 (WiFi/MQTT/NTP 사용 안 함)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀·상수, 프레임, 통신, 명령 처리 표, 응답/표시 처리 / 데모에서 바꾼 곳은 [D1 수정]·[D2 추가]·[D3 수정] 검색
 * 원본 대비: 원본 코드 없음(자체 템플릿). 교재 변수명(sensorName, sensorValue, frameStr, rLedPin, myServo, dht, lcd, Serial2/Serial3, sendData) 재사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, A와 프로토콜 대조) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// (블록 교체 데모: 필요한 블록만 남기고 USE_ 스위치와 꺼진 블록은 지운 상태)
// 남긴 블록: 통신-LoRa(B 115) + 입력-DHT22 + 출력-LED(온보드) + 타이밍-millis 주기 + 명령-GET/LED

// ===== [시험 수정 구간: 핀·상수] =====  (켠 부품만 신경 쓰면 됨. 겹치면 부팅 때 [핀 경고] 출력)
#define LED_PIN          D4    // 온보드 LED(GPIO2). 외부 LED는 D7 등으로 바꾸고 LED_ACTIVE_LOW 0
#define LED_ACTIVE_LOW   1     // 1: 온보드 LED(LOW=켜짐, 부논리) / 0: 외부 LED(HIGH=켜짐)
#define DHT_PIN          D7    // 교재 D7(GPIO13), 14주 강의 D6
#define AUTO_ITEM        "DHT" // 자동 보고 항목: TEMP / HUMI / DHT / TMP / LIGHT / POT
#define AUTO_MS          5000  // 자동 보고 주기(ms)
#define CALC_DECIMALS    2     // 계산 결과 소수 자릿수 (정수 결과는 소수점 없이 출력)
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 프레임] =====  과제 13주 형식 !CMD@VAL# 로 바꾸려면 세 줄을 '!' '@' '#'
#define FRAME_START      '@'   // 시작 문자 (교재 12·13장)
#define FRAME_SEP        '#'   // 구분 문자
#define FRAME_END        '!'   // 끝 문자
#define ACCEPT_ALT_FRAME 1     // 1: 다른 형식(@CMD#VAL! ↔ !CMD@VAL#)도 받아 줌
#define ACCEPT_PLAIN     1     // 1: 프레임 문자 없는 평문도 받음 (LED ON, LED=1, GET TEMP, 12+34, 3, reset)
#define REPLY_FRAME      1     // 1: 응답을 프레임으로 @TEMP#24.5!  /  0: 평문 TEMP=24.5
#define REPLY_ACK        1     // 1: 제어 명령 실행 후 @ACK#LED! 회신 / 0: 회신 안 함
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 통신] =====  통신 = LoRa RYLR896 (교재 14장, UART AT 명령) — LORA_PROTOCOL.md §1~3
#define MY_ADDRESS   115       // 내 LoRa 주소 (A 게이트웨이=116, B 엔드노드=115, 과제 14주는 1184/1183)
#define PEER_ADDRESS 116       // 상대 LoRa 주소
#define NETWORK_ID   6         // 두 보드 동일
#define RxPin        12        // D6(GPIO12) ← LoRa TXD   (RC522와 같이 쓰면 0 = D3)
#define TxPin        14        // D5(GPIO14) → LoRa RXD   (RC522와 같이 쓰면 2 = D4)
#define LOCAL_TEST   0         // 1: 시리얼 모니터 입력을 상대에게 안 보내고 이 보드에서 직접 처리 (상대 없이 단독 시험)
// ===== [수정 구간 끝] =====

// ---------- 공통 전역 변수 (교재 실험 12-5 변수명 재사용) ----------
String frameStr;              // 수신한 한 줄 (원문)
String sensorName;            // 해석된 명령(CMD), 대문자
String sensorValue;           // 해석된 값(VAL)
#define TO_COMM   0           // 응답 보낼 곳: 통신 채널(상대 보드/폰)
#define TO_SERIAL 1           // 응답 보낼 곳: 시리얼 모니터
int replyTo = TO_COMM;        // 마지막 명령이 온 곳 → sendFrame()이 그쪽으로 회신
int touchCount = 0;           // 터치 횟수 (USE_TOUCH, RESET 명령)
unsigned long lastAutoTime = 0;  // 자동 보고 이전 시간 (millis)

// ----- [블록 시작: 핀 점검] -----
int usedPin[20];              // 등록된 GPIO 번호
String usedName[20];          // 등록한 장치 이름
int usedCount = 0;

// GPIO 번호 → "D7(GPIO13)" 표기
String pinLabel(int gpio) {
  if (gpio == 16) return "D0(GPIO16)";
  if (gpio == 5)  return "D1(GPIO5)";
  if (gpio == 4)  return "D2(GPIO4)";
  if (gpio == 0)  return "D3(GPIO0)";
  if (gpio == 2)  return "D4(GPIO2)";
  if (gpio == 14) return "D5(GPIO14)";
  if (gpio == 12) return "D6(GPIO12)";
  if (gpio == 13) return "D7(GPIO13)";
  if (gpio == 15) return "D8(GPIO15)";
  if (gpio == 3)  return "RX(GPIO3)";
  if (gpio == 1)  return "TX(GPIO1)";
  if (gpio == 17) return "A0";
  return "GPIO" + String(gpio);
}

// 핀 사용 등록: 다른 장치가 이미 쓰는 핀이면 [핀 경고] 출력, 부팅핀이면 주의 표시
void pinUse(int gpio, String name) {
  for (int i = 0; i < usedCount; i++) {
    if (usedPin[i] == gpio) {
      Serial.println("[핀 경고] " + pinLabel(gpio) + " : " + usedName[i] + " <-> " + name + " 중복! 한쪽 핀을 바꾸세요");
    }
  }
  if (usedCount < 20) {
    usedPin[usedCount] = gpio;
    usedName[usedCount] = name;
    usedCount++;
  }
  String note = "";
  if (gpio == 0 || gpio == 2) note = "  (부팅핀: 리셋 순간 HIGH 유지 필요)";
  if (gpio == 15) note = "  (부팅핀: 리셋 순간 LOW 유지 필요)";
  if (gpio == 1 || gpio == 3) note = "  (USB 시리얼 핀: 시리얼 모니터와 충돌)";
  Serial.println("[핀] " + pinLabel(gpio) + " = " + name + note);
}
// ----- [블록 끝: 핀 점검] -----

// ----- [블록 시작: 공통 도구] -----
// CSV 문자열에서 index번째(0부터) 항목 반환, 없으면 ""   예) csvField("12,34", 1) → "34"
String csvField(String s, int index) {
  int start = 0;
  for (int i = 0; i < index; i++) {
    start = s.indexOf(',', start);
    if (start < 0) return "";
    start++;
  }
  int end = s.indexOf(',', start);
  if (end < 0) end = s.length();
  String f = s.substring(start, end);
  f.trim();
  return f;
}

// CSV 항목 개수   예) csvCount("1,2,3") → 3
int csvCount(String s) {
  if (s.length() == 0) return 0;
  int n = 1;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s.charAt(i) == ',') n++;
  }
  return n;
}

// 숫자 문자열인지 검사: 앞 부호(+/-) 1개, 숫자, 소수점 1개만 허용   예) "-3.5" → true, "12a" → false
bool isNumberText(String s) {
  s.trim();
  if (s.length() == 0) return false;
  int start = 0;
  if (s.charAt(0) == '-' || s.charAt(0) == '+') start = 1;
  bool hasDigit = false;
  int dots = 0;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9') hasDigit = true;
    else if (c == '.') {
      dots++;
      if (dots > 1) return false;
    }
    else return false;
  }
  return hasDigit;
}

// 숫자 → 문자열: 정수면 소수점 없이("46"), 아니면 CALC_DECIMALS 자리("3.50")
String numText(double r) {
  if (r == (double)(long)r && r < 2000000000.0 && r > -2000000000.0) return String((long)r);
  return String(r, (unsigned char)CALC_DECIMALS);
}
// ----- [블록 끝: 공통 도구] -----

// ----- [블록 시작: 출력-LED·PWM] -----
int ledLevel = 0;             // 현재 밝기 0~1023 (켜짐=1023, 꺼짐=0)

// LED 핀 초기화 (꺼진 상태로 시작)
void initLED() {
  pinMode(LED_PIN, OUTPUT);
  analogWriteRange(1023);     // 코어 3.x 기본 0~255 → 교재처럼 0~1023으로 통일
  setLED(false);
  pinUse(LED_PIN, "LED");
}

// LED 켜기(true)/끄기(false) — 부논리(온보드 LED) 자동 처리
void setLED(bool on) {
  if (on) ledLevel = 1023;
  else ledLevel = 0;
  if (LED_ACTIVE_LOW) digitalWrite(LED_PIN, on ? LOW : HIGH);
  else digitalWrite(LED_PIN, on ? HIGH : LOW);
}

// LED 밝기 0~1023 (PWM). 부논리면 반전해서 출력
void setPWM(int duty) {
  duty = constrain(duty, 0, 1023);
  ledLevel = duty;
  if (LED_ACTIVE_LOW) analogWrite(LED_PIN, 1023 - duty);
  else analogWrite(LED_PIN, duty);
}
// ----- [블록 끝: 출력-LED·PWM] -----

// ----- [블록 시작: 입력-DHT22] -----
#include "DHT.h"              // DHT sensor library (Adafruit)
const int DHTPin = DHT_PIN;   // 교재 변수명
#define DHTType DHT22         // DHT 타입
DHT dht(DHTPin, DHTType);     // DHT 객체 생성

// DHT22 초기화
void initDHT() {
  dht.begin();
  pinUse(DHTPin, "DHT22");
}

// 온도(℃) 문자열 "24.5", 실패(NaN)면 ""   ※ DHT22는 2초에 한 번만 새 값
String readTemp() {
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println("DHT 센서 읽기 실패 !");
    return "";
  }
  return String(t, 1);
}

// 습도(%) 문자열 "40.1", 실패(NaN)면 ""
String readHumi() {
  float h = dht.readHumidity();
  if (isnan(h)) {
    Serial.println("DHT 센서 읽기 실패 !");
    return "";
  }
  return String(h, 1);
}
// ----- [블록 끝: 입력-DHT22] -----

// ----- [블록 시작: 출력-LCD showLCD] -----

// 16칸으로 자르고 남는 칸은 공백으로 채움. "°" → LCD 도 문자(223)
String lcdPad(String s) {
  s.replace("°", String((char)223));
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// LCD 2줄 출력 (clear 없이 덮어써서 깜박임 없음). 시리얼 모니터에도 [LCD]로 출력 ※ 한글은 LCD에 안 나옴
void showLCD(String line1, String line2) {
  Serial.println("[LCD] " + line1 + " | " + line2);
}
// ----- [블록 끝: 출력-LCD showLCD] -----

// ----- [블록 시작: 통신-LoRa] -----
#include <SoftwareSerial.h>   // 소프트웨어 시리얼 (코어 내장)
SoftwareSerial Serial2(RxPin, TxPin);       // LoRa 모듈용 (교재 변수명 Serial2)
#define DEBUG true            // LoRa 응답 디버깅 용도
String rcvString = "";        // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;            // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;               // 마지막 수신 세기(dBm)
int rxSNR = 0;                // 마지막 수신 SNR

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

// 통신 초기화: LoRa
void initComm() {
  pinUse(RxPin, "LoRa RX");
  pinUse(TxPin, "LoRa TX");
  loraSetup();
  Serial.println("통신: LoRa 주소 " + String(MY_ADDRESS) + " → 상대 " + String(PEER_ADDRESS) + ", NETWORKID " + String(NETWORK_ID));
}

// 한 줄 송신: 상대 LoRa(PEER_ADDRESS)로
void commSend(String msg) {
  loraSend(PEER_ADDRESS, msg);
}

// 한 줄 수신: +RCV의 데이터만 반환, 없으면 ""
String commReceive() {
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[LoRa] 보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + " dBm, SNR " + String(rxSNR));
  return rx;
}

// 시리얼 모니터 입력 → 상대에게 그대로 전송 (LOCAL_TEST 1이면 이 보드에서 직접 처리하고 답을 시리얼에 출력)
void serialMonitorInput() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  Serial.println("> " + cmd);
#if LOCAL_TEST
  replyTo = TO_SERIAL;
  if (parseFrame(cmd)) processFrame(sensorName, sensorValue);
#else
  commSend(cmd);
#endif
}
// ----- [블록 끝: 통신-LoRa] -----

// ----- [블록 시작: 프레임 해석 parseFrame] -----
// 한 줄을 sensorName(명령, 대문자) / sensorValue(값)로 분해. 해석되면 true
//  ① 프레임: FRAME_START 명령 FRAME_SEP 값 FRAME_END  (시작 문자는 맨 앞, 끝 문자는 없어도 됨)
//  ② ACCEPT_ALT_FRAME 1이면 다른 형식(@#! ↔ !@#)도 시도   ③ ACCEPT_PLAIN 1이면 평문
bool parseFrame(String line) {
  line.trim();
  frameStr = line;
  if (line.length() == 0) return false;
  if (parseWith(line, FRAME_START, FRAME_SEP, FRAME_END)) return true;
#if ACCEPT_ALT_FRAME
  if (FRAME_START == '@') {
    if (parseWith(line, '!', '@', '#')) return true;
  } else {
    if (parseWith(line, '@', '#', '!')) return true;
  }
#endif
#if ACCEPT_PLAIN
  return parsePlain(line);
#else
  Serial.println("[무시] 프레임 형식 아님: " + line);
  return false;
#endif
}

// 시작 s, 구분 p, 끝 e 문자로 분해 (교재 12-5: substring(indexOf('@')+1, indexOf('#')))
bool parseWith(String line, char s, char p, char e) {
  if (line.charAt(0) != s) return false;
  int sepPos = line.indexOf(p, 1);
  int endPos;
  if (sepPos < 0) {                         // 값 없는 프레임 @RESET!
    endPos = line.indexOf(e, 1);
    if (endPos < 0) endPos = line.length();
    sensorName = line.substring(1, endPos);
    sensorValue = "";
  } else {
    endPos = line.indexOf(e, sepPos + 1);
    if (endPos < 0) endPos = line.length();  // 끝 문자 없음 (readStringUntil('!')로 읽은 경우)
    sensorName = line.substring(1, sepPos);
    sensorValue = line.substring(sepPos + 1, endPos);
  }
  sensorName.trim();
  sensorName.toUpperCase();
  sensorValue.trim();
  return sensorName.length() > 0;
}

// 평문 해석: "LED ON"·"LED=1" → LED / ON·1,  "12+34" → CALC,  "3" → NUM,  "reset" → RESET
bool parsePlain(String line) {
  if (isNumberText(line)) {                 // 숫자만 → NUM (예: 과제 14주 터치 카운트)
    sensorName = "NUM";
    sensorValue = line;
    return true;
  }
  char c0 = line.charAt(0);
  if ((c0 >= '0' && c0 <= '9') || c0 == '-' || c0 == '+' || c0 == '.') {  // 숫자로 시작 → 계산식
    sensorName = "CALC";
    sensorValue = line;
    return true;
  }
  int cut = line.indexOf(' ');              // 첫 공백 또는 '=' 에서 자름
  int eq = line.indexOf('=');
  if (eq >= 0 && (cut < 0 || eq < cut)) cut = eq;
  if (cut < 0) {
    sensorName = line;
    sensorValue = "";
  } else {
    sensorName = line.substring(0, cut);
    sensorValue = line.substring(cut + 1);
  }
  sensorName.trim();
  sensorName.toUpperCase();
  sensorValue.trim();
  return sensorName.length() > 0;
}
// ----- [블록 끝: 프레임 해석 parseFrame] -----

// ----- [블록 시작: 뼈대 receiveFrame·sendFrame] -----
// 통신 채널에서 한 줄 받아 해석. 새 명령이면 true (sensorName/sensorValue 채워짐)
bool receiveFrame() {
  String line = commReceive();
  if (line.length() == 0) return false;
  Serial.println("[수신] " + line);
  replyTo = TO_COMM;                        // 답은 통신 채널로
  return parseFrame(line);
}

// 메시지 조립 → 명령이 온 곳(replyTo)으로 전송.  REPLY_FRAME 1: @CMD#VAL!  0: CMD=VAL
void sendFrame(String cmd, String val) {
  String msg;
  if (REPLY_FRAME) msg = String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
  else msg = cmd + "=" + val;
  if (replyTo == TO_SERIAL) Serial.println("[응답] " + msg);
  else commSend(msg);
}
// ----- [블록 끝: 뼈대 receiveFrame·sendFrame] -----

// 조회 항목 값 읽기: TEMP / HUMI / DHT / TMP / LIGHT / POT → 값 문자열. 장치가 없거나 실패면 ""
String readItem(String item) {
  item.toUpperCase();
  if (item == "TEMP") return readTemp();
  if (item == "HUMI") return readHumi();
  if (item == "DHT") {
    String t = readTemp();
    String h = readHumi();
    if (t == "" || h == "") return "";
    return t + "," + h;                     // "24.5,40.1"
  }
  return "";
}

// 명령 처리 표: [요청] 제어·조회 → 실행 후 회신  /  [응답] TEMP·RES·ACK 등 → 표시만 (회신 안 함 = 핑퐁 방지)
void processFrame(String cmd, String val) {
  Serial.println("[명령] " + cmd + "  [값] " + val);
  String V = val;
  V.toUpperCase();

  // ===== [시험 수정 구간: 명령 처리] =====  (if 블록 하나 = 명령 하나. 복사해서 이름만 바꾸면 새 명령)
  // ----- [블록 시작: 명령-LED] -----
  if (cmd == "LED") {                       // @LED#1!  LED ON  LED OFF  LED TOGGLE
    if (V == "1" || V == "ON") setLED(true);
    else if (V == "0" || V == "OFF") setLED(false);
    else if (V == "TOGGLE") setLED(ledLevel == 0);
    else { sendFrame("ERR", "LED_VAL"); return; }
    if (ledLevel > 0) showLCD("LED", "ON");
    else showLCD("LED", "OFF");
    if (REPLY_ACK) sendFrame("ACK", "LED");
    return;
  }
  // ----- [블록 끝: 명령-LED] -----
  // ----- [블록 시작: 명령-GET] -----
  // @GET#TEMP!  GET HUMI  GET DHT  GET LIGHT  GET POT  /  값 없이 온 TEMP·DHT 등도 조회 요청으로 처리 (교재 14-3 "DHT")
  if (cmd == "GET" || ((cmd == "TEMP" || cmd == "HUMI" || cmd == "DHT" || cmd == "TMP" || cmd == "LIGHT" || cmd == "POT") && val.length() == 0)) {
    String item = V;
    if (cmd != "GET") item = cmd;
    String v = readItem(item);
    if (v == "") { sendFrame("ERR", "NO_" + item); return; }
    showLCD(item + ":", v);
    sendFrame(item, v);                     // 응답 예: @TEMP#24.5!  @DHT#24.5,40.1!
    return;
  }
  // ----- [블록 끝: 명령-GET] -----
  // ----- [블록 시작: 명령-LCD·RESET·HELP] -----
  if (cmd == "LCD") {                       // @LCD#Hello!  @LCD#Hello,World!  (CSV면 1줄,2줄)
    if (csvCount(val) >= 2) showLCD(csvField(val, 0), csvField(val, 1));
    else showLCD(val, "");
    if (REPLY_ACK) sendFrame("ACK", "LCD");
    return;
  }
  if (cmd == "RESET") {                     // reset  (과제 14주: 카운트 0, LED OFF, LCD 0)
    touchCount = 0;
    setLED(false);
    showLCD("Count:", "0");
    if (REPLY_ACK) sendFrame("ACK", "RESET");
    return;
  }
  if (cmd == "HELP" || cmd == "?") {
    printHelp();
    return;
  }
  // ----- [블록 끝: 명령-LCD·RESET·HELP] -----
  // ===== [수정 구간 끝] =====

  // ===== [시험 수정 구간: 응답/표시 처리] =====  (상대가 보낸 결과 → 화면에 표시만, 회신 금지)
  // ----- [블록 시작: 응답 표시] -----
  if (cmd == "TEMP")  { showLCD("Temp:", val + "°C"); return; }
  if (cmd == "TMP")   { showLCD("TMP36:", val + "°C"); return; }
  if (cmd == "HUMI")  { showLCD("Humi:", val + "%"); return; }
  if (cmd == "DHT")   { showLCD("T:" + csvField(val, 0) + "°C", "H:" + csvField(val, 1) + "%"); return; }
  if (cmd == "LIGHT") { showLCD("Light:", val + " lux"); return; }
  if (cmd == "POT")   { showLCD("POT:", val); return; }
  if (cmd == "RES")   { showLCD("Result:", val); return; }
  if (cmd == "ERR")   { showLCD("Error:", val); return; }
  if (cmd == "ACK")   { Serial.println("[확인] 상대가 " + val + " 실행 완료"); return; }
  if (cmd == "TOUCH" || cmd == "NUM") { showLCD("Count:", val); return; }
  // ----- [블록 끝: 응답 표시] -----
  // ===== [수정 구간 끝] =====

  Serial.println("[알 수 없는 명령] " + cmd + "  (HELP 입력 시 명령 목록)");
  sendFrame("ERR", "UNKNOWN");
}

// 켜져 있는 명령 목록 출력
void printHelp() {
  Serial.println("----- 사용 가능한 명령 (프레임 " + String(FRAME_START) + "CMD" + String(FRAME_SEP) + "VAL" + String(FRAME_END) + " 또는 평문) -----");
  Serial.println(" LED 1 / LED 0 / LED ON / LED OFF / LED TOGGLE");
  Serial.println(" GET TEMP|HUMI|DHT|TMP|LIGHT|POT (켠 센서만)");
  Serial.println(" LCD 글자 / LCD 1줄,2줄 / RESET / HELP");
}

// 입력 이벤트·주기 작업: 터치 카운트 전송, 자동 보고
void checkEvents() {
  // ----- [블록 시작: 타이밍-millis 주기] -----
  if (millis() - lastAutoTime >= AUTO_MS) {   // AUTO_MS가 지났는지 확인 (교재 1-7 millis 방식)
    lastAutoTime = millis();
    String v = readItem(AUTO_ITEM);
    if (v != "") {
      replyTo = TO_COMM;
      sendFrame(AUTO_ITEM, v);                // 예: @DHT#24.5,40.1!
    }
  }
  // ----- [블록 끝: 타이밍-millis 주기] -----
}

// USE_ 스위치로 켠 장치만 초기화
void initDevices() {
  initLED();
  initDHT();
}

void setup() {
  Serial.begin(115200);       // 시리얼 모니터 115200
  delay(200);
  Serial.println();
  Serial.println("=== TPL_D1_LoRa_DHT_to_LCD_B 시작 ===");
  initComm();                 // 통신 블록
  initDevices();              // 장치 블록
  showLCD("D1 B DHT", "");
  printHelp();
}

void loop() {
  if (receiveFrame()) {                       // ① 통신 채널에서 한 줄 수신·해석
    processFrame(sensorName, sensorValue);    // ② 명령 표 처리 → ③ sendFrame()으로 회신 → ④ showLCD()로 표시
  }
  serialMonitorInput();                       // 시리얼 모니터 입력 (통신 블록에 정의)
  checkEvents();                              // 터치·자동 보고
}
