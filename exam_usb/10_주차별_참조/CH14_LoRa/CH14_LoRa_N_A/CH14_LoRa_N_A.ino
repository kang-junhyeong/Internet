// ============================================================
// [파일명] CH14_LoRa_N_A.ino
// [역할] 게이트웨이: 계산식 LoRa 전송 (엔드노드 N_B가 계산 후 LCD 표시)
// [키워드] LoRa, 계산기, 수식 전송, LCD 출력 없음
// [동작] 시리얼 모니터 입력 → LoRa 전송
// [용도 구분]
//   계산 결과를 게이트웨이 시리얼 출력 → F + G 사용
//   계산 결과를 엔드노드 LCD 표시 → N_A + N_B 사용  ← 이 패턴
//   양쪽 출력 → N_A + N_B (ENABLE_REPLY=1)
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// 송신 메시지 변경    → loraSend() 인자
// 수신 처리 변경      → loraReceive() 반환값 처리 부분 (주석 해제)
// [검증 상태] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 게이트웨이 주소
#define PEER_ADDRESS 115    // [수정] 엔드노드 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;


// ===== [3. FUNCTION — LoRa 공통, 수정 불필요] =====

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

// [공통] LoRa 초기 설정 — AT 명령 순서 고정, 수정 금지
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

// [공통] +RCV 수신 → payload 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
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


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, 7/2, -3*-2, 8/0)");
  Serial.println("엔드노드 LCD에 결과 표시. 상대: N_B (주소 " + String(PEER_ADDRESS) + ")");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    // ===== [시험 수정 구간: 입력 처리] =====
    expr.trim();
    if (expr.length() > 0) {
      loraSend(PEER_ADDRESS, expr);
    }
    // ===== [수정 구간 끝] =====
  }

  // ENABLE_REPLY=1인 N_B와 쌍을 이루면 아래 주석 해제
  // String rx = loraReceive();
  // if (rx.length() > 0) Serial.println("[응답] " + rx);
}

/*
==============================================================
시험 변형 문제 대응 매뉴얼  (CH14_LoRa_N_A — 게이트웨이 수식 전송)
==============================================================
이 블록은 주석이므로 기존 스케치 컴파일에 영향 없음.
시험에서 조건이 추가되면 해당 항목의 코드를 복사해 기존 코드에 적용.
N_B 쪽 처리는 CH14_LoRa_N_B.ino 하단 매뉴얼 참조.
==============================================================

──────────────────────────────────────────────────────────────
[변형 03] 계산 결과·오류 메시지 회신 수신 — 게이트웨이에서 받기
  ► N_B: #define ENABLE_REPLY 1 로 변경 필요
  ► N_A: loop() 내 주석 해제 → 수신 메시지 시리얼 출력
  ──────────────────────────────────────────────────────────
  // loop() 내 Serial.available() 블록 아래에 추가
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[응답] " + rx);
    // rx 예: "RES=46"  또는  "ERR=DIV0"
    if (rx.startsWith("RES=")) {
      Serial.println("계산 결과: " + rx.substring(4));
    } else if (rx.startsWith("ERR=")) {
      Serial.println("오류: " + rx.substring(4));
    }
  }

──────────────────────────────────────────────────────────────
[변형 04] 전송 형식 변경 — "@CALC#수식!" 프레임으로 전송
  ► N_B에서 parseFrame() 으로 파싱 필요 (N_B 매뉴얼 변형 04 참조)
  ──────────────────────────────────────────────────────────
  // loop() 내 loraSend() 호출 부분을 아래로 교체
  if (expr.length() > 0) {
    String frame = "@CALC#" + expr + "!";   // 예: "@CALC#12+34!"
    loraSend(PEER_ADDRESS, frame);
  }
  // 다른 프레임 형식:
  //   "CALC:" + expr      →  "CALC:12+34"
  //   "{" + expr + "}"    →  "{12+34}"
  //   expr 그대로          →  기본값 (수정 불필요)

──────────────────────────────────────────────────────────────
[변형 10] millis() 주기 자동 전송 — 시리얼 입력 없이 N초마다 송신
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가 — setup() 위에] =====
  unsigned long lastSend     = 0;
  #define SEND_INTERVAL 5000   // [수정] 전송 주기 ms (5000 = 5초)
  int sendCount = 0;

  // ===== [loop() 전체 교체] =====
  void loop() {
    if (millis() - lastSend >= SEND_INTERVAL) {
      lastSend = millis();
      sendCount++;
      String expr = "10+" + String(sendCount); // [수정] 전송할 계산식
      loraSend(PEER_ADDRESS, expr);
    }
    // 회신 수신이 필요하면 (변형 03 코드도 여기에 추가)
  }

──────────────────────────────────────────────────────────────
[변형 11] LoRa 주소 / 네트워크 ID 변경
  ──────────────────────────────────────────────────────────
  // ===== [시험 수정 구간] =====
  #define MY_ADDRESS   116   // [수정] 이 보드(게이트웨이) 주소 (1~65535)
  #define PEER_ADDRESS 115   // [수정] 상대(엔드노드) 주소
  #define NETWORK_ID   6     // [수정] 두 보드 동일 (분반별 6·7·8)
  // ===== [수정 구간 끝] =====
  // 과제 14주(1) 예시: 게이트웨이=1184, 엔드노드=1183
  // 주소 범위: 0~65535, 단 0은 브로드캐스트

──────────────────────────────────────────────────────────────
[변형 13] 터치센서 감지 → LoRa 전송 (게이트웨이에서 터치 카운트 송신)
  ► 배선: 터치 모듈 OUT → D4(GPIO2)
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가] =====
  #define TOUCH_PIN 2  // D4(GPIO2) — 터치=HIGH, 비터치=LOW
  bool lastTouch  = false;
  int  touchCount = 0;

  // ===== [setup() 추가] =====
  // pinMode(TOUCH_PIN, INPUT);  // 모듈형은 내부 풀업 불필요

  // ===== [loop() 내 Serial.available() 블록 뒤에 추가] =====
  bool nowTouch = digitalRead(TOUCH_PIN);
  if (nowTouch && !lastTouch) {        // 상승 에지: 터치 시작 순간
    touchCount++;
    loraSend(PEER_ADDRESS, "CNT=" + String(touchCount));
    // "reset" 명령 처리는 N_B에서 담당 (N_B 매뉴얼 변형 08 참조)
  }
  lastTouch = nowTouch;

──────────────────────────────────────────────────────────────
[변형 14] 쉼표 구분 여러 계산식 한 번에 전송
  ► N_B에서 indexOf/substring으로 토큰 파싱 (N_B 매뉴얼 변형 14 참조)
  ──────────────────────────────────────────────────────────
  // loop() 내 — 시리얼 입력 그대로 전송 (N_B에서 파싱)
  if (expr.length() > 0) {
    loraSend(PEER_ADDRESS, expr);  // 예 입력: "12+34,5*6,7-2"
  }
  // 고정값 쌍 전송 예:
  // loraSend(PEER_ADDRESS, "12+34,5*6");

==============================================================
끝
==============================================================
*/
