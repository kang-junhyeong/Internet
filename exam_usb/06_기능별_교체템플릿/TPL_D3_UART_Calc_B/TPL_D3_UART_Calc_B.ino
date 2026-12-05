/*
 * ==================================================================
 * 코드명   : TPL_D3_UART_Calc_B
 * 분류     : [자체] 블록 교체 데모 (수업 자료에 없는 보충 코드)
 *            receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님
 * 구현 기능: [B 계산 보드] UART로 받은 식(12+34, -3.5*2, 7/0, ADD 12,34)을 계산해 LCD에 식·결과 표시, A로 RES=46 / ERR=DIV0 회신
 * 장/주차  : 12장 UART + 10장 I2C LCD (작년 기말 [선배] "MQTT 양방향 계산기 + LCD"의 UART 판)
 * 출처     : TPL_02_UART_Master에서 블록 교체로 제작 (자체)
 * 준비 부품: NodeMCU 1, I2C LCD 16x2 1, 점퍼선 (상대: TPL_D3_UART_Calc_A)
 * 라이브러리: LiquidCrystal I2C, Wire·SoftwareSerial(코어 내장)
 * 핀 연결  : UART: 이 보드 D5(TX)→A의 D6(RX), 이 보드 D6(RX)←A의 D5(TX), GND-GND / LCD SDA-D2, SCL-D1, VCC-3V3(교재), GND-GND
 * 시리얼   : 시리얼 모니터 115200 bps / UART 9600 bps
 * 메시지   : A→B "12+34" (평문) / B→A "RES=46", "ERR=DIV0", "ERR=FORMAT" (REPLY_FRAME 0)
 * 교체 블록: TPL_02_UART_Master 복사 → USE_CALC·USE_LCD 1, 나머지 0 → 꺼진 블록 삭제
 *            프레임 구간 2줄 수정(REPLY_FRAME 0 → 평문 응답, REPLY_ACK 0). 명령 표 수정 0줄
 * 입력 예시: (A에서) 12+34  /  -3.5*2  /  7/0  /  ADD 12,34  /  abc
 * 예상 출력: [B 모니터] [수신] 12+34 / 계산: 12 + 34 = 46 / [LCD] 12+34 | = 46 / [송신] RES=46
 *            7/0 → [LCD] 7/0 | Error DIV0 / [송신] ERR=DIV0
 * 인터넷   : 불필요 (WiFi/MQTT/NTP 사용 안 함)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀·상수, 프레임, 통신, 명령 처리 표, 응답/표시 처리 / 데모에서 바꾼 곳은 [D1 수정]·[D2 추가]·[D3 수정] 검색
 * 원본 대비: 원본 코드 없음(자체 템플릿). 교재 변수명(sensorName, sensorValue, frameStr, rLedPin, myServo, dht, lcd, Serial2/Serial3, sendData) 재사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, A와 프로토콜 대조) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// (블록 교체 데모: 필요한 블록만 남기고 USE_ 스위치와 꺼진 블록은 지운 상태)
// 남긴 블록: 통신-UART + 계산기 calculate + 명령-CALC + 출력-LCD showLCD

// ===== [시험 수정 구간: 핀·상수] =====  (켠 부품만 신경 쓰면 됨. 겹치면 부팅 때 [핀 경고] 출력)
#define LCD_ADDR         0x27  // I2C LCD 주소 (화면이 안 나오면 0x3F)
#define CALC_DECIMALS    2     // 계산 결과 소수 자릿수 (정수 결과는 소수점 없이 출력)
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 프레임] =====  과제 13주 형식 !CMD@VAL# 로 바꾸려면 세 줄을 '!' '@' '#'
#define FRAME_START      '@'   // 시작 문자 (교재 12·13장)
#define FRAME_SEP        '#'   // 구분 문자
#define FRAME_END        '!'   // 끝 문자
#define ACCEPT_ALT_FRAME 1     // 1: 다른 형식(@CMD#VAL! ↔ !CMD@VAL#)도 받아 줌
#define ACCEPT_PLAIN     1     // 1: 프레임 문자 없는 평문도 받음 (LED ON, LED=1, GET TEMP, 12+34, 3, reset)
#define REPLY_FRAME      0     // 1: 응답을 프레임으로 @TEMP#24.5!  /  0: 평문 TEMP=24.5
#define REPLY_ACK        0     // 1: 제어 명령 실행 후 @ACK#LED! 회신 / 0: 회신 안 함
// ===== [수정 구간 끝] =====

// ===== [시험 수정 구간: 통신] =====  통신 = 보드 간 UART (SoftwareSerial) — 두 보드 TX↔RX 교차, GND끼리 연결
#define UART_BAUD   9600      // 두 보드 동일하게 (SoftwareSerial은 9600~38400 권장)
#define RxPin       12        // D6(GPIO12) ← 상대 보드 TX(D5)
#define TxPin       14        // D5(GPIO14) → 상대 보드 RX(D6)
#define LOCAL_TEST  0         // 1: 시리얼 모니터 입력을 상대에게 안 보내고 이 보드에서 직접 처리 (상대 없이 단독 시험)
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

// ----- [블록 시작: I2C 시작] -----
#include <Wire.h>             // I2C 라이브러리 (코어 내장)
// I2C 시작: SDA=D2(GPIO4), SCL=D1(GPIO5) 고정
void initI2C() {
  Wire.begin();
  pinUse(D1, "I2C SCL");
  pinUse(D2, "I2C SDA");
}
// ----- [블록 끝: I2C 시작] -----

// ----- [블록 시작: 출력-LCD showLCD] -----
#include <LiquidCrystal_I2C.h>  // LiquidCrystal I2C (Frank de Brabander)
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);  // 16열 2행

// LCD 초기화 (교재 10장: init → backlight)
void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
}

// 16칸으로 자르고 남는 칸은 공백으로 채움. "°" → LCD 도 문자(223)
String lcdPad(String s) {
  s.replace("°", String((char)223));
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// LCD 2줄 출력 (clear 없이 덮어써서 깜박임 없음). 시리얼 모니터에도 [LCD]로 출력 ※ 한글은 LCD에 안 나옴
void showLCD(String line1, String line2) {
  lcd.setCursor(0, 0);
  lcd.print(lcdPad(line1));
  lcd.setCursor(0, 1);
  lcd.print(lcdPad(line2));
  Serial.println("[LCD] " + line1 + " | " + line2);
}
// ----- [블록 끝: 출력-LCD showLCD] -----

// ----- [블록 시작: 계산기 calculate] -----
// "a 연산자 b" 계산 (+ - * / %). 음수(-3.5*-2), 실수, 공백 허용
// 결과 문자열 "46" / 오류면 "ERR:DIV0"(0으로 나누기) 또는 "ERR:FORMAT"(형식 오류)
String calculate(String expr) {
  expr.replace(" ", "");
  int opPos = -1;                           // 연산자 위치 (첫 글자는 부호일 수 있어 1부터 검사)
  for (int i = 1; i < (int)expr.length(); i++) {
    char c = expr.charAt(i);
    char prev = expr.charAt(i - 1);
    bool isOp = (c == '+' || c == '-' || c == '*' || c == '/' || c == '%');
    bool prevOp = (prev == '+' || prev == '-' || prev == '*' || prev == '/' || prev == '%');
    if (isOp && !prevOp) {                  // 앞 글자가 연산자면 부호(-)로 보고 건너뜀
      opPos = i;
      break;
    }
  }
  if (opPos < 0) return "ERR:FORMAT";
  String aStr = expr.substring(0, opPos);
  String bStr = expr.substring(opPos + 1);
  char op = expr.charAt(opPos);
  if (!isNumberText(aStr) || !isNumberText(bStr)) return "ERR:FORMAT";
  double a = aStr.toDouble();
  double b = bStr.toDouble();
  double r = 0;
  if (op == '+') r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) return "ERR:DIV0";
    r = a / b;
  }
  else if (op == '%') {
    if ((long)b == 0) return "ERR:DIV0";
    r = (long)a % (long)b;
  }
  Serial.println("계산: " + aStr + " " + String(op) + " " + bStr + " = " + numText(r));
  return numText(r);
}
// ----- [블록 끝: 계산기 calculate] -----

// ----- [블록 시작: 통신-UART] -----
#include <SoftwareSerial.h>   // 소프트웨어 시리얼 (코어 내장)
SoftwareSerial Serial2(RxPin, TxPin);       // 보드 간 UART용

// 통신 초기화: 보드 간 UART
void initComm() {
  Serial2.begin(UART_BAUD);
  pinUse(RxPin, "UART RX");
  pinUse(TxPin, "UART TX");
  Serial.println("통신: UART(SoftwareSerial) " + String(UART_BAUD) + "bps");
}

// 한 줄 송신: 상대 보드로 (줄 끝 \r\n)
void commSend(String msg) {
  Serial2.println(msg);
  Serial.println("[송신] " + msg);
}

// 한 줄 수신: 상대 보드에서 '\n'까지 읽어 반환, 없으면 ""
String commReceive() {
  if (!Serial2.available()) return "";
  String line = Serial2.readStringUntil('\n');
  line.trim();                              // '\r' 제거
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
// ----- [블록 끝: 통신-UART] -----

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
  // ----- [블록 시작: 명령-CALC] -----
  if (cmd == "CALC" || cmd == "ADD" || cmd == "SUB" || cmd == "MUL" || cmd == "DIV") {
    String expr = val;                      // CALC: "12+34"  /  ADD·SUB·MUL·DIV: CSV "12,34"
    if (cmd == "ADD") expr = csvField(val, 0) + "+" + csvField(val, 1);
    if (cmd == "SUB") expr = csvField(val, 0) + "-" + csvField(val, 1);
    if (cmd == "MUL") expr = csvField(val, 0) + "*" + csvField(val, 1);
    if (cmd == "DIV") expr = csvField(val, 0) + "/" + csvField(val, 1);
    String r = calculate(expr);
    if (r.startsWith("ERR:")) {
      showLCD(expr, "Error " + r.substring(4));
      sendFrame("ERR", r.substring(4));     // @ERR#DIV0!  @ERR#FORMAT!
    } else {
      showLCD(expr, "= " + r);
      sendFrame("RES", r);                  // @RES#46!
    }
    return;
  }
  // ----- [블록 끝: 명령-CALC] -----
  // ----- [블록 시작: 명령-LCD·RESET·HELP] -----
  if (cmd == "LCD") {                       // @LCD#Hello!  @LCD#Hello,World!  (CSV면 1줄,2줄)
    if (csvCount(val) >= 2) showLCD(csvField(val, 0), csvField(val, 1));
    else showLCD(val, "");
    if (REPLY_ACK) sendFrame("ACK", "LCD");
    return;
  }
  if (cmd == "RESET") {                     // reset  (과제 14주: 카운트 0, LED OFF, LCD 0)
    touchCount = 0;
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
  Serial.println(" GET TEMP|HUMI|DHT|TMP|LIGHT|POT (켠 센서만)");
  Serial.println(" 12+34 / -3.5*2 / 7/0 / CALC 1+2 / ADD 12,34 / SUB / MUL / DIV");
  Serial.println(" LCD 글자 / LCD 1줄,2줄 / RESET / HELP");
}

// 입력 이벤트·주기 작업: 터치 카운트 전송, 자동 보고
void checkEvents() {
}

// USE_ 스위치로 켠 장치만 초기화
void initDevices() {
  initI2C();
  initLCD();
}

void setup() {
  Serial.begin(115200);       // 시리얼 모니터 115200
  delay(200);
  Serial.println();
  Serial.println("=== TPL_D3_UART_Calc_B 시작 ===");
  initComm();                 // 통신 블록
  initDevices();              // 장치 블록
  showLCD("D3 B Calc", "");
  printHelp();
}

void loop() {
  if (receiveFrame()) {                       // ① 통신 채널에서 한 줄 수신·해석
    processFrame(sensorName, sensorValue);    // ② 명령 표 처리 → ③ sendFrame()으로 회신 → ④ showLCD()로 표시
  }
  serialMonitorInput();                       // 시리얼 모니터 입력 (통신 블록에 정의)
  checkEvents();                              // 터치·자동 보고
}
