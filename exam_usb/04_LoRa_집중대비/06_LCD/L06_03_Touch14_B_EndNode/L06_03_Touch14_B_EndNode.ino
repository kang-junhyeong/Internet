/*
 * ==================================================================
 * 코드명   : L06_03_Touch14_B_EndNode
 * 분류     : [자체] 과제 14주(1) "LoRa를 사용한 센서 제어" 재현 — 엔드노드 (기본판)
 * 구현 기능: 엔드노드(B, 주소 1183 = 전화번호 끝4자리). 게이트웨이(1184)가 보낸 터치 카운트 숫자를
 *              ① 문자 LCD에 표시 (1행 "Touch Count", 2행 숫자 + 색 이름)
 *              ② RGB LED를 카운트 % 4 로 표시: 0 꺼짐 → 1 R → 2 G → 3 B → 4(=0) 꺼짐 → 5 R …
 *            시리얼 모니터에서 reset 입력(새 줄, 115200) → LCD 0, RGB 꺼짐, 게이트웨이로 "reset" 전송
 *            (게이트웨이는 받으면 터치 카운트를 0으로 초기화)
 * 장/주차  : 14장 LoRa + 10장 I2C LCD + 4장 RGB LED / 과제 14주
 * 출처     : survey/TASKS.md 14.png, original_code/CH05/CH05-02_Touch_RGB_book.txt(RGBLED_Display 0~3),
 *            CH10/CH10-03_LCDCounter_lec.txt, CH14/CH14-05_TxBiDirection_book.txt, LORA_PROTOCOL.md §2·§3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0x27) 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 *            (짝: L06_03_Touch14_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), LiquidCrystal I2C (+Wire 내장)
 * 핀 연결  : (LORA_PROTOCOL §5 "LoRa + LCD + RGB" — LCD가 D1/D2를 쓰므로 RGB는 D7/D8/D3)
 *            | 장치            | NodeMCU 핀                         |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)          |
 *            | LoRa VDD / GND  | 3V3 / GND (5V 금지)                |
 *            | LCD SCL / SDA   | D1 (GPIO5) / D2 (GPIO4)            |
 *            | LCD VCC / GND   | Vin(5V) / GND                      |
 *            | RGB R           | D7 (GPIO13) → 220Ω                 |
 *            | RGB G           | D8 (GPIO15) → 220Ω                 |
 *            | RGB B           | D3 (GPIO0)  → 220Ω                 |
 *            | RGB 공통(−)     | GND                                |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(NL)  ← 과제 지정
 * 입력 예시: reset   (그 외는 게이트웨이 터치)
 * 예상 출력:
 *   [A 게이트웨이 모니터]              [B 엔드노드 모니터]                     [B LCD]
 *   (터치) [송신] 1                    [수신] 1 (보낸 주소 1184, RSSI -42)     |Touch Count     |
 *                                      카운트 1 → 빨간색                       |1     RED       |
 *   (터치) [송신] 2                    [수신] 2 … 카운트 2 → 초록색            |2     GREEN     |
 *   (터치) [송신] 3                    [수신] 3 … 카운트 3 → 파란색            |3     BLUE      |
 *   (터치) [송신] 4                    [수신] 4 … 카운트 4 → 꺼짐              |4     OFF       |
 *                                      > reset
 *                                      LCD 0, LED 꺼짐 → 게이트웨이로 reset 전송
 *   [수신] reset (RSSI -41)            [송신] reset                            |0     OFF       |
 *   터치 카운트 0으로 초기화
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → MY_ADDRESS(본인 번호), PEER_ADDRESS(본인 번호+1), NETWORK_ID,
 *            LCD 주소, RGB 핀, reset 문자열, LCD 문구
 * 원본 대비: 원본 없음 (과제 슬라이드 요구사항을 자체 구현). RGBLED_Display 0~3 은 교재 5-2 그대로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D8(GPIO15)는 부팅 시 LOW, D3(GPIO0)는 부팅 시 HIGH 필요. LED(캐소드 공통, 220Ω)는 보통 OK.
 *            부팅이 안 되면 RGB의 G(D8)·B(D3) 선을 잠시 빼고 리셋 후 다시 꽂기.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183    // 내 LoRa 주소 (엔드노드 = 전화번호 끝4자리)
#define PEER_ADDRESS 1184    // 상대 LoRa 주소 (게이트웨이 = 전화번호 끝4자리 + 1)
#define NETWORK_ID   6       // 두 보드 동일 (과제: 6, 7, 8 중 분반 값)
#define lcdAddress 0x27      // lcd 주소 값 (안 되면 0x3F)
#define lcdColumns 16        // 열의 수
#define lcdRows 2            // 행의 수
const int rLedPin = 13;      // D7 RGB 빨강
const int gLedPin = 15;      // D8 RGB 초록
const int bLedPin = 0;       // D3 RGB 파랑
const String RESET_CMD = "reset";        // 시리얼 입력 & 게이트웨이로 보낼 초기화 문자열
String TitleMessage = "Touch Count";     // LCD 1행 문구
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

#include <LiquidCrystal_I2C.h> //LCD 라이브러리 삽입
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows); // 인스턴스 생성

int touchCount = 0;                                        // 받은 터치 카운트
String colorName[4] = {"OFF", "RED", "GREEN", "BLUE"};     // count%4 에 해당하는 색 이름

// 교재 5-2 RGBLED_Display() (0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
       digitalWrite(rLedPin, LOW);  //rLED끄기
       digitalWrite(gLedPin, LOW);  //gLED끄기
       digitalWrite(bLedPin, LOW);  //bLED끄기
     break;
    case 1 :
       digitalWrite(rLedPin, HIGH);  //rLED켜기
       digitalWrite(gLedPin, LOW);  //gLED끄기
       digitalWrite(bLedPin, LOW);  //bLED끄기
     break;
    case 2 :
       digitalWrite(rLedPin, LOW);  //rLED끄기
       digitalWrite(gLedPin, HIGH);  //gLED켜기
       digitalWrite(bLedPin, LOW);  //bLED끄기
     break;
    case 3 :
       digitalWrite(rLedPin, LOW);  //rLED끄기
       digitalWrite(gLedPin, LOW);  //gLED끄기
       digitalWrite(bLedPin, HIGH);  //bLED켜기
     break;
  }
}

// 카운트를 LCD와 RGB LED에 표시
void showCount(int count) {
  int colorNum = count % 4;                 // 0 꺼짐, 1 R, 2 G, 3 B
  RGBLED_Display(colorNum);
  lcd.setCursor(0, 1);                      // 커서를 2행 1열로 이동
  lcd.print("                ");            // 2행 지우기 (공백 16개)
  lcd.setCursor(0, 1);
  lcd.print(count);                         // 숫자 출력
  lcd.setCursor(6, 1);
  lcd.print(colorName[colorNum]);           // 색 이름 (확인용)
}

// 게이트웨이에서 온 숫자 처리
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  if (rx.length() == 0 || rx.length() > 6) return;
  for (int i = 0; i < (int)rx.length(); i++) {           // 숫자인지 검사
    if (rx.charAt(i) < '0' || rx.charAt(i) > '9') {
      Serial.println("숫자가 아님 → 무시");
      return;
    }
  }
  touchCount = rx.toInt();
  showCount(touchCount);
  Serial.println("카운트 " + String(touchCount) + " → " + colorName[touchCount % 4]);
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);  // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT);  // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT);  // bLED를 출력으로 설정
  RGBLED_Display(0);         // 꺼짐
  lcd.init();                // lcd 초기화
  lcd.backlight();           // 백라이트 켜기
  lcd.print(TitleMessage);   // 1행 문구
  showCount(0);              // 2행 0
  loraSetup();               // LoRa 모듈 설정 (주소 1183, NETWORKID 6)
  Serial.println("엔드노드 준비 — 시리얼에 reset 입력 시 초기화");
}

void loop() {
  // 1) 게이트웨이에서 온 터치 카운트
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 모니터 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();                                  // '\r' 제거 (Both NL & CR 이어도 동작)
    if (cmd.equalsIgnoreCase(RESET_CMD)) {
      Serial.println("> " + cmd);
      touchCount = 0;
      showCount(0);                              // LCD 0, RGB 꺼짐
      Serial.println("LCD 0, LED 꺼짐 → 게이트웨이로 reset 전송");
      loraSend(PEER_ADDRESS, RESET_CMD);         // 게이트웨이 터치 카운트 초기화 요청
    } else if (cmd.length() > 0) {
      Serial.println("> " + cmd + " (reset 만 사용 가능)");
    }
  }
}
