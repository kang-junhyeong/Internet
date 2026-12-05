/*
 * ==================================================================
 * 코드명   : L08_06_FullSystem_A_Gateway
 * 분류     : [자체] 보충/응용 (실험 14-3 양방향 + 10장 I2C LCD + 시리얼 메뉴 종합)
 * 구현 기능: 시리얼 메뉴로 엔드노드(115)에 명령 프레임 전송, 응답·터치 이벤트를 받아
 *            시리얼과 I2C LCD(16x2)에 상태 표시. 응답이 3초 안에 없으면 [타임아웃] 출력(멈추지 않음)
 *            DHT → @GET#DHT!   LED ON/OFF → @LED#1!/@LED#0!
 *            RGB RED|GREEN|BLUE|WHITE|OFF 또는 RGB r,g,b → @RGB#r,g,b!   STATUS → @STATUS#0!
 *            MENU(또는 help) → 메뉴 출력   '@'로 시작하는 줄 → 그대로 전송(직접 프레임)
 * 장/주차  : 14장 LoRa + 10장 LCD / 13주 종합
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (sendData, AT 설정),
 *            original_code/CH10/CH10-03_LCDCounter_book.txt (LiquidCrystal_I2C 0x27, init/backlight)
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C, Wire(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD VCC-VIN(5V), GND-GND, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: DHT / LED ON / RGB RED / RGB 10,200,30 / STATUS / MENU / @GET#DHT!
 * 예상 출력:
 *   [A 모니터]                                         [B 모니터]
 *   > DHT                                               [수신] @GET#DHT! (RSSI -40)
 *   [송신] @GET#DHT!                                     [송신] @DHT#24.50,40.10!
 *   [수신] @DHT#24.50,40.10! → 온도 24.50 습도 40.10
 *   > LED ON                                            [수신] @LED#1!
 *   [송신] @LED#1!                                       [송신] @ACK#LED=1!
 *   [수신] @ACK#LED=1! → LED 1
 *   [수신] @TOUCH#3! → B 터치 3회                         [터치] 3회 / [송신] @TOUCH#3!
 *   LCD:  1행 "T24.50 H40.10"   2행 "LED1 TCH3 RED"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LCD 주소, 응답 타임아웃
 * 원본 대비: 신규 작성. receiveFrame/processFrame/sendFrame/showLCD 함수 이름은 자체 제작(교재 아님).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

#define lcdAddress 0x27      // LCD 주소 (0x3F인 모듈도 있음)
#define lcdColumns 16        // 열의 수
#define lcdRows 2            // 행의 수
const unsigned long REPLY_TIMEOUT = 3000;  // 응답 대기 시간(ms)

const char FRAME_START = '@';            // 프레임 시작 문자
const char FRAME_SEP   = '#';            // 명령/값 구분 문자
const char FRAME_END   = '!';            // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <LiquidCrystal_I2C.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);  // LCD 객체
String frameCmd = "";        // parseFrame 결과: 명령
String frameVal = "";        // parseFrame 결과: 값

// 엔드노드 상태 (LCD 표시용)
String bTemp = "--", bHumi = "--";       // 온도/습도 문자열
int bLed = 0;                            // LED 상태
String bColor = "OFF";                   // RGB 색 이름
int bTouch = 0;                          // B 터치 횟수
String pendingCmd = "";                  // 응답을 기다리는 명령 ("" = 없음)
unsigned long pendingTime = 0;           // 명령 보낸 시각

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) {
    Serial.print(response);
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
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기: makeFrame("LED", "1") → "@LED#1!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// [자체] 프레임 해석: "@DHT#24.5,40.1!" → frameCmd="DHT", frameVal="24.5,40.1". 형식이 아니면 false
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// ---------- 아래 sendFrame / receiveFrame / processFrame / showLCD 는 자체 제작 이름 (교재 아님) ----------

// [자체] 프레임 송신 + 응답 대기 시작 표시
void sendFrame(String cmd, String val) {
  loraSend(PEER_ADDRESS, makeFrame(cmd, val));
  pendingCmd = cmd;
  pendingTime = millis();
}

// [자체] 프레임 수신: LoRa에 프레임이 오면 processFrame 호출
void receiveFrame() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.print("[수신] " + rx);
  if (parseFrame(rx)) processFrame(frameCmd, frameVal);
  else Serial.println(" (프레임 형식 아님)");
}

// [자체] "a,b" 또는 "T=..,H=.." 형태에서 key= 뒤의 값을 꺼냄
String getField(String text, String key) {
  int k = text.indexOf(key);
  if (k < 0) return "";
  int start = k + key.length();
  int end = text.indexOf(',', start);
  if (end < 0) end = text.length();
  return text.substring(start, end);
}

// [자체] r,g,b 값 → 색 이름 (LCD 표시용)
String colorName(int r, int g, int b) {
  if (r == 0 && g == 0 && b == 0) return "OFF";
  if (r > 0 && g == 0 && b == 0) return "RED";
  if (r == 0 && g > 0 && b == 0) return "GREEN";
  if (r == 0 && g == 0 && b > 0) return "BLUE";
  if (r > 0 && g > 0 && b > 0 && r == g && g == b) return "WHITE";
  return "MIX";
}

// [자체] "255,0,0" 또는 "255/0/0" → 색 이름
String colorFromText(String rgb) {
  rgb.replace("/", ",");
  int c1 = rgb.indexOf(',');
  int c2 = rgb.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return "?";
  return colorName(rgb.substring(0, c1).toInt(), rgb.substring(c1 + 1, c2).toInt(), rgb.substring(c2 + 1).toInt());
}

// [자체] 응답 프레임 처리 → 상태 갱신 후 LCD 표시
void processFrame(String cmd, String val) {
  if (cmd == "DHT") {
    bTemp = val.substring(0, val.indexOf(','));
    bHumi = val.substring(val.indexOf(',') + 1);
    Serial.println(" → 온도 " + bTemp + " 습도 " + bHumi);
  }
  else if (cmd == "ACK") {
    if (val.startsWith("LED=")) bLed = val.substring(4).toInt();
    if (val.startsWith("RGB=")) bColor = colorFromText(val.substring(4));
    Serial.println(" → " + val);
  }
  else if (cmd == "STATUS") {
    bTemp = getField(val, "T=");
    bHumi = getField(val, "H=");
    bLed = getField(val, "LED=").toInt();
    bColor = colorFromText(getField(val, "RGB="));
    bTouch = getField(val, "TCH=").toInt();
    Serial.println(" → 상태: 온도 " + bTemp + " 습도 " + bHumi + " LED " + String(bLed) +
                   " RGB " + bColor + " 터치 " + String(bTouch));
  }
  else if (cmd == "TOUCH") {               // B가 먼저 보낸 이벤트 (응답 아님)
    bTouch = val.toInt();
    Serial.println(" → B 터치 " + val + "회");
    showLCD();
    return;                                // 대기 중인 명령은 그대로 둠
  }
  else if (cmd == "ERR") {
    Serial.println(" → 엔드노드 오류: " + val);
  }
  else {
    Serial.println(" → (알 수 없는 응답)");
  }
  pendingCmd = "";                         // 응답 받음
  showLCD();
}

// [자체] LCD 2줄 표시 (16칸에 맞춰 공백으로 채워 이전 글자 지움)
void showLCD() {
  String line1 = "T" + bTemp + " H" + bHumi;
  String line2 = "LED" + String(bLed) + " TCH" + String(bTouch) + " " + bColor;
  while (line1.length() < 16) line1 += " ";
  while (line2.length() < 16) line2 += " ";
  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}

// 메뉴 출력
void printMenu() {
  Serial.println("========== 메뉴 (줄 끝: 새 줄) ==========");
  Serial.println(" DHT                 : 엔드노드 온습도 요청");
  Serial.println(" LED ON / LED OFF    : 엔드노드 LED 켜기/끄기");
  Serial.println(" RGB RED|GREEN|BLUE|WHITE|OFF  또는  RGB 255,0,0");
  Serial.println(" STATUS              : 엔드노드 전체 상태");
  Serial.println(" @CMD#VAL!           : 프레임 직접 전송");
  Serial.println(" MENU                : 이 메뉴");
  Serial.println("=========================================");
}

// ===== [시험 수정 구간: 메뉴 명령 처리] =====
// 시리얼 입력 한 줄 → 프레임으로 바꿔 전송
void handleSerial(String line) {
  Serial.println("> " + line);
  String up = line;
  up.toUpperCase();
  if (line.startsWith("@")) {              // 직접 프레임
    loraSend(PEER_ADDRESS, line);
    pendingCmd = "RAW";
    pendingTime = millis();
  }
  else if (up == "DHT")     sendFrame("GET", "DHT");
  else if (up == "LED ON")  sendFrame("LED", "1");
  else if (up == "LED OFF") sendFrame("LED", "0");
  else if (up == "STATUS")  sendFrame("STATUS", "0");
  else if (up.startsWith("RGB ")) {
    String c = up.substring(4);
    c.trim();
    String v = "";
    if (c == "RED") v = "255,0,0";
    else if (c == "GREEN") v = "0,255,0";
    else if (c == "BLUE")  v = "0,0,255";
    else if (c == "WHITE") v = "255,255,255";
    else if (c == "OFF")   v = "0,0,0";
    else if (c.indexOf(',') > 0) v = c;     // r,g,b 직접
    if (v == "") Serial.println("RGB 색 이름 또는 r,g,b 를 입력하세요");
    else sendFrame("RGB", v);
  }
  else if (up == "MENU" || up == "HELP") printMenu();
  else Serial.println("알 수 없는 명령 → MENU 입력");
}
// ===== [메뉴 명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  lcd.init();                // LCD 초기화
  lcd.backlight();           // 백라이트 켜기
  lcd.print("LoRa Gateway");
  loraSetup();
  showLCD();
  printMenu();
}

void loop() {
  // 1) 엔드노드 응답/이벤트 수신
  receiveFrame();

  // 2) 시리얼 메뉴 입력
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) handleSerial(line);
  }

  // 3) 응답 타임아웃 (기다리기만 하지 않고 loop는 계속 돈다)
  if (pendingCmd != "" && millis() - pendingTime > REPLY_TIMEOUT) {
    Serial.println("[타임아웃] " + pendingCmd + " 응답 없음 (주소/NETWORKID/배선 확인 후 다시 입력)");
    pendingCmd = "";
  }
}
