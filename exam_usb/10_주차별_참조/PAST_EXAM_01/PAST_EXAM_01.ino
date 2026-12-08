// =====================================================================
// [코드명] PAST_EXAM_01
// [기능]   기말 통합 실기 평가 1번 — 학습용 복원 답안 (공식 답안 아님)
// [출처]   사물.pdf — 실제 작년 시험지 직접 분석
// [허용]   기존 실습 소스코드 반입은 허용. 자체 제작 응용 코드(이 파일)는
//          허용 여부 미확정 — 시험 전 교수님 확인 후 사용 여부 결정.
//
// [역할 전환]
//   ROLE_GATEWAY=1 → 게이트웨이(A보드) 코드 활성
//   ROLE_GATEWAY=0 → 엔드노드(B보드) 코드 활성
//   같은 파일을 각 보드에 한 번씩 컴파일/업로드:
//     → A보드: ROLE_GATEWAY=1 로 설정 후 컴파일·업로드
//     → B보드: ROLE_GATEWAY=0 으로 설정 후 컴파일·업로드
//   #if ROLE_GATEWAY ~ #else ~ #endif 로 코드 분기됨
//
// [시험지 원문 조건 — 사물.pdf]
//   엔드노드 1183 : 가속도센서, LED, 3색 RGB LED
//   게이트웨이 1184 : BT 연결
//   920.9MHz, 네트워크 ID 6, 7, 8 중 지정값 (문제에 따라 다름)
//   통신속도 115200 / 줄바꿈: 새줄
//
// [1] LoRa 명령 (게이트웨이 시리얼모니터 입력)
//   Get TEMP  → 엔드노드: 가속도센서 온도 → "TEMP 온도값" 송신
//              → 게이트웨이 출력: "수신 온도 값 : 26.5 도"
//   Touch INC → 엔드노드: 방향 LED 순환 → "LED 메시지" 송신
//              → 게이트웨이 출력: "LED 상태 : 메시지"
//              → 순환: 꺼짐→Up LED→Left LED→Down LED→Right LED→꺼짐 (화살표 기준)
//              → 메시지: LED 꺼짐, Up LED, Right LED, Down LED, Left LED (목록)
//   [!] 화살표 순서와 메시지 목록 순서가 시험지에서 불일치함 (Left/Right 위치).
//       화살표 기준을 따름: 꺼짐(0)→Up(1)→Left(2)→Down(3)→Right(4).
//   Red/Green/Blue 0~255 → 엔드노드 RGB PWM 독립 적용
//   [!] 시험지 "Red 0~555"는 오기로 판단, 0~255로 처리.
//
// [2] 블루투스 (게이트웨이, 올해 휴대폰 금지 시 ENABLE_BT=0 유지)
//   HC-06 이름: khjBT9080, 비번: 1183, baud: 115200
//   RoboRemo pressed x y\n: y<240→Get TEMP, y>=240→Touch INC
//   Slider ID: Red/Green/Blue, text field: 온도·LED 메시지 표시
//
// [작년 Mega vs 올해 ESP8266 차이]
//   Mega: Serial2(LoRa), Serial3(BT), 디지털 핀 충분 → 방향 LED 직접 연결.
//   ESP8266: SoftwareSerial(LoRa), 핀 부족 → 방향 LED 직접 연결 불가 (GPIO 개수 초과).
//     이 코드: USE_DIRECTION_EXPANDER=1 시 MCP23017(I2C) 가정 (실제 보유 여부 확인).
//              USE_DIRECTION_EXPANDER=0 시 방향 상태는 Serial 출력만 (부분 구현).
//   가속도센서: 시험지에 모델명 없음. 아래 코드는 MPU6050 가정.
//     실제 모델 다르면 readTemperature() 함수만 교체.
//
// [부품]  가속도센서(MPU6050 가정, I2C 0x68), 방향 LED 4개(MCP23017 GPA0~3 가정),
//         RGB LED(공통음극), HC-06, NodeMCU×2
// [라이브러리]  Wire, SoftwareSerial(내장)
// [핀 — 엔드노드]  LoRa TXD→D6(GPIO12) RXD→D5(GPIO14) / I2C SDA D2 SCL D1
//                  RGB R=D7 G=D8(GPIO15 주의) B=D3(GPIO0 부팅핀 주의)
// [핀 — 게이트웨이] LoRa TXD→D6 RXD→D5 / BT RX=D1 TX=D2 (I2C와 충돌; ENABLE_BT=1 시 주의)
// [시리얼]  115200 baud / 줄바꿈 옵션: 새줄
// [검증 상태] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// =====================================================================

#include <Arduino.h>
#include <Wire.h>
#include <stdlib.h>

// ===== [시험 수정 구간] =====
// [수정] 아래 네 값을 시험 조건에 맞게 변경
#define ROLE_GATEWAY 1              // [수정] A=게이트웨이=1, B=엔드노드=0
#define ENABLE_BT 0                 // 올해 휴대폰 금지 조건에서는 0 유지
#define NETWORK_ID 6                // [수정] 시험 문제에서 6, 7, 8 중 지정된 값으로 변경
#define END_ADDRESS 1183            // [수정] 전화번호 끝 4자리 (문제마다 다름)
// ===== [수정 구간 끝] =====

// [공통] 주소 계산: 게이트웨이는 엔드노드 주소+1
#define GW_ADDRESS (END_ADDRESS + 1)
#define LORA_BAUD 115200
#define BT_BAUD 115200
#define MPU_ADDR 0x68               // MPU6050: AD0=GND→0x68, AD0=HIGH→0x69

// [수정] ASCII_OFF_MESSAGE=1: LoRa로 "LED OFF" 전송 (ASCII, 안전)
//                           0: LoRa로 "LED 꺼짐" 전송 (UTF-8 한글; 모듈 지원 여부 미확인)
// 게이트웨이 수신부는 두 형식 모두 처리. 시험 채점이 한글 형식을 요구하면 1로 유지하고
// 게이트웨이가 "꺼짐"으로 변환하여 출력 — 현재 코드가 이미 그렇게 동작함.
#define ASCII_OFF_MESSAGE 1

#define USE_DIRECTION_EXPANDER 1    // MCP23017 없으면 0 (방향 LED Serial 출력만)
#define COMMON_ANODE 0              // RGB 공통음극=0, 공통양극=1
#define ROBO_TEMP_ID "temp"         // RoboRemo text field ID와 일치시킬 것
#define ROBO_LED_ID "led"

// [공통] 자신의 주소와 상대방 주소 계산
const int MY_ADDRESS = ROLE_GATEWAY ? GW_ADDRESS : END_ADDRESS;
const int PEER_ADDRESS = ROLE_GATEWAY ? END_ADDRESS : GW_ADDRESS;

#if defined(ARDUINO_AVR_MEGA2560) || defined(ARDUINO_AVR_MEGA)
  // ─── Mega ───────────────────────────────────────────────────────
  // [주의] Mega 5V TX → LoRa 3.3V RX: 레벨 변환 or 분압 필요. GND 공통.
  #define LoRaPort Serial2
  #define BtPort   Serial3
  // [!] 원문 Mega 핀 미기재. 아래는 제안 배선.
  const uint8_t directionPins[4] = {22, 23, 24, 25}; // Up, Left, Down, Right
  const uint8_t rgbPins[3]       = {5, 6, 7};        // R, G, B PWM

#elif defined(ESP8266)
  // ─── ESP8266 NodeMCU ─────────────────────────────────────────────
  #include <SoftwareSerial.h>
  // [공통] LoRa UART: RX=GPIO12(D6), TX=GPIO14(D5) → 모듈 TXD→D6, RXD→D5
  SoftwareSerial LoRaPort(12, 14);
  #if ROLE_GATEWAY && ENABLE_BT
    // [주의] 게이트웨이 BT: D1/D2 사용 (I2C와 핀 같음; 게이트웨이에 I2C 없으면 가능)
    // [주의] 엔드노드에서 I2C를 쓰므로 BT는 게이트웨이에만 적용.
    SoftwareSerial BtPort(5, 4); // RX=GPIO5(D1), TX=GPIO4(D2)
  #endif

  // [주의] 엔드노드 RGB 핀 배치:
  //   D8(GPIO15): 부팅 시 LOW 필요 → 외부 풀다운 적용; 부팅 중 GREEN 차단됨
  //   D3(GPIO0):  부팅 HIGH 필요 → BLUE LED를 D3에 달면 부팅 시 잠깐 켜질 수 있음
  const uint8_t rgbPins[3] = {13, 15, 0}; // R=GPIO13(D7), G=GPIO15(D8), B=GPIO0(D3)

#else
  #error "Arduino Mega 또는 ESP8266 NodeMCU 보드를 선택하세요."
#endif

// =====================================================================
// [공통] 통신 — 라인 읽기 / AT 설정 / 송신 / +RCV 길이 기반 파싱
// =====================================================================
String loraBuffer, usbBuffer, btBuffer;
const unsigned int MAX_LINE = 240;

// [공통] readLine(): 비블로킹 라인 읽기
//   port 의 가용 바이트를 소비하여 '\n' 만나면 line 에 담아 true 반환
//   '\r' 는 무시, 버퍼 초과 시 버퍼 초기화
//   [주의] '\n' 을 받기 전까지는 false 반환 → loop()에서 매 호출마다 확인 필요
bool readLine(Stream &port, String &buf, String &line) {
  while (port.available()) {
    char c = (char)port.read();
    if (c == '\n') {
      line = buf; buf = ""; line.trim();
      if (line.length()) return true;
    } else if (c != '\r') {
      if (buf.length() < MAX_LINE) buf += c; else buf = "";
    }
  }
  return false;
}

// [공통] parseInteger(): 문자열→정수 변환 (strtol 기반, 공백 무시)
bool parseInteger(String s, long &out) {
  s.trim();
  if (!s.length()) return false;
  char *end = nullptr;
  out = strtol(s.c_str(), &end, 10);
  return end != s.c_str() && *end == '\0';
}

// [공통] atCommand(): AT 명령 송신 → "+OK" 수신 시 true
//   timeout ms 안에 "+OK" 미수신 시 false 반환
bool atCommand(const String &cmd, unsigned long timeout = 1500) {
  LoRaPort.print(cmd + "\r\n");
  unsigned long t = millis();
  String line;
  while (millis() - t < timeout) {
    if (readLine(LoRaPort, loraBuffer, line)) {
      Serial.println(line);
      if (line == "+OK") return true;
      if (line.startsWith("+ERR")) return false;
    }
    delay(1);
  }
  Serial.println("AT 응답 없음: " + cmd);
  return false;
}

// [공통] loraSetup(): LoRa AT 초기 설정
//   PARAMETER, BAND, ADDRESS, NETWORKID 순서로 설정
void loraSetup() {
  LoRaPort.begin(LORA_BAUD);
  delay(500);
  bool ok = atCommand("AT");
  ok = atCommand("AT+PARAMETER=10,7,1,7") && ok;
  ok = atCommand("AT+BAND=920900000") && ok;
  ok = atCommand("AT+ADDRESS=" + String(MY_ADDRESS)) && ok;
  ok = atCommand("AT+NETWORKID=" + String(NETWORK_ID)) && ok;
  Serial.println(ok ? "LoRa Ready !!" : "LoRa 실패: 배선/baud/AT 확인");
}

// [공통] loraSend(): LoRa 송신
//   AT+SEND=<주소>,<길이>,<데이터>\r\n 형식 그대로 전송
void loraSend(int addr, const String &msg) {
  LoRaPort.print("AT+SEND=" + String(addr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[TX] " + msg);
}

// [공통] loraReceive(): LoRa 수신 파싱
//   +RCV=<주소>,<길이>,<데이터>,<RSSI>,<SNR> 형식을 파싱
//   길이 필드로 데이터 경계를 결정 → 데이터 내 쉼표 혼입 안전
bool loraReceive(String &payload, int &sender) {
  String line;
  while (readLine(LoRaPort, loraBuffer, line)) {
    if (!line.startsWith("+RCV=")) { Serial.println(line); continue; }
    int c1 = line.indexOf(',', 5);
    int c2 = line.indexOf(',', c1 + 1);
    long a, n;
    if (c1 < 6 || c2 <= c1 + 1 ||
        !parseInteger(line.substring(5, c1), a) ||
        !parseInteger(line.substring(c1 + 1, c2), n) ||
        n <= 0 || n > MAX_LINE) continue;
    int end = c2 + 1 + (int)n;
    if (end >= (int)line.length() || line.charAt(end) != ',') continue;
    sender = (int)a;
    payload = line.substring(c2 + 1, end);
    payload.trim();
    return true;
  }
  return false;
}

// =====================================================================
// [공통] RoboRemo 명령 정규화 — normalizeCommand()
//   입력 형식 → 정규화 출력:
//   [예시] "Get TEMP"              → "Get TEMP"       (대소문자 무관 통과)
//   [예시] "Touch INC"             → "Touch INC"
//   [예시] "pressed 320 120"       → y=120 < 240  → "Get TEMP"
//   [예시] "pressed 320 360"       → y=360 >= 240 → "Touch INC"
//   [예시] "Red 128"               → "Red 128"       (0~255 클램핑)
//   [예시] "red 300"               → "Red 255"       (대소문자 정규화 + 클램핑)
//   인식 불가 입력 → "" (빈 문자열) 반환
// =====================================================================
String normalizeCommand(String cmd) {
  cmd.trim();
  if (cmd.equalsIgnoreCase("Get TEMP"))   return "Get TEMP";
  if (cmd.equalsIgnoreCase("Touch INC"))  return "Touch INC";

  // [공통] RoboRemo pressed x y 처리 (버튼 탭 이벤트)
  if (cmd.startsWith("pressed ")) {
    String coords = cmd.substring(8); coords.trim();
    int sep = coords.indexOf(' ');
    long x, y;
    // [주의] 범위 초과 또는 파싱 실패 시 "" 반환
    if (sep < 0 ||
        !parseInteger(coords.substring(0, sep), x) ||
        !parseInteger(coords.substring(sep + 1), y) ||
        x < 0 || x > 640 || y < 0 || y > 480) return "";
    // [예시] y=120 → "Get TEMP" / y=360 → "Touch INC"
    return y < 240 ? "Get TEMP" : "Touch INC";
  }

  // [공통] RGB 슬라이더 처리: "Red 128" / "Green 0" / "Blue 255"
  int sep = cmd.indexOf(' ');
  long value;
  if (sep < 0 || !parseInteger(cmd.substring(sep + 1), value)) return "";
  String channel = cmd.substring(0, sep);
  if      (channel.equalsIgnoreCase("Red"))   channel = "Red";
  else if (channel.equalsIgnoreCase("Green")) channel = "Green";
  else if (channel.equalsIgnoreCase("Blue"))  channel = "Blue";
  else return "";
  // [공통] 0~255 범위로 클램핑
  value = constrain(value, 0L, 255L);
  return channel + " " + String(value);
}

// =====================================================================
// [A 게이트웨이] USB/BT 입력 → LoRa 전송 → 엔드노드 응답 출력
// ROLE_GATEWAY=1 일 때 이 블록이 활성화됨
// =====================================================================
#if ROLE_GATEWAY

// [공통] sendCommand(): 입력 정규화 후 LoRa 전송
void sendCommand(const String &input) {
  String cmd = normalizeCommand(input);
  if (!cmd.length()) { Serial.println("ERR: 명령 확인"); return; }
  loraSend(PEER_ADDRESS, cmd);
}

// [공통] displayResponse(): 엔드노드 응답 → 시리얼/BT 출력
//   "TEMP 26.5"   → "수신 온도 값 : 26.5 도"
//   "LED Off"     → "LED 상태 : LED 꺼짐"  (ASCII_OFF_MESSAGE=1 시 OFF→꺼짐 변환)
//   "LED Up LED"  → "LED 상태 : Up LED"
void displayResponse(const String &msg) {
  if (msg.startsWith("TEMP ")) {
    // [공통] 온도 응답 처리
    String value = msg.substring(5); value.trim();
    // [예시] 출력: "수신 온도 값 : 26.5 도"
    String line = "수신 온도 값 : " + value + " 도";
    Serial.println(line);
    #if ENABLE_BT
      // [공통] RoboRemo text field 업데이트
      BtPort.println(String(ROBO_TEMP_ID) + " " + value);
    #endif

  } else if (msg.startsWith("LED ")) {
    // [공통] LED 상태 응답 처리
    String state = msg.substring(4); state.trim();
    // [공통] ASCII 전송 시 "OFF" 수신 → 한글 "LED 꺼짐"으로 변환
    // [예시] "LED OFF" 수신 → state="OFF" → "LED 꺼짐"으로 치환
    // [예시] "LED Up LED" 수신 → state="Up LED" → 그대로 사용
    if (state == "OFF" || state == "꺼짐") state = "LED 꺼짐";
    // [예시] 출력: "LED 상태 : Up LED" / "LED 상태 : LED 꺼짐"
    String line = "LED 상태 : " + state;
    Serial.println(line);
    #if ENABLE_BT
      BtPort.println(String(ROBO_LED_ID) + " " + state);
    #endif

  } else {
    // [공통] 기타 메시지 (ERR 등) 그대로 출력
    Serial.println(msg);
  }
}

// ─── 게이트웨이 setup() / loop() ─────────────────────────────────
void setup() {
  Serial.begin(115200);
  #if ENABLE_BT
    BtPort.begin(BT_BAUD);
    Serial.println("BT 활성: RoboRemo 연결 후 사용");
  #endif
  loraSetup();
  Serial.println("명령: Get TEMP / Touch INC / Red 128 / Green 0 / Blue 255");
}

void loop() {
  String line; int sender;
  // [공통] USB 시리얼 입력 → LoRa 전송
  if (readLine(Serial, usbBuffer, line))             sendCommand(line);
  #if ENABLE_BT
    // [공통] BT 입력 → LoRa 전송 (ENABLE_BT=1 일 때만)
    if (readLine(BtPort, btBuffer, line))            sendCommand(line);
  #endif
  // [공통] LoRa 수신 → 응답 출력 (PEER_ADDRESS 에서 온 것만 처리)
  if (loraReceive(line, sender) && sender == PEER_ADDRESS) displayResponse(line);
}

// =====================================================================
// [B 엔드노드] 가속도센서 온도 / 방향 LED / RGB PWM
// ROLE_GATEWAY=0 일 때 이 블록이 활성화됨 (#else 이후)
// =====================================================================
#else

// [공통] 방향 LED 순환 상태
// 0=꺼짐, 1=Up, 2=Left, 3=Down, 4=Right → 다시 0
// [!] 시험지 화살표: 꺼짐→Up→Left→Down→Right (반시계)
//     시험지 메시지 목록: 꺼짐, Up, Right, Down, Left (목록 순서 다름)
//     화살표 기준을 따름. 채점 시 현장에서 확인.
// [예시] directionState=0 → "OFF" / =1 → "Up LED" / =2 → "Left LED"
const char *directionNames[5] = {
  "OFF",      // 0: 꺼짐 — ASCII_OFF_MESSAGE=1 시 "LED OFF" 전송
  "Up LED",   // 1
  "Left LED", // 2
  "Down LED", // 3
  "Right LED" // 4
};
int directionState = 0;

// [공통] RGB 각 채널의 현재 PWM 값 (독립 유지)
int rgbValue[3] = {0, 0, 0}; // R, G, B 현재값

const uint8_t EXPANDER_ADDR = 0x20; // MCP23017 기본 주소 (A0~A2 모두 GND)

// [공통] writeRegister(): MCP23017 레지스터 직접 쓰기
bool writeRegister(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr); Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

// [공통] readTemperature(): MPU6050 내부 칩 온도 읽기
//   MPU6050 레지스터 0x41(Hi), 0x42(Lo) → 16비트 raw 값
//   변환 공식: temp = raw / 340.0 + 36.53 (MPU6050 데이터시트 기준)
//   [주의] 칩 내부 온도 → 주변 공기 온도와 약 2~5°C 차이 있음
//   [수정] 센서 모델이 MPU6050이 아니면 이 함수만 교체
bool readTemperature(float &temp) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x41);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read(), lo = Wire.read();
  int16_t raw = (int16_t)(((uint16_t)hi << 8) | lo);
  // [예시] raw=5248 → temp = 5248/340.0 + 36.53 ≈ 51.9°C (칩 발열 반영)
  temp = raw / 340.0f + 36.53f;
  return true;
}

// [공통] showDirection(): 방향 LED 출력
//   Mega: 직접 digitalWrit / ESP8266: MCP23017 OLATA(0x14) 레지스터 비트 마스크
//   [예시] directionState=1(Up)   → bits = 1<<(1-1) = 0b00000001 → GPA0 ON
//   [예시] directionState=2(Left) → bits = 1<<(2-1) = 0b00000010 → GPA1 ON
//   [예시] directionState=0(꺼짐) → bits = 0 → 모두 OFF
void showDirection() {
  #if defined(ARDUINO_AVR_MEGA2560) || defined(ARDUINO_AVR_MEGA)
    for (int i = 0; i < 4; i++)
      digitalWrite(directionPins[i], directionState == (i + 1) ? HIGH : LOW);
  #elif defined(ESP8266) && USE_DIRECTION_EXPANDER
    // [공통] MCP23017 GPA0=Up, GPA1=Left, GPA2=Down, GPA3=Right
    uint8_t bits = (directionState == 0) ? 0 : (1 << (directionState - 1));
    if (!writeRegister(EXPANDER_ADDR, 0x14, bits))
      Serial.println("[오류] 방향 LED MCP23017 응답 없음");
  #else
    // [주의] USE_DIRECTION_EXPANDER=0: 물리 LED 출력 없음 (Serial만)
  #endif
  // [공통] 방향 상태는 항상 Serial에도 출력
  Serial.println(String("[방향 LED] ") + directionNames[directionState]);
}

// [공통] showRGB(): RGB LED PWM 출력
//   COMMON_ANODE=0(공통음극): 값 그대로 출력
//   COMMON_ANODE=1(공통양극): 값 반전(255-값) 출력
void showRGB() {
  for (int i = 0; i < 3; i++)
    analogWrite(rgbPins[i], COMMON_ANODE ? 255 - rgbValue[i] : rgbValue[i]);
}

// [공통] handleCommand(): 엔드노드 명령 처리
//   "Get TEMP"   → readTemperature() → LoRa "TEMP 값" 송신
//   "Touch INC"  → directionState 1 증가(5→0 순환) → showDirection() → LoRa "LED 메시지" 송신
//   "Red/Green/Blue N" → rgbValue[idx]=N → showRGB() (LoRa 응답 없음)
void handleCommand(String cmd) {
  cmd = normalizeCommand(cmd);
  if (!cmd.length()) { loraSend(PEER_ADDRESS, "ERR CMD"); return; }

  if (cmd == "Get TEMP") {
    // [공통] 온도 읽기 → LoRa 전송
    float temp;
    if (readTemperature(temp))
      // [예시] temp=26.5 → 송신: "TEMP 26.5"
      loraSend(PEER_ADDRESS, "TEMP " + String(temp, 1));
    else
      loraSend(PEER_ADDRESS, "ERR SENSOR");

  } else if (cmd == "Touch INC") {
    // [공통] 방향 순환: 0→1→2→3→4→0
    directionState = (directionState + 1) % 5;
    showDirection();
    // [공통] ASCII_OFF_MESSAGE=1: "LED OFF" 전송 → 게이트웨이가 "LED 꺼짐"으로 변환
    //        ASCII_OFF_MESSAGE=0: "LED 꺼짐" 전송 (UTF-8; 모듈 한글 지원 미확인)
    if (directionState == 0 && !ASCII_OFF_MESSAGE)
      loraSend(PEER_ADDRESS, "LED 꺼짐");
    else
      // [예시] directionState=1 → 송신: "LED Up LED"
      loraSend(PEER_ADDRESS, String("LED ") + directionNames[directionState]);

  } else {
    // [공통] RGB 채널 처리: "Red 128" → idx=0, val=128
    int sep = cmd.indexOf(' ');
    String ch  = cmd.substring(0, sep);
    int    val = cmd.substring(sep + 1).toInt();
    // [예시] "Red 128" → idx=0 → rgbValue[0]=128
    int idx = (ch == "Red") ? 0 : (ch == "Green") ? 1 : 2;
    rgbValue[idx] = val;
    showRGB();
    // [공통] 원문에 RGB 응답 요구 없음 — LoRa 송신 생략
  }
}

// ─── 엔드노드 setup() / loop() ───────────────────────────────────
void setup() {
  Serial.begin(115200);

  #if defined(ESP8266)
    // [공통] I2C 초기화: SDA=GPIO4(D2), SCL=GPIO5(D1)
    Wire.begin(4, 5);
    // [공통] ESP8266 analogWrite 범위 0~255 로 통일
    analogWriteRange(255);
    #if USE_DIRECTION_EXPANDER
      // [공통] MCP23017 IODIRA 레지스터: GPA0~3 출력(0), GPA4~7 입력(1) → 0xF0
      if (!writeRegister(EXPANDER_ADDR, 0x00, 0xF0))
        Serial.println("[!] MCP23017 없거나 배선 확인 필요");
    #else
      Serial.println("[주의] 방향 LED 물리 출력 없음 (부분 구현)");
    #endif
  #else
    Wire.begin();
    for (int i = 0; i < 4; i++) pinMode(directionPins[i], OUTPUT);
  #endif

  for (int i = 0; i < 3; i++) pinMode(rgbPins[i], OUTPUT);
  showDirection(); showRGB();

  // [공통] MPU6050 wake-up: 레지스터 0x6B = 0x00 (슬립 해제)
  if (!writeRegister(MPU_ADDR, 0x6B, 0x00))
    Serial.println("[!] 가속도센서 응답 없음 — 모델/주소/배선 확인");
  delay(100);

  loraSetup();
}

void loop() {
  String line; int sender;
  // [공통] LoRa 수신 → 명령 처리 (PEER_ADDRESS 에서 온 것만)
  if (loraReceive(line, sender) && sender == PEER_ADDRESS) handleCommand(line);
  // [공통] 단독 테스트용: USB 명령도 허용 (상대 없으면 LoRa 응답은 미수신)
  if (readLine(Serial, usbBuffer, line)) handleCommand(line);
}
#endif

// =====================================================================
// [실습 확인 순서]
// 1) A/B 각각 LoRa Ready !! 확인. USB 115200 / 새줄.
// 2) A: Get TEMP → B: 온도 읽기 → "수신 온도 값 : 26.5 도".
// 3) A: Touch INC × 5 → Up/Left/Down/Right/꺼짐 순환.
//    출력: "LED 상태 : Up LED" / "LED 상태 : LED 꺼짐" 등.
// 4) A: Red 255 / Green 128 / Blue 0 각각 → RGB 독립 유지.
// 5) A: pressed 320 120 → Get TEMP / pressed 320 360 → Touch INC.
// 6) BT 재현: CH13_Bluetooth_C로 먼저 HC-06 AT 설정 (khjBT9080/1183/115200).
//    ENABLE_BT=1, 게이트웨이 BT 핀 I2C 충돌 없는 환경에서만.
//
// [주요 오류 체크]
// ─ LoRa 응답 없음 → TXD→D6, RXD→D5 교차 연결 / 3V3 전원 / GND 공통 확인
// ─ 온도 센서 오류 → MPU6050 주소(0x68), SDA D2/SCL D1, wake-up 레지스터
// ─ 방향 LED 없음 → MCP23017 주소 0x20, GPA0~3 배선 / USE_DIRECTION_EXPANDER 확인
// ─ RGB 이상 → 공통음극 확인, D8(GPIO15) 부팅 핀, D3(GPIO0) 부팅 핀
// ─ 한글 깨짐 → ASCII_OFF_MESSAGE=1 확인, 게이트웨이에서 "꺼짐" 변환 처리 중
// ─ BT 충돌 → D1/D2는 I2C와 같은 핀; ENABLE_BT=0 유지하면 충돌 없음
//
// [미검증] 컴파일 성공 / 실제 하드웨어 검증 필요 / 공식 답안 아님
// =====================================================================
