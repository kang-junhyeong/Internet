// ============================================================
// [파일명] MASTER_A.ino
// [역할]  게이트웨이 — 명령어 입력 → LoRa 전송 / 회신 수신·출력
// [보드]  ESP8266 NodeMCU (esp8266:esp8266:nodemcuv2)
// [배선 — LoRa RYLR896]
//   VDD → 3.3V  |  RXD → D5(GPIO14)  |  TXD → D6(GPIO12)  |  GND → GND
// [시리얼] 115200 / "Both NL & CR"
// [사용법] 시리얼 모니터에 명령어 입력 후 Enter → B 엔드노드로 전송
// [검증]  코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================


// ============================================================
// [시험장 설정] — 여기부터 수정! 나머지는 그대로 사용
// ============================================================
#define MY_ADDRESS    116    // [수정] 게이트웨이 주소 (1~65535)
#define PEER_ADDRESS  115    // [수정] 엔드노드 B 주소
#define NETWORK_ID    6      // [수정] 두 보드 동일 (분반별 6·7·8)

// --- 자동 주기 전송 (평소엔 0) ---
#define AUTO_SEND      0     // [수정] 1=주기 자동 전송, 0=시리얼 입력 대기
#define AUTO_INTERVAL  5000  // [수정] 자동 전송 주기 ms (AUTO_SEND=1 시)
#define AUTO_MSG       "@GetTemp!"  // [수정] 자동 전송 메시지

// --- 수신 정보 출력 ---
#define SHOW_RSSI     1      // [수정] 1=RSSI·SNR 출력, 0=숨김
#define SHOW_ADDR     1      // [수정] 1=송신자 주소 출력, 0=숨김
// ============================================================


// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL] =====
#define RxPin 12             // D6(GPIO12) ← LoRa TXD [공통, 수정 불필요]
#define TxPin 14             // D5(GPIO14) → LoRa RXD [공통, 수정 불필요]
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true           // LoRa AT 응답 시리얼 출력 여부

// +RCV 파싱 결과 저장
String rcvString  = "";
int    rxAddress  = 0;
int    rxRSSI     = 0;
int    rxSNR      = 0;

unsigned long lastAutoSend = 0;  // 자동 전송 타이밍


// ===== [3. FUNCTION] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집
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
  if (debug) Serial.print(response);
  return response;
}

// [공통] LoRa 초기화 — AT 명령 순서 고정, 수정 불필요
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// [공통] 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// [공통] +RCV 수신 → payload 반환 (수신 없으면 "")
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return "";               // 형식 오류 방지
  rxAddress = rcvString.substring(5, c1).toInt();
  int len   = rcvString.substring(c1 + 1, c2).toInt();
  if (c2 + 1 + len > (int)rcvString.length()) return ""; // 길이 초과 방지
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = (c4 > 0) ? rcvString.substring(c3 + 1, c4).toInt() : 0;
  rxSNR  = (c4 > 0) ? rcvString.substring(c4 + 1).toInt()     : 0;
  data.trim();
  return data;
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("\n=== MASTER_A 게이트웨이 준비 ===");
  Serial.println("명령어 입력 후 Enter → 엔드노드 B로 전송");
  Serial.println("[주요 명령어 예시]");
  Serial.println("  @GetTemp!          온도 측정 요청");
  Serial.println("  @GetHumi!          습도 측정 요청");
  Serial.println("  @GetTH!            온습도 동시 요청");
  Serial.println("  @GetLight!         조도 측정 요청 (BH1750)");
  Serial.println("  @GetAnalog!        아날로그 측정 (TMP36/가변저항)");
  Serial.println("  @touch1!           상승에지 RGB 순방향 순환");
  Serial.println("  @touch2!           하강에지 RGB 역방향 순환");
  Serial.println("  @touch3!           터치유지 중 0.2초마다 색상 변경");
  Serial.println("  @touch4!           터치 횟수 카운트");
  Serial.println("  @Red#255!          빨강 밝기 0~255");
  Serial.println("  @Green#128!        초록 밝기");
  Serial.println("  @Blue#100!         파랑 밝기");
  Serial.println("  @RGB#255,128,0!    RGB 동시 설정");
  Serial.println("  @LED#ON!           단색 외부 LED ON");
  Serial.println("  @LED#OFF!          LED OFF");
  Serial.println("  @LCD#Hello!        LCD 전체 표시");
  Serial.println("  @LCD#2,1,Hi!       LCD 열2 행1에 Hi 표시");
  Serial.println("  @CALC#12+34!       계산기 (사칙연산·나머지)");
  Serial.println("  12+34              프레임 없는 계산식 (N_B 호환)");
  Serial.println("  @Servo#90!         서보 90도");
  Serial.println("  @timer#200!        200ms마다 색상 순환");
  Serial.println("  @stop!             타이머·터치 모드 정지");
  Serial.println("  @sleep!            Deep Sleep " + String(5) + "초");
  Serial.println("  @sleep#10!         Deep Sleep 지정 초");
  Serial.println("  @reset!            모든 모드·LED·LCD 초기화");
  Serial.println("  @status!           현재 상태 출력");
  Serial.println("  @help!             명령어 목록");
  Serial.println("상대 주소: " + String(PEER_ADDRESS) + " / 내 주소: " + String(MY_ADDRESS));
  Serial.println("=================================\n");
}


// ===== [5. LOOP] =====
void loop() {
  // --- (1) 시리얼 입력 → LoRa 전송 ---
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() > 0) {
      loraSend(PEER_ADDRESS, input);
      // [수정] 자동 프레임 감싸기가 필요하면 아래처럼:
      // if (!input.startsWith("@")) input = "@" + input + "!";
      // loraSend(PEER_ADDRESS, input);
    }
  }

  // --- (2) 주기 자동 전송 (AUTO_SEND=1 시) ---
  if (AUTO_SEND) {
    if (millis() - lastAutoSend >= (unsigned long)AUTO_INTERVAL) {
      lastAutoSend = millis();
      loraSend(PEER_ADDRESS, AUTO_MSG);  // [수정] AUTO_MSG 변경
    }
  }

  // --- (3) 회신 수신 → 시리얼 출력 ---
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신]");
    if (SHOW_ADDR) Serial.print(" from:" + String(rxAddress));
    if (SHOW_RSSI) Serial.print(" RSSI:" + String(rxRSSI) + " SNR:" + String(rxSNR));
    Serial.println("  " + rx);
    // [추가] 회신 내용별 처리 예:
    // if (rx.startsWith("Temp=")) { float t = rx.substring(5).toFloat(); ... }
    // if (rx.startsWith("RES="))  { Serial.println("계산 결과: " + rx.substring(4)); }
    // if (rx == "WAKE=1")         { Serial.println("절전 복귀 감지!"); }
  }
}


/*
==============================================================
시험 변형 매뉴얼 (MASTER_A — 게이트웨이)
==============================================================

[변형01] 자동 주기 전송
  #define AUTO_SEND      1
  #define AUTO_INTERVAL  5000
  #define AUTO_MSG       "@GetTemp!"

[변형02] 프레임 자동 감싸기
  loop() 내 loraSend 직전:
  if (!input.startsWith("@")) input = "@" + input + "!";
  loraSend(PEER_ADDRESS, input);

[변형03] 특정 주소에서 온 회신만 처리
  loraReceive() 호출 후:
  if (rxAddress == PEER_ADDRESS) { Serial.println("유효 회신: " + rx); }

[변형04] 회신 내용 파싱
  Temp=26.5  → float t = rx.substring(5).toFloat();
  RES=46     → int r = rx.substring(4).toInt();
  CNT=3      → int n = rx.substring(4).toInt();
  WAKE=1     → Serial.println("절전 복귀 감지!");

[변형05] RSSI/SNR 출력 끄기
  #define SHOW_RSSI  0
  #define SHOW_ADDR  0

[변형06] 여러 계산식 순서대로 전송 (주기별)
  AUTO_SEND=1 + msgs[] 순환 배열:
  String msgs[] = {"@CALC#12+34!", "@CALC#7*8!", "@CALC#100/4!"};
  int msgIdx = 0;
  — loop() AUTO_SEND 블록에서: loraSend(PEER_ADDRESS, msgs[msgIdx++ % 3]);

[변형07] 쉼표 구분 쌍 전송
  loraSend(PEER_ADDRESS, "12+34,5*6");  // B에서 첫 항목만 처리

[변형08] @CMD#VAL! 형식 강제
  시리얼 입력 "12+34" → 자동으로 "@CALC#12+34!" 변환:
  if (!input.startsWith("@")) input = "@CALC#" + input + "!";
  loraSend(PEER_ADDRESS, input);

==============================================================
끝
==============================================================
*/
