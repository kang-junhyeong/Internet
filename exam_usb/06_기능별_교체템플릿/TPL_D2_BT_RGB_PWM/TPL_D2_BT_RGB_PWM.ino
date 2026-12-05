/*
 * ==================================================================
 * 코드명   : TPL_D2_BT_RGB_PWM
 * 분류     : [자체] 블록 교체 데모 (수업 자료에 없는 보충 코드)
 *            receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님
 * 구현 기능: 폰(HC-06)에서 단색 LED ON/OFF·밝기(PWM)와 RGB 색(이름/번호/255,0,128/255000128)을 제어 — 교재 실험 13-3 회로 그대로
 * 장/주차  : 13장 블루투스 + 4장 RGB + 7장 PWM
 * 출처     : TPL_03_BT_Master에서 블록 교체로 제작 (자체). 회로는 교재 그림 13.25
 * 준비 부품: NodeMCU 1, HC-06 1, LED 1 + 220Ω, 캐소드 공통 RGB LED 1 + 220Ω×3, 스마트폰
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : HC-06 VCC-3V3, GND-GND, TXD-D6(GPIO12), RXD-D7(GPIO13) / LED D5(GPIO14)-220Ω-GND
 *            RGB R-D1(GPIO5) G-D2(GPIO4) B-D3(GPIO0) 각 220Ω, COM-GND (I2C LCD를 같이 쓰면 D1/D2 충돌 → PIN_COMBINATIONS.md)
 * 시리얼   : 시리얼 모니터 115200 bps / HC-06 9600 bps (교재 38400, 과제 13주 57600 → BT_BAUD)
 * 교체 블록: TPL_03_BT_Master 복사 → USE_LED·USE_PWM·USE_RGB 1, 나머지 0 → 꺼진 블록 삭제
 *            핀 4줄 수정(LED_PIN D5, LED_ACTIVE_LOW 0, RGB D1/D2/D3) + 명령 1개 추가([D2 추가] BRIGHT)
 * 입력 예시: (폰) @LED#1!  @PWM#300!  @BRIGHT#50!  @RGB#RED!  @RGB#255000128!  @RGB#0,128,255!  @RGB#0!
 * 예상 출력: (폰) @ACK#LED!  @ACK#PWM!  @ACK#BRIGHT!  @ACK#RGB!   잘못된 값 → @ERR#RGB_VAL!
 * 인터넷   : 불필요 (WiFi/MQTT/NTP 사용 안 함)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀·상수, 프레임, 통신, 명령 처리 표, 응답/표시 처리 / 데모에서 바꾼 곳은 [D1 수정]·[D2 추가]·[D3 수정] 검색
 * 원본 대비: 원본 코드 없음(자체 템플릿). 교재 변수명(sensorName, sensorValue, frameStr, rLedPin, myServo, dht, lcd, Serial2/Serial3, sendData) 재사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// (블록 교체 데모: 필요한 블록만 남기고 USE_ 스위치와 꺼진 블록은 지운 상태)
// 남긴 블록: 통신-BT + 출력-LED·PWM(외부 D5) + 출력-RGB(D1/D2/D3) + 명령-LED/PWM/RGB + [D2 추가] BRIGHT 명령

// ===== [시험 수정 구간: 핀·상수] =====  (켠 부품만 신경 쓰면 됨. 겹치면 부팅 때 [핀 경고] 출력)
#define LED_PIN          D5    // 온보드 LED(GPIO2). 외부 LED는 D7 등으로 바꾸고 LED_ACTIVE_LOW 0
#define LED_ACTIVE_LOW   0     // 1: 온보드 LED(LOW=켜짐, 부논리) / 0: 외부 LED(HIGH=켜짐)
#define RGB_R_PIN        D1    // 교재 원본 R=D1 G=D2 B=D3. I2C LCD와 같이 쓰면 D7/D8/D3 (LORA_PROTOCOL §5)
#define RGB_G_PIN        D2
#define RGB_B_PIN        D3
#define RGB_ANODE        0     // 0: 캐소드 공통(교재) / 1: 애노드 공통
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

// ===== [시험 수정 구간: 통신] =====  통신 = 블루투스 HC-06 (교재 13장 Serial3) — 폰 앱 또는 PC 블루투스 터미널
#define BT_BAUD     9600      // HC-06 공장값 9600 / 교재 실험 13-1 이후 38400 / 과제 13주 57600
#define RxPin       12        // D6(GPIO12) ← HC-06 TXD
#define TxPin       13        // D7(GPIO13) → HC-06 RXD
#define BT_TIMEOUT  300       // 줄바꿈 없이 보내는 앱 대비: 마지막 글자 후 300ms 지나면 한 줄로 처리
#define LOCAL_TEST  0         // 1: 시리얼 모니터 입력을 폰으로 안 보내고 이 보드에서 직접 처리 (단독 시험)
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

// ----- [블록 시작: 출력-RGB] -----
const int rLedPin = RGB_R_PIN;  // 빨강 (교재 변수명)
const int gLedPin = RGB_G_PIN;  // 초록
const int bLedPin = RGB_B_PIN;  // 파랑

// RGB 핀 초기화 (꺼진 상태로 시작)
void initRGB() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWriteRange(1023);     // PWM 범위 0~1023
  setRGB(0, 0, 0);
  pinUse(rLedPin, "RGB_R");
  pinUse(gLedPin, "RGB_G");
  pinUse(bLedPin, "RGB_B");
}

// 색 값 0~255 세 개로 출력 (내부에서 0~1023 PWM으로 변환, 애노드 공통이면 반전)
void setRGB(int r, int g, int b) {
  int R = map(constrain(r, 0, 255), 0, 255, 0, 1023);
  int G = map(constrain(g, 0, 255), 0, 255, 0, 1023);
  int B = map(constrain(b, 0, 255), 0, 255, 0, 1023);
  if (RGB_ANODE) {
    R = 1023 - R;
    G = 1023 - G;
    B = 1023 - B;
  }
  analogWrite(rLedPin, R);
  analogWrite(gLedPin, G);
  analogWrite(bLedPin, B);
}

// 교재 RGBLED_Display(Num) 확장: 0꺼짐 1빨강 2초록 3파랑 4흰색 (+5노랑 6청록 7보라)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: setRGB(0, 0, 0);       Serial.println("LED 끄기"); break;
    case 1: setRGB(255, 0, 0);     Serial.println("빨간색 LED ON"); break;
    case 2: setRGB(0, 255, 0);     Serial.println("초록색 LED ON"); break;
    case 3: setRGB(0, 0, 255);     Serial.println("파란색 LED ON"); break;
    case 4: setRGB(255, 255, 255); Serial.println("백색 LED ON"); break;
    case 5: setRGB(255, 255, 0);   Serial.println("노란색 LED ON"); break;
    case 6: setRGB(0, 255, 255);   Serial.println("청록색 LED ON"); break;
    case 7: setRGB(255, 0, 255);   Serial.println("보라색 LED ON"); break;
  }
}

// RGB 값 해석: 이름(RED) / 번호(0~7) / CSV(255,0,128) / 9자리(255000128, 교재 12-5). 성공하면 true
bool setRGBByText(String v) {
  v.trim();
  v.toUpperCase();
  if (v == "OFF" || v == "BLACK") { RGBLED_Display(0); return true; }
  if (v == "RED")    { RGBLED_Display(1); return true; }
  if (v == "GREEN")  { RGBLED_Display(2); return true; }
  if (v == "BLUE")   { RGBLED_Display(3); return true; }
  if (v == "WHITE" || v == "ON") { RGBLED_Display(4); return true; }
  if (v == "YELLOW") { RGBLED_Display(5); return true; }
  if (v == "CYAN")   { RGBLED_Display(6); return true; }
  if (v == "MAGENTA" || v == "PURPLE") { RGBLED_Display(7); return true; }
  if (csvCount(v) == 3) {
    setRGB(csvField(v, 0).toInt(), csvField(v, 1).toInt(), csvField(v, 2).toInt());
    return true;
  }
  if (v.length() == 9 && isNumberText(v)) {
    setRGB(v.substring(0, 3).toInt(), v.substring(3, 6).toInt(), v.substring(6).toInt());
    return true;
  }
  if (v.length() == 1 && v.charAt(0) >= '0' && v.charAt(0) <= '7') {
    RGBLED_Display(v.toInt());
    return true;
  }
  return false;
}
// ----- [블록 끝: 출력-RGB] -----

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

// ----- [블록 시작: 통신-BT] -----
#include <SoftwareSerial.h>   // 소프트웨어 시리얼 (코어 내장)
SoftwareSerial Serial3(RxPin, TxPin);       // HC-06용 (교재 변수명 Serial3)
String btBuffer = "";                       // 블루투스 수신 글자 모음
unsigned long btLastTime = 0;               // 마지막 글자 받은 시간

// 통신 초기화: HC-06
void initComm() {
  Serial3.begin(BT_BAUD);
  pinUse(RxPin, "BT RX");
  pinUse(TxPin, "BT TX");
  Serial.println("통신: 블루투스 HC-06 " + String(BT_BAUD) + "bps");
}

// 한 줄 송신: 폰(블루투스)으로
void commSend(String msg) {
  Serial3.println(msg);
  Serial.println("[송신] " + msg);
}

// 한 줄 수신: '\n' 또는 프레임 끝 문자(@...!) 또는 BT_TIMEOUT 경과 시 한 줄 반환, 없으면 ""
// (폰 앱은 줄바꿈 없이 보내는 경우가 많아 교재 13-3처럼 끝 문자로도 끊음)
String commReceive() {
  bool done = false;
  while (Serial3.available() && !done) {
    char c = Serial3.read();
    btLastTime = millis();
    if (c == '\r') continue;
    if (c == '\n') {
      if (btBuffer.length() > 0) done = true;
      continue;
    }
    btBuffer += c;
    if (c == FRAME_END && btBuffer.length() > 1 && btBuffer.charAt(0) == FRAME_START) done = true;  // 프레임 완성
  }
  if (btBuffer.length() > 0 && millis() - btLastTime > BT_TIMEOUT) done = true;  // 줄바꿈 없이 끝난 경우
  if (!done) return "";
  String line = btBuffer;
  btBuffer = "";
  line.trim();
  return line;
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
// ----- [블록 끝: 통신-BT] -----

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
  // ----- [블록 시작: 명령-PWM] -----
  if (cmd == "PWM") {                       // @PWM#512!  (0~1023)
    if (!isNumberText(val)) { sendFrame("ERR", "PWM_VAL"); return; }
    setPWM(val.toInt());
    showLCD("PWM", String(ledLevel) + "/1023");
    if (REPLY_ACK) sendFrame("ACK", "PWM");
    return;
  }
  // ----- [블록 끝: 명령-PWM] -----
  // ----- [블록 시작: 명령-RGB] -----
  if (cmd == "RGB") {                       // @RGB#RED!  @RGB#2!  @RGB#255,0,128!  @RGB#255000128!
    if (!setRGBByText(val)) { sendFrame("ERR", "RGB_VAL"); return; }
    showLCD("RGB", val);
    if (REPLY_ACK) sendFrame("ACK", "RGB");
    return;
  }
  // ----- [블록 끝: 명령-RGB] -----
  // ----- [블록 시작: 명령-BRIGHT(D2 추가)] -----
  // [D2 추가] 밝기를 %로: @BRIGHT#50! → PWM 512 (새 명령 = if 블록 하나 복사 후 이름·동작만 바꿈)
  if (cmd == "BRIGHT") {                                 // ① 명령 이름
    if (!isNumberText(val)) { sendFrame("ERR", "BRIGHT_VAL"); return; }  // ② 값 검사
    setPWM(map(constrain(val.toInt(), 0, 100), 0, 100, 0, 1023));       // ③ 동작 (0~100% → 0~1023)
    showLCD("BRIGHT", val + "%");                        // ④ 표시
    if (REPLY_ACK) sendFrame("ACK", "BRIGHT");           // ⑤ 회신
    return;                                              // ⑥ 꼭 return
  }
  // ----- [블록 끝: 명령-BRIGHT(D2 추가)] -----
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
    RGBLED_Display(0);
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
  Serial.println(" PWM 0~1023");
  Serial.println(" RGB RED|GREEN|BLUE|WHITE|YELLOW|CYAN|PURPLE|OFF / RGB 0~7 / RGB 255,0,128 / RGB 255000128");
  Serial.println(" GET TEMP|HUMI|DHT|TMP|LIGHT|POT (켠 센서만)");
  Serial.println(" LCD 글자 / LCD 1줄,2줄 / RESET / HELP");
}

// 입력 이벤트·주기 작업: 터치 카운트 전송, 자동 보고
void checkEvents() {
}

// USE_ 스위치로 켠 장치만 초기화
void initDevices() {
  initLED();
  initRGB();
}

void setup() {
  Serial.begin(115200);       // 시리얼 모니터 115200
  delay(200);
  Serial.println();
  Serial.println("=== TPL_D2_BT_RGB_PWM 시작 ===");
  initComm();                 // 통신 블록
  initDevices();              // 장치 블록
  showLCD("D2 BT RGB", "");
  printHelp();
}

void loop() {
  if (receiveFrame()) {                       // ① 통신 채널에서 한 줄 수신·해석
    processFrame(sensorName, sensorValue);    // ② 명령 표 처리 → ③ sendFrame()으로 회신 → ④ showLCD()로 표시
  }
  serialMonitorInput();                       // 시리얼 모니터 입력 (통신 블록에 정의)
  checkEvents();                              // 터치·자동 보고
}
