# BLOCKS.md — 복사·붙여넣기 블록 모음 (06_기능별_교체템플릿)

> 분류: **[자체]** 이 USB용으로 만든 코드 (receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님).
> 장치 코드 안의 공식·변수명(RGBLED_Display, dht, myServo, lcd, lightSensorAddress, sendData 등)은 교재 원본에서 가져옴.
>
> **이 파일의 모든 코드 블록은 컴파일에 성공한 스케치에서 자동으로 잘라 온 것**이다 (`_build/blocks.js`).
> 각 블록 아래 `출처(컴파일된 파일)`가 그 스케치. 템플릿 .ino 파일에서 `[블록 시작: 이름]`을 Ctrl+F로 찾아 복사해도 같은 코드다.
> (`V_..._allon_stripped` = 모든 USE_ 스위치를 켜고 `#if USE_` 줄을 걷어낸 컴파일 확인판 — 블록 안에 `#if`가 남지 않게 하려고 사용)

## 0. 붙이는 규칙 (먼저 읽기)

| 블록 종류 | 어디에 붙이나 | 함께 필요한 것 |
|---|---|---|
| 통신 블록 | 템플릿의 `[블록 시작: 통신-○○]` ~ `[블록 끝: 통신-○○]`를 **통째로 교체** + 맨 위 `[시험 수정 구간: 통신]`도 같이 교체 | `pinUse()`(핀 점검), `parseFrame()`/`processFrame()`(뼈대) |
| 장치 블록 (입력·출력) | 전역 위치(함수 밖), 통신 블록보다 **위** 아무 곳 | 핀 상수(`#define ○○_PIN`), `pinUse()` — 없으면 `pinUse(...)` 줄만 지워도 됨 |
| init 함수 호출 | `initDevices()` 안에 `initDHT();`처럼 한 줄 추가 | – |
| 명령 처리 조각 | `processFrame()` 안 `[시험 수정 구간: 명령 처리]` 구간 (다른 `if` 블록 사이) | 해당 장치 블록 |
| 응답 표시 조각 | `processFrame()` 안 `[시험 수정 구간: 응답/표시 처리]` | `showLCD()` |
| 타이밍 블록 | 전역 위치 + `setup()`에 init 호출 + `loop()`에 `if (플래그) {...}` | – |

- 모든 통신 블록은 **같은 함수 4개**를 가진다: `void initComm()`, `void commSend(String msg)`, `String commReceive()`, `void serialMonitorInput()` → 통신 블록만 바꾸면 뼈대·명령 표는 그대로 동작.
- 공통 함수 이름: 한 줄 수신 `commReceive()` → 해석 `parseFrame(line)` → 명령 처리 `processFrame(cmd, val)` → 회신 `sendFrame(cmd, val)` → 표시 `showLCD(1줄, 2줄)`.
- 장치 블록 안의 `pinUse(핀, "이름")`은 부팅 때 `[핀] D7(GPIO13) = DHT22`를 출력하고 같은 핀을 두 장치가 쓰면 `[핀 경고]`를 출력한다.
- 핀 상수 기본값은 템플릿 `[시험 수정 구간: 핀·상수]` 참고 (LED_PIN D4, RGB D7/D8/D3, SERVO_PIN D7, DHT_PIN D7, TOUCH_PIN D0, ANALOG_PIN A0, LCD_ADDR 0x27, BH1750_ADDR 0x23).

---

## 1. 뼈대 (모든 템플릿 공통)

### 1-1. 핀 점검 `pinUse()` — 전역 맨 위 (모든 장치·통신 블록이 호출)
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 1-2. 공통 도구 — CSV 분리 `csvField/csvCount`, 숫자 검사 `isNumberText`, 숫자 출력 `numText`
- 어디에: 전역 (핀 점검 다음). RGB·계산기·명령 표가 사용.
- 예: `csvField("12,34", 1)` → `"34"`, `csvCount("255,0,128")` → 3, `isNumberText("-3.5")` → true, `numText(46.0)` → `"46"`, `numText(3.5)` → `"3.50"`
- 필요한 상수: `#define CALC_DECIMALS 2`
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 1-3. 프레임 해석 `parseFrame()` — 두 형식 + 평문 (교재 12·13장 `@CMD#VAL!` / 과제 13주 `!CMD@VAL#`)
- 어디에: 전역. 필요한 상수 = 템플릿 `[시험 수정 구간: 프레임]` (과제 13주 `!CMD@VAL#` 형식이면 세 줄을 `'!'` `'@'` `'#'`):
```cpp
// ===== [시험 수정 구간: 프레임] =====  과제 13주 형식 !CMD@VAL# 로 바꾸려면 세 줄을 '!' '@' '#'
#define FRAME_START      '@'   // 시작 문자 (교재 12·13장)
#define FRAME_SEP        '#'   // 구분 문자
#define FRAME_END        '!'   // 끝 문자
#define ACCEPT_ALT_FRAME 1     // 1: 다른 형식(@CMD#VAL! ↔ !CMD@VAL#)도 받아 줌
#define ACCEPT_PLAIN     1     // 1: 프레임 문자 없는 평문도 받음 (LED ON, LED=1, GET TEMP, 12+34, 3, reset)
#define REPLY_FRAME      1     // 1: 응답을 프레임으로 @TEMP#24.5!  /  0: 평문 TEMP=24.5
#define REPLY_ACK        1     // 1: 제어 명령 실행 후 @ACK#LED! 회신 / 0: 회신 안 함
// ===== [수정 구간 끝] =====
```
<sub>출처(컴파일된 파일): `TPL_01_Serial_Master`</sub>
- 결과는 전역 `sensorName`(대문자 명령) / `sensorValue`(값)에 들어감. 해석 예:

| 입력 한 줄 | sensorName | sensorValue |
|---|---|---|
| `@LED#1!` | LED | 1 |
| `!LED@ON#` (ALT) | LED | ON |
| `@GET#TEMP` (끝 문자 없음) | GET | TEMP |
| `@RESET!` | RESET | (빈 값) |
| `led on` / `LED=1` | LED | on / 1 |
| `12+34` / `-3*2` | CALC | 12+34 / -3*2 |
| `3` | NUM | 3 |
| `RES=46` (상대의 평문 응답) | RES | 46 |
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 1-4. 수신·회신 `receiveFrame()` / `sendFrame()`
- 어디에: 전역. 필요한 전역: `String frameStr, sensorName, sensorValue; int replyTo; #define TO_COMM 0; #define TO_SERIAL 1` + `REPLY_FRAME` 상수.
- `sendFrame("TEMP", "24.5")` → `@TEMP#24.5!` (REPLY_FRAME 0이면 `TEMP=24.5`)를 명령이 온 곳(replyTo)으로 보냄.
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 1-5. loop 모양 (모든 템플릿 동일)
```cpp
void loop() {
  if (receiveFrame()) {                       // ① 통신 채널에서 한 줄 수신·해석
    processFrame(sensorName, sensorValue);    // ② 명령 표 처리 → ③ sendFrame()으로 회신 → ④ showLCD()로 표시
  }
  serialMonitorInput();                       // 시리얼 모니터 입력 (통신 블록에 정의)
  checkEvents();                              // 터치·자동 보고
}
```

---

## 2. 통신 블록 (같은 함수 4개 — 통째로 교체)

### 2-1. 시리얼 모니터 (12장)
```cpp
// ===== [시험 수정 구간: 통신] =====  통신 = 시리얼 모니터 (115200 고정, 줄 끝 "새 줄" 또는 "Both NL & CR")
// (바꿀 것 없음)
// ===== [수정 구간 끝] =====
```
<sub>출처(컴파일된 파일): `TPL_01_Serial_Master`</sub>
```cpp
// ----- [블록 시작: 통신-Serial] -----
// 통신 초기화: 시리얼 모니터 (Serial.begin은 setup에서 이미 실행)
void initComm() {
  Serial.println("통신: 시리얼 모니터 115200bps");
}

// 한 줄 송신: 시리얼 모니터에 출력
void commSend(String msg) {
  Serial.println(msg);
}

// 한 줄 수신: 시리얼 모니터에서 '\n'까지 읽어 반환, 없으면 ""
String commReceive() {
  if (!Serial.available()) return "";
  String line = Serial.readStringUntil('\n');
  line.trim();                              // "Both NL & CR"의 '\r' 제거
  return line;
}

// 시리얼 모니터 입력: Serial 자체가 통신 채널(commReceive)이므로 할 일 없음
void serialMonitorInput() {
}
// ----- [블록 끝: 통신-Serial] -----
```
<sub>출처(컴파일된 파일): `TPL_01_Serial_Master`</sub>

### 2-2. 보드 간 UART — SoftwareSerial (12장 응용)
- 배선: 이 보드 D5(TX) → 상대 D6(RX), 이 보드 D6(RX) ← 상대 D5(TX), **GND끼리 연결**. 두 보드 같은 UART_BAUD.
```cpp
// ===== [시험 수정 구간: 통신] =====  통신 = 보드 간 UART (SoftwareSerial) — 두 보드 TX↔RX 교차, GND끼리 연결
#define UART_BAUD   9600      // 두 보드 동일하게 (SoftwareSerial은 9600~38400 권장)
#define RxPin       12        // D6(GPIO12) ← 상대 보드 TX(D5)
#define TxPin       14        // D5(GPIO14) → 상대 보드 RX(D6)
#define LOCAL_TEST  0         // 1: 시리얼 모니터 입력을 상대에게 안 보내고 이 보드에서 직접 처리 (상대 없이 단독 시험)
// ===== [수정 구간 끝] =====
```
<sub>출처(컴파일된 파일): `TPL_02_UART_Master`</sub>
```cpp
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
```
<sub>출처(컴파일된 파일): `TPL_02_UART_Master`</sub>

### 2-3. 블루투스 HC-06 — Serial3 (13장)
- 배선: HC-06 VCC-3V3, GND-GND, TXD-D6, RXD-D7. 폰 앱이 줄바꿈 없이 보내도 처리(끝 문자 또는 300ms).
```cpp
// ===== [시험 수정 구간: 통신] =====  통신 = 블루투스 HC-06 (교재 13장 Serial3) — 폰 앱 또는 PC 블루투스 터미널
#define BT_BAUD     9600      // HC-06 공장값 9600 / 교재 실험 13-1 이후 38400 / 과제 13주 57600
#define RxPin       12        // D6(GPIO12) ← HC-06 TXD
#define TxPin       13        // D7(GPIO13) → HC-06 RXD
#define BT_TIMEOUT  300       // 줄바꿈 없이 보내는 앱 대비: 마지막 글자 후 300ms 지나면 한 줄로 처리
#define LOCAL_TEST  0         // 1: 시리얼 모니터 입력을 폰으로 안 보내고 이 보드에서 직접 처리 (단독 시험)
// ===== [수정 구간 끝] =====
```
<sub>출처(컴파일된 파일): `TPL_03_BT_Master`</sub>
```cpp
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
```
<sub>출처(컴파일된 파일): `TPL_03_BT_Master`</sub>

### 2-4. LoRa RYLR896 — Serial2 + sendData (14장, LORA_PROTOCOL §3과 같은 함수)
- 배선: VDD-3V3(5V 금지), GND-GND, TXD-D6, RXD-D5. A=116 / B=115 / NETWORKID 6.
- RC522와 같이 쓰면 `RxPin 0`(D3), `TxPin 2`(D4) — PIN_COMBINATIONS.md C05.
```cpp
// ===== [시험 수정 구간: 통신] =====  통신 = LoRa RYLR896 (교재 14장, UART AT 명령) — LORA_PROTOCOL.md §1~3
#define MY_ADDRESS   116       // 내 LoRa 주소 (A 게이트웨이=116, B 엔드노드=115, 과제 14주는 1184/1183)
#define PEER_ADDRESS 115       // 상대 LoRa 주소
#define NETWORK_ID   6         // 두 보드 동일
#define RxPin        12        // D6(GPIO12) ← LoRa TXD   (RC522와 같이 쓰면 0 = D3)
#define TxPin        14        // D5(GPIO14) → LoRa RXD   (RC522와 같이 쓰면 2 = D4)
#define LOCAL_TEST   0         // 1: 시리얼 모니터 입력을 상대에게 안 보내고 이 보드에서 직접 처리 (상대 없이 단독 시험)
// ===== [수정 구간 끝] =====
```
<sub>출처(컴파일된 파일): `TPL_04_LoRa_Master_A`</sub>
```cpp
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
```
<sub>출처(컴파일된 파일): `TPL_04_LoRa_Master_A`</sub>

### 2-5. 시리얼 + 두 번째 채널 동시 (TPL_05_MultiChannel)
- 위 2-2~2-4의 코드를 `#if CH2_TYPE == 1/2/3`으로 묶고 `serialMonitorInput()`만 아래처럼 바꾼 것. 시리얼에서 `>`로 시작하면 상대에게 전달, 아니면 이 보드에서 처리(답은 시리얼로).
```cpp
// ===== [시험 수정 구간: 통신] =====  통신 = 시리얼 모니터 + 두 번째 채널 1개 (둘 다 같은 processFrame, 답은 명령이 온 쪽으로)
#define CH2_TYPE     3         // 두 번째 채널: 1 = UART(보드 간 SoftwareSerial)  2 = 블루투스 HC-06  3 = LoRa RYLR896
#define SEND_PREFIX  '>'       // 시리얼 모니터에서 '>'로 시작하면 두 번째 채널(상대)로 전달 (예: >@GET#TEMP!), 아니면 이 보드에서 처리
#define UART_BAUD    9600      // (CH2_TYPE 1) 두 보드 동일
#define BT_BAUD      9600      // (CH2_TYPE 2) HC-06 공장값 9600 / 교재 38400 / 과제 13주 57600
#define BT_TIMEOUT   300       // (CH2_TYPE 2) 줄바꿈 없는 앱 대비 300ms
#define MY_ADDRESS   116       // (CH2_TYPE 3) 내 LoRa 주소
#define PEER_ADDRESS 115       // (CH2_TYPE 3) 상대 LoRa 주소
#define NETWORK_ID   6         // (CH2_TYPE 3) 두 보드 동일
#define RxPin        12        // D6(GPIO12) ← 상대 TX / HC-06 TXD / LoRa TXD
#if CH2_TYPE == 2
#define TxPin        13        // D7(GPIO13) → HC-06 RXD (교재 13장)
#else
#define TxPin        14        // D5(GPIO14) → 상대 RX / LoRa RXD
#endif
// ===== [수정 구간 끝] =====
```
<sub>출처(컴파일된 파일): `TPL_05_MultiChannel`</sub>

---

## 3. 입력 블록

### 3-1. 터치·버튼 에지 + 디바운스 (5장, 폴링)
- 필요한 상수: `#define TOUCH_PIN D0` / `#define TOUCH_MODE INPUT`(버튼은 INPUT_PULLUP, D0은 풀업 없음) / `#define TOUCH_ON_RELEASE 1`
- 사용: `initTouch();` (setup) → loop에서 `if (touchPressed()) { touchCount++; ... }`
```cpp
// ----- [블록 시작: 입력-터치·버튼 에지] -----
boolean lastTouch = LOW;           // 이전 상태 (교재 5-2 변수명)
unsigned long lastTouchTime = 0;   // 마지막 상태 변화 시간 (디바운스)
#define DEBOUNCE_MS 50             // 50ms 안의 떨림은 무시

// 터치/버튼 핀 초기화
void initTouch() {
  pinMode(TOUCH_PIN, TOUCH_MODE);
  lastTouch = digitalRead(TOUCH_PIN);
  pinUse(TOUCH_PIN, "TOUCH");
}

// 한 번 입력되면 true (폴링 + 디바운스). TOUCH_ON_RELEASE 1: HIGH→LOW, 0: LOW→HIGH
bool touchPressed() {
  boolean currentTouch = digitalRead(TOUCH_PIN);
  bool event = false;
  if (currentTouch != lastTouch && millis() - lastTouchTime > DEBOUNCE_MS) {
    lastTouchTime = millis();
    if (TOUCH_ON_RELEASE && lastTouch == HIGH && currentTouch == LOW) event = true;
    if (!TOUCH_ON_RELEASE && lastTouch == LOW && currentTouch == HIGH) event = true;
    lastTouch = currentTouch;
  }
  return event;
}
// ----- [블록 끝: 입력-터치·버튼 에지] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 3-2. PIR 에지 (5장, 폴링)
- 필요한 상수: `#define PIR_PIN D4`
- 사용: `initPIR();` → loop에서 `int e = pirEdge(); if (e == 1) ...움직임 시작; if (e == -1) ...끝`
```cpp
// ----- [블록 시작: 입력-PIR 에지] -----
int lastPir = LOW;            // 이전 PIR 상태

// PIR 핀 초기화 (교재 5-4: INPUT)
void initPIR() {
  pinMode(PIR_PIN, INPUT);
  lastPir = digitalRead(PIR_PIN);
  pinUse(PIR_PIN, "PIR");
}

// PIR 변화: 1 = 움직임 시작(LOW→HIGH, 상승 에지), -1 = 끝(HIGH→LOW), 0 = 변화 없음
int pirEdge() {
  int now = digitalRead(PIR_PIN);
  int edge = 0;
  if (lastPir == LOW && now == HIGH) edge = 1;
  if (lastPir == HIGH && now == LOW) edge = -1;
  lastPir = now;
  return edge;
}
// ----- [블록 끝: 입력-PIR 에지] -----
```
<sub>출처(컴파일된 파일): `V_TPL_06_allon_stripped`</sub>

### 3-3. 가변저항 (6장)
- 필요한 상수: `#define ANALOG_PIN A0` · 사용: `int v = readPot();` (0~1023, 서보 각도는 `map(v,0,1023,0,180)`)
```cpp
// ----- [블록 시작: 입력-가변저항] -----
// 가변저항 초기화 (핀 등록만)
void initPot() {
  pinUse(ANALOG_PIN, "POT");
}

// 가변저항 AD값 0~1023  (전압 mV = 값 * 3300 / 1023)
int readPot() {
  int adcRValue = analogRead(ANALOG_PIN);
  adcRValue = constrain(adcRValue, 0, 1023);
  return adcRValue;
}
// ----- [블록 끝: 입력-가변저항] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 3-4. TMP36 (6장)
- 필요한 상수: `#define ANALOG_PIN A0` (가변저항과 A0 공유 불가) · 사용: `String t = readTMP36();`
```cpp
// ----- [블록 시작: 입력-TMP36] -----
// TMP36 초기화 (A0는 설정 불필요, 핀 등록만)
void initTMP36() {
  pinUse(ANALOG_PIN, "TMP36");
}

// TMP36 온도(℃) 문자열 — 교재 6-1 공식: 전압 = AD*3.3/1023, 온도 = 전압*100 - 50
String readTMP36() {
  int getTempC = analogRead(ANALOG_PIN);
  float voltage = getTempC * 3.3 / 1023.0;
  float tempC = voltage * 100 - 50;
  return String(tempC, 1);
}
// ----- [블록 끝: 입력-TMP36] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 3-5. DHT22 + NaN 검사 (6장)
- 필요한 상수: `#define DHT_PIN D7` · 라이브러리: DHT sensor library + Adafruit Unified Sensor
- 사용: `initDHT();` → `String t = readTemp(); if (t == "") {실패 처리}` (실패 시 빈 문자열)
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 3-6. BH1750 조도 — raw Wire (10장, 라이브러리 미사용)
- 필요한 상수: `#define BH1750_ADDR 0x23` · `initI2C();` 다음 `initLight();` · 사용: `String lux = readLight();`
```cpp
// ----- [블록 시작: I2C 시작] -----
#include <Wire.h>             // I2C 라이브러리 (코어 내장)
// I2C 시작: SDA=D2(GPIO4), SCL=D1(GPIO5) 고정
void initI2C() {
  Wire.begin();
  pinUse(D1, "I2C SCL");
  pinUse(D2, "I2C SDA");
}
// ----- [블록 끝: I2C 시작] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>
```cpp
// ----- [블록 시작: 입력-BH1750] -----
byte lightSensorAddress = BH1750_ADDR;  // 7비트 조도센서 주소 (교재 변수명)
byte lightSensorCmd = 0x10;             // 연속 고해상도(H-resolution) 모드

// BH1750 시작: 측정 모드 명령을 한 번 보냄 (Wire.begin은 initI2C에서)
void initLight() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);
  byte err = Wire.endTransmission();
  if (err != 0) Serial.println("BH1750 응답 없음 (배선, 주소 0x23 확인)");
}

// 조도(lux) 문자열 "123.3", 실패면 ""  — 교재 10-4 공식: (첫바이트*256 + 둘째바이트) / 1.2
String readLight() {
  byte numReadByte = 2;
  Wire.requestFrom(lightSensorAddress, numReadByte);
  if (Wire.available() < 2) {             // 교재의 while 대기 대신 검사 (센서 없을 때 멈춤 방지)
    Serial.println("BH1750 읽기 실패 !");
    return "";
  }
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  float lux = (firstByte * 256 + secondByte) / 1.2;
  return String(lux, 1);
}
// ----- [블록 끝: 입력-BH1750] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 3-7. RC522 UID 문자열 (11장)
- 필요한 상수: `#define RFID_SS_PIN D8` / `#define RFID_RST_PIN D0` (RST를 3V3에 직접 연결하면 255) · 라이브러리: MFRC522
- 사용: `initRFID();` → loop에서 `String uid = readUID(); if (uid != "") { ... }`
- 등록 태그 비교 예: `if (uid == "0A1B2C3D") { 허가 }` — 교재 11-2 방식 UID와 비교할 땐 앞 '0' 보충 줄을 지움.
```cpp
// ----- [블록 시작: 입력-RC522 UID] -----
#include <SPI.h>              // SPI (코어 내장)
#include <MFRC522.h>          // MFRC522 (GithubCommunity)
MFRC522 mfrc522(RFID_SS_PIN, RFID_RST_PIN);  // 교재 변수명

// RC522 시작: SPI 핀 고정 SCK=D5 MISO=D6 MOSI=D7 (LoRa D5/D6과 충돌 → LoRa를 D3/D4로)
void initRFID() {
  SPI.begin();
  mfrc522.PCD_Init();
  pinUse(D5, "SPI SCK");
  pinUse(D6, "SPI MISO");
  pinUse(D7, "SPI MOSI");
  pinUse(RFID_SS_PIN, "RC522 SS");
  if (RFID_RST_PIN != 255) pinUse(RFID_RST_PIN, "RC522 RST");
}

// 새 태그 UID를 "0A1B2C3D" 문자열로 반환, 태그 없으면 ""
// (교재 11-2는 String(바이트, HEX)만 써서 0x0A → "a"처럼 앞 0이 빠짐. 교재 UID와 비교할 땐 '0' 보충 줄 삭제)
String readUID() {
  if (!mfrc522.PICC_IsNewCardPresent()) return "";
  if (!mfrc522.PICC_ReadCardSerial()) return "";
  String tagID = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
    tagID += String(mfrc522.uid.uidByte[i], HEX);
  }
  tagID.toUpperCase();
  mfrc522.PICC_HaltA();       // 같은 태그 반복 읽기 방지
  return tagID;
}
// ----- [블록 끝: 입력-RC522 UID] -----
```
<sub>출처(컴파일된 파일): `V_TPL_06_allon_stripped`</sub>

---

## 4. 출력 블록

### 4-1. LED ON/OFF + PWM (4장·7장, analogWriteRange(1023))
- 필요한 상수: `#define LED_PIN D4` / `#define LED_ACTIVE_LOW 1` (외부 LED는 0)
- 사용: `initLED();` → `setLED(true)`, `setLED(false)`, `setPWM(512)`
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 4-2. RGB — 이름 / 번호 / CSV / 9자리 / PWM 혼합 (4장·12장)
- 필요한 상수: `#define RGB_R_PIN D7` `#define RGB_G_PIN D8` `#define RGB_B_PIN D3` `#define RGB_ANODE 0` · 공통 도구(csvField 등) 필요
- 사용: `initRGB();` → `RGBLED_Display(1)`(빨강) / `setRGB(255,0,128)` / `setRGBByText("RED")` / `setRGBByText("255,0,128")` / `setRGBByText("255000128")`
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 4-3. 서보 (7장, attach(핀,500,2400))
- 필요한 상수: `#define SERVO_PIN D7` · 사용: `initServo();` → `setServo(90);`
```cpp
// ----- [블록 시작: 출력-서보] -----
#include <Servo.h>            // 서보 라이브러리 (코어 내장)
Servo myServo;                // 교재 변수명
int servoAngle = 90;          // 현재 각도

// 서보 초기화: 교재 attach(핀, 500, 2400), 90도로 시작
void initServo() {
  myServo.attach(SERVO_PIN, 500, 2400);
  setServo(90);
  pinUse(SERVO_PIN, "SERVO");
}

// 서보 각도 0~180
void setServo(int angle) {
  angle = constrain(angle, 0, 180);
  servoAngle = angle;
  myServo.write(angle);
}
// ----- [블록 끝: 출력-서보] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 4-4. I2C LCD `showLCD()` — 16칸 공백 채움, `°` 자동 변환 (10장)
- 필요한 상수: `#define LCD_ADDR 0x27` · `initI2C(); initLCD();` · 사용: `showLCD("Temp: 24.5°C", "Humi: 40.1 %");`
- LCD가 없을 때: 아래 블록에서 `#include`~`initLCD()` 부분과 `lcd.` 4줄을 지우면 시리얼에만 `[LCD] ...`로 출력 (템플릿은 USE_LCD 0이 그 상태).
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

---

## 5. 타이밍 블록

### 5-1. millis 주기 (1장 실험 1-7 방식) — 템플릿 `checkEvents()` 안
- 필요한 전역·상수: `unsigned long lastAutoTime = 0;` / `#define AUTO_MS 5000` / `#define AUTO_ITEM "POT"`
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 5-2. Ticker 플래그 (9장)
- 필요한 상수: `#define TICKER_MS 1000` · `initTicker();` → loop: `if (tickerFlag) { tickerFlag = false; ...주기 작업... }`
```cpp
// ----- [블록 시작: 타이밍-Ticker 플래그] -----
#include <Ticker.h>           // Ticker (코어 내장)
Ticker ticker;                // Ticker 객체
volatile bool tickerFlag = false;
int tickerCount = 0;

// Ticker 콜백: 플래그만 세움 (센서 읽기·송신은 loop에서)
void IRAM_ATTR onTicker() {
  tickerFlag = true;
}

// Ticker 시작 (교재 9-1: blinker.attach(초, 함수) / 여기선 attach_ms(밀리초, 함수)). 정지: ticker.detach()
void initTicker() {
  ticker.attach_ms(TICKER_MS, onTicker);
}
// ----- [블록 끝: 타이밍-Ticker 플래그] -----
```
<sub>출처(컴파일된 파일): `V_TPL_06_allon_stripped`</sub>

### 5-3. Timer1 플래그 (9장, timer1_write(5000000) = 1초)
- 필요한 상수: `#define TIMER1_MS 1000` (최대 1677) · `initTimer1();` → loop: `if (timer1Flag) { timer1Flag = false; ... }`
```cpp
// ----- [블록 시작: 타이밍-Timer1 플래그] -----
volatile bool timer1Flag = false;
int timer1Count = 0;

// Timer1 ISR: 플래그만 세움
void IRAM_ATTR onTimer1() {
  timer1Flag = true;
}

// Timer1 시작 (교재 9-3): 80MHz/16 = 5MHz → timer1_write(5000000) = 1초. 정지: timer1_disable()
void initTimer1() {
  timer1_attachInterrupt(onTimer1);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
  timer1_write((uint32_t)TIMER1_MS * 5000);
}
// ----- [블록 끝: 타이밍-Timer1 플래그] -----
```
<sub>출처(컴파일된 파일): `V_TPL_06_allon_stripped`</sub>

### 5-4. HW 인터럽트 플래그 (8장, IRAM_ATTR + volatile)
- 필요한 상수: `#define INT_PIN D4` `#define INT_MODE RISING` `#define INT_DEBOUNCE_MS 200` · D0은 인터럽트 불가
- `initInterrupt();` → loop: `if (intFlag) { intFlag = false; ...intCount 사용... }`
```cpp
// ----- [블록 시작: 타이밍-HW 인터럽트 플래그] -----
volatile bool intFlag = false;          // ISR이 세우고 loop가 내림
volatile int intCount = 0;              // 인터럽트 횟수
volatile unsigned long lastIntTime = 0; // 마지막 인정 시간 (떨림 제거)

// ISR: IRAM_ATTR 필수, 짧게 — Serial·delay 금지 (교재 원본은 ISR 안에서 Serial을 쓰지만 권장 안 함)
void IRAM_ATTR onPinISR() {
  unsigned long now = millis();
  if (now - lastIntTime > INT_DEBOUNCE_MS) {
    lastIntTime = now;
    intCount++;
    intFlag = true;
  }
}

// 인터럽트 설정 (교재 8-4: attachInterrupt(digitalPinToInterrupt(핀), ISR, RISING))
void initInterrupt() {
  pinMode(INT_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INT_PIN), onPinISR, INT_MODE);
  pinUse(INT_PIN, "INT");
}
// ----- [블록 끝: 타이밍-HW 인터럽트 플래그] -----
```
<sub>출처(컴파일된 파일): `V_TPL_06_allon_stripped`</sub>

### 5-5. DeepSleep (15장)
- `goDeepSleep(10);` → 10초 뒤 D0↔RST 연결로 깨어나 setup()부터 다시. 외부 깨우기는 터치 S → RST.
```cpp
// ----- [블록 시작: 수면-DeepSleep] -----
// 깊은 수면 sec초 → D0(GPIO16)↔RST 연결돼 있으면 깨어나 setup()부터 다시 시작 (업로드 때는 D0-RST 분리)
void goDeepSleep(int sec) {
  Serial.println("DeepSleep " + String(sec) + "초");
  delay(100);                 // 시리얼 출력 마무리
  ESP.deepSleep((uint64_t)sec * 1000000ULL);
}
// ----- [블록 끝: 수면-DeepSleep] -----
```
<sub>출처(컴파일된 파일): `V_TPL_06_allon_stripped`</sub>

---

## 6. 계산기 `calculate()` — a 연산자 b, 음수·실수·0나누기

- 지원: `12+34`→46, `-3.5*-2`→7, `7/2`→3.50, `7/0`→ERR:DIV0, `10%3`→1, `12 + 34`(공백), `abc`→ERR:FORMAT
- 공통 도구(isNumberText, numText) 필요.
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

---

## 7. 명령 처리 조각 (processFrame 안에 붙임)

### 7-1. LED
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-2. PWM
```cpp
  // ----- [블록 시작: 명령-PWM] -----
  if (cmd == "PWM") {                       // @PWM#512!  (0~1023)
    if (!isNumberText(val)) { sendFrame("ERR", "PWM_VAL"); return; }
    setPWM(val.toInt());
    showLCD("PWM", String(ledLevel) + "/1023");
    if (REPLY_ACK) sendFrame("ACK", "PWM");
    return;
  }
  // ----- [블록 끝: 명령-PWM] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-3. RGB
```cpp
  // ----- [블록 시작: 명령-RGB] -----
  if (cmd == "RGB") {                       // @RGB#RED!  @RGB#2!  @RGB#255,0,128!  @RGB#255000128!
    if (!setRGBByText(val)) { sendFrame("ERR", "RGB_VAL"); return; }
    showLCD("RGB", val);
    if (REPLY_ACK) sendFrame("ACK", "RGB");
    return;
  }
  // ----- [블록 끝: 명령-RGB] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-4. SERVO
```cpp
  // ----- [블록 시작: 명령-SERVO] -----
  if (cmd == "SERVO") {                     // @SERVO#90!  (0~180)
    if (!isNumberText(val)) { sendFrame("ERR", "SERVO_VAL"); return; }
    setServo(val.toInt());
    showLCD("SERVO", String(servoAngle) + "°");
    if (REPLY_ACK) sendFrame("ACK", "SERVO");
    return;
  }
  // ----- [블록 끝: 명령-SERVO] -----
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-5. GET (TEMP/HUMI/DHT/TMP/LIGHT/POT) — `readItem()` 사용
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-6. CALC / ADD·SUB·MUL·DIV (CSV)
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-7. LCD 문자 / RESET(과제 14주) / HELP
- 아래는 장치를 모두 켠 판이라 RESET 안에 `setLED(false)`, `RGBLED_Display(0)`가 있음 → 없는 장치 줄은 지운다.
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-8. 응답 표시 (상대가 보낸 결과 → 표시만, 회신 금지)
```cpp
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
```
<sub>출처(컴파일된 파일): `V_TPL_01_allon_stripped`</sub>

### 7-9. 새 명령 만들기 (예: TPL_D2의 BRIGHT — if 블록 하나 복사 후 이름·동작만 바꿈)
```cpp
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
```
<sub>출처(컴파일된 파일): `TPL_D2_BT_RGB_PWM`</sub>
