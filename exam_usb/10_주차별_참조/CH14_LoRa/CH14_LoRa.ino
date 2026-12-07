// ================================================================
// CH14 LoRa (RYLR896 AT 명령) — 주차별 종합 참조
// 시험 활용: 아래 공통 블록을 맨 위에 복사하고, 패턴 블록에서 필요한
//           setup()/loop()를 골라 복사 → 붙여넣기
//
// [패턴 목록]
//   A  AT 터미널          — 손으로 AT 명령 직접 입력 (모니터: Both NL & CR)
//   B  주기 송신 엔드노드 — 2초마다 "Welcome..." 전송
//   C  수신파싱 게이트웨이 — 엔드노드 메시지 파싱 출력
//   D  양방향 엔드노드    — DHT 온습도 / LED ON|OFF 명령 처리
//   E  양방향 게이트웨이  — 모니터 입력 → 엔드노드 전송, 응답 수신
//   F  계산기 A(식 전송·결과 출력)
//   G  계산기 B(계산·회신)
//   H  과제14 엔드노드 1183 (LCD + RGB + reset 수신)
//   I  과제14 게이트웨이 1184 (터치카운트 전송 + reset)
//   J  프레임 @CMD#VAL! 게이트웨이        — [추가 참고 패턴]
//   K  프레임 !CMD@VAL# 엔드노드         — [추가 참고 패턴]
//   L  인터럽트+LoRa 게이트웨이           — [추가 참고 패턴]
//   M  ACK+재전송 게이트웨이              — [추가 참고 패턴]
//
// [A 보드 vs B 보드]
//   A 보드 = 게이트웨이/명령측(시리얼 모니터 입력) → 주소 보통 116
//   B 보드 = 엔드노드/실행측(센서·LED·계산 처리)   → 주소 보통 115
//   과제 14주: A(게이트웨이)=1184, B(엔드노드)=1183
//   주소 범위: 0~65535 (0=브로드캐스트). 두 보드 주소가 달라야 통신 가능.
//   NETWORKID는 두 보드가 반드시 같아야 한다.
//
// [시험 조건별 수정 요점 — 모든 패턴 공통]
//   전송 주기 변경    → interval = <원하는 ms> 으로 변경 (패턴 B)
//   입력 명령 변경    → rx.equals("원하는문자열") 또는 rx == "원하는문자열"
//   온도 → 습도       → dht.readTemperature() → dht.readHumidity()
//   단방향 → 양방향  → 수신 측 loraReceive() 호출 추가 + loraSend() 추가
//   계산 결과 반환    → calculate() 뒤에 loraSend(PEER_ADDRESS, "RES="+result)
//   구분자 변경       → indexOf('@') / indexOf('#') 등 파싱 문자 변경
//   Polling → 인터럽트 → attachInterrupt() 추가, loop 의 digitalRead 조건문 제거
//   Serial 출력 → LCD → lcd.print() 로 대체 (패턴 H 참조)
//
// 검증 상태: 원본 코드 확인 / 실제 하드웨어 검증 필요
// ================================================================

// ==============================================================
// [CH14 기능 구성표]
// ┌──────┬──────────────────────────────────────────┬──────────────┐
// │ 패턴 │ 용도                                     │ 분리 폴더    │
// ├──────┼──────────────────────────────────────────┼──────────────┤
// │  A   │ AT 터미널 (모듈 초기 설정 직접 입력)     │ CH14_LoRa_A/ │
// │  B   │ 주기 송신 엔드노드 (2초마다 메시지 전송) │ CH14_LoRa_B/ │
// │  C   │ 수신파싱 게이트웨이 (단방향 수신 출력)   │ CH14_LoRa_C/ │
// │  D   │ 양방향 엔드노드 (DHT+LED, B 보드 역할)   │ CH14_LoRa_D/ │
// │  E   │ 양방향 게이트웨이 (명령 전송, A 보드)    │ CH14_LoRa_E/ │
// │  F   │ 계산기 A (식 전송·결과 출력)             │ CH14_LoRa_F/ │
// │  G   │ 계산기 B (계산 처리·결과 회신)           │ CH14_LoRa_G/ │
// │  H   │ 과제14 엔드노드 1183 (LCD+RGB+reset)     │ CH14_LoRa_H/ │
// │  I   │ 과제14 게이트웨이 1184 (터치카운트+reset)│ CH14_LoRa_I/ │
// │  J   │ 프레임 @CMD#VAL! 게이트웨이 [참고]       │ (참고만)     │
// │  K   │ 프레임 !CMD@VAL# 엔드노드 [참고]         │ (참고만)     │
// │  L   │ 인터럽트+LoRa 게이트웨이 [참고]          │ (참고만)     │
// │  M   │ ACK+재전송 게이트웨이 [참고]              │ (참고만)     │
// └──────┴──────────────────────────────────────────┴──────────────┘
// 분리 폴더: CH14_LoRa_X/CH14_LoRa_X.ino — 단독 업로드 가능한 완성 스케치
// ==============================================================

// 배선: RYLR896 TXD→D6(GPIO12), RXD←D5(GPIO14), VDD→3.3V, GND→GND


// ================================================================
//  공통 블록 — 모든 LoRa 스케치 맨 위에 복사
// ================================================================

#include <SoftwareSerial.h>   // [필수] LoRa UART 통신용

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // [수정] 내 주소 (A=게이트웨이면 116, B=엔드노드면 115)
#define PEER_ADDRESS 116    // [수정] 상대 주소 (내 주소와 반대)
#define NETWORK_ID   6      // [수정] 두 보드 동일 (과제 14주 분반별 6·7·8 중 선택)
// ===== [수정 구간 끝] =====

#define RxPin 12            // [유지 권장] D6(GPIO12) ← LoRa TXD. 바꾸면 배선도 바꿔야 함.
#define TxPin 14            // [유지 권장] D5(GPIO14) → LoRa RXD. 바꾸면 배선도 바꿔야 함.
SoftwareSerial Serial2(RxPin, TxPin);  // [필수] 교수님 객체명 Serial2 그대로 유지
#define DEBUG true          // [선택] false 로 바꾸면 AT 응답(+OK 등) 모니터 출력 중단
String rcvString = "";      // [필수] LoRa 수신 버퍼
int rxAddress = 0;          // [선택] loraReceive()가 채움. 멀티노드 환경에서 발신 주소 확인용
int rxRSSI    = 0;          // [선택] 수신 신호 세기 (dBm). 음수이고 0에 가까울수록 강함

// [필수] AT 명령 전송 후 timeout(ms) 동안 응답 수집 (교수님 원본 — 수정 금지)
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

// [필수] LoRa 초기 설정 (AT 명령 순서 고정 — 순서 바꾸면 ERR 발생)
void loraSetup() {
  Serial2.begin(115200);                                        // [유지 권장] 모듈 기본 115200
  sendData("AT\r\n",                    300, DEBUG);            // [필수] 모듈 응답 테스트
  sendData("AT+RESET\r\n",             300, DEBUG);            // [필수] 모듈 초기화
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);            // [유지 권장] SF10,BW125,CR4/5,Pre7
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);            // [수정] 주파수. 국내 920.9MHz
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);   // [수정] 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // [수정] 네트워크 ID
  Serial.println("LoRa Ready !!");
}

// [필수] 상대방에게 문자열 전송
// [수정 예시] 전송 대상 주소 변경: loraSend(1183, msg) 처럼 직접 주소 지정 가능
// [주의] loraSend 직후 연속으로 또 loraSend 하면 +ERR 발생 가능. delay(300) 이미 포함됨.
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // [유지 권장] 전송 완료 대기. 짧게 하면 +ERR=10 발생 가능
}

// [필수] +RCV 수신 → payload만 반환. 수신 없거나 +OK/+ERR이면 "" 반환
// 길이 필드 기반 → 데이터에 콤마가 있어도 안전
// [주의] trim() 이 포함돼 있어 개행(\r\n) 자동 제거됨 → 비교 시 rx == "DHT" 그대로 쓸 수 있음
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";   // [유지 권장] +OK·+ERR 등 비수신 메시지 무시
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();  // 발신 주소 (전역 int rxAddress)
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  data.trim();
  return data;
}
// ================================================================
//  공통 블록 끝
// ================================================================


// ================================================================
//  패턴 A — AT 터미널 (실습1 · 실험14-1)
//  용도: 시리얼 모니터 ↔ LoRa 모듈 직접 중계. 손으로 AT 명령 입력.
//  모니터 줄끝: "Both NL & CR"
// ================================================================

// 키워드: "AT 명령 직접 입력", "모듈 초기 설정 확인"
// A 보드: 두 보드 모두 이 패턴 — 직접 AT 입력으로 주소/NETWORKID 설정
// 활성화: 현재 패턴 그대로 사용 (이미 활성 코드)
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  Serial.println("AT 터미널 준비. 모니터 줄끝 Both NL & CR");
}

void loop() {
  if (Serial2.available()) {        // LoRa → 모니터
    Serial.write(Serial2.read());
  }
  if (Serial.available()) {         // 모니터 → LoRa
    String cmd = "";
    while (Serial.available()) cmd += (char)Serial.read();
    Serial2.print(cmd);
  }
}


// ================================================================
//  패턴 B — 주기 송신 엔드노드 (실습2 · 실험14-2 엔드노드)
//  용도: 2초마다 "Welcome to Koreatech N" 게이트웨이로 전송
//  이 보드: MY_ADDRESS=115  /  게이트웨이: PEER_ADDRESS=116
// ================================================================

// 키워드: "주기 전송", "일정 간격마다 송신", "단방향 송신"
// B 보드 (엔드노드): 2초마다 메시지 전송. A=게이트웨이(C 패턴) 쌍
// [수정] interval = 2000; → 주기 변경 / msg 내용 변경
/*
// ===== [시험 수정 구간] =====
unsigned long interval = 2000;    // [수정] 전송 주기(ms). 2000=2초, 5000=5초
// ===== [수정 구간 끝] =====

int value = 0;
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  if (millis() - lastTime > interval) {   // [수정] interval 변수로 주기 조절
    lastTime = millis();
    value++;
    String message = "Welcome to Koreatech " + String(value);
    // [수정 예시] 메시지 내용 변경: message = "TEMP:" + String(dht.readTemperature());
    loraSend(PEER_ADDRESS, message);
  }
}
*/


// ================================================================
//  패턴 C — 수신파싱 게이트웨이 (실습2 · 실험14-2 게이트웨이)
//  용도: 엔드노드가 보낸 메시지를 +RCV 파싱해서 Payload 출력
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
// ================================================================

// 키워드: "수신 출력", "게이트웨이에서 출력", "단방향 수신"
// A 보드 (게이트웨이): 엔드노드 메시지 받아 시리얼 출력. B=엔드노드(B 패턴) 쌍
// [주의] 직접 파싱 — 데이터에 콤마 포함 시 잘림 → loraReceive() 대신 사용 가능
/*
void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      // [주의 오류 보고] trim() 없이 rxData를 비교하면 개행 문자 포함 가능.
      //   rxData.trim() 추가 권장: rxData.trim(); if (rxData == "ON") ...
      Serial.println("Rx Data (Payload) : " + rxData);
      Serial.println("----------------------------");
    }
  }
}
*/


// ================================================================
//  패턴 D — 양방향 엔드노드 (실험14-3 · 가장 중요)
//  용도: 게이트웨이 명령 수신 → "DHT" 온습도 회신 / "LED ON·OFF" LED 제어
//  이 보드: MY_ADDRESS=115  /  게이트웨이: PEER_ADDRESS=116
//  추가 include: #include "DHT.h"
//  추가 핀: DHT22 → D7(GPIO13), 온보드 LED → D4(GPIO2, LOW=켜짐)
// ================================================================

// 키워드: "양방향 B 보드", "명령 수신 처리", "DHT 온습도 회신", "LED 원격 제어"
// B 보드 (엔드노드 115): "DHT" → 온습도 측정 회신, "LED ON/OFF" → LED 제어. A=패턴 E 쌍
// [수정] rx == 명령 문자열 / DHT 핀 번호(GPIO) / 응답 메시지 형식
/*
#include "DHT.h"
DHT dht(13, DHT22);   // D7, [수정] DHT11 쓰면 DHT11 / 핀 변경 시 GPIO 번호로

void setup() {
  Serial.begin(115200);
  loraSetup();
  dht.begin();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // [유지 권장] LED 끄기 (부논리: HIGH=꺼짐)
  Serial.println("DHT22 test!");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("Rx Data (Payload) : " + rx);

  // ===== [시험 수정 구간: 명령 처리] =====
  // [수정] 명령 문자열(rx ==)과 처리 내용을 문제 조건에 맞게 변경
  if (rx == "DHT") {
    float t = dht.readTemperature();  // [수정] 습도만 → dht.readHumidity()
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    // [수정 예시] 메시지 형식 변경: msg = "@TEMP#" + String(t,1) + "!" (프레임 형식)
    // [수정 예시] 온도만 전송: msg = String(t, 1)
    String msg = "<Temperature: " + String(t) + " / Humidity: " + String(h) + ">";
    loraSend(PEER_ADDRESS, msg);
  } else if (rx == "LED ON") {        // [수정] 명령 "LED ON" → 필요시 다른 문자열로
    digitalWrite(LED_BUILTIN, LOW);   // [주의] 온보드 LED D4 부논리: LOW=켜짐
  } else if (rx == "LED OFF") {       // [수정] 명령 "LED OFF"
    digitalWrite(LED_BUILTIN, HIGH);  // [주의] 부논리: HIGH=꺼짐
  }
  // ===== [수정 구간 끝] =====
}
*/


// ================================================================
//  패턴 E — 양방향 게이트웨이 (실험14-3 · 명령 전송쪽)
//  용도: 모니터 한 줄 입력 → 엔드노드(115)로 전송, 응답 출력
//  모니터 줄끝: "새 줄" 권장 (trim() 추가돼 Both NL&CR도 가능)
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
// ================================================================

// 키워드: "A 보드 명령 전송", "창 2개 띄워 서로 통신", "양방향 LoRa A쪽"
// A 보드 (게이트웨이 116): 모니터 입력 → 엔드노드 전송, 응답 수신 출력. B=패턴 D 쌍
// [필수] command.trim() — 없으면 "DHT\r" ≠ "DHT" 불일치 발생
/*
void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  // 모니터 → 엔드노드 전송
  while (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();     // [유지 권장] 개행·공백 제거. trim() 없으면 "DHT\r" 가 "DHT"와 불일치
    if (command.length() == 0) continue;
    Serial.println(command);
    loraSend(PEER_ADDRESS, command);  // [수정] PEER_ADDRESS 또는 직접 주소값으로 변경 가능
  }
  // 엔드노드 → 수신 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("----------------------------");
    Serial.println("Rx Data (Payload) : " + rx);
    // [추가 예시] RSSI 출력: Serial.println("RSSI: " + String(rxRSSI));
    Serial.println("----------------------------");
  }
}
*/


// ================================================================
//  패턴 F — 계산기 A(식 전송·결과 출력)
//  용도: 모니터에 "12+34" 입력 → B로 전송 → "결과: 12+34 = 46" 출력
//  이 보드: MY_ADDRESS=116  /  계산 보드 B: PEER_ADDRESS=115
//  메시지 형식: A→B 평문 "12+34"  /  B→A "RES=46" or "ERR=DIV0"
// ================================================================

// 키워드: "계산기 A 보드", "식 입력 전송", "결과 수신 출력", "타임아웃 3초"
// A 보드 (게이트웨이 116): 식 입력 → B로 전송, "RES=결과" 수신 출력. B=패턴 G 쌍
// [수정] REPLY_TIMEOUT = 3000 → 타임아웃 변경 / 응답 접두사 "RES=" 변경 가능
/*
// ===== [시험 수정 구간] =====
const unsigned long REPLY_TIMEOUT = 3000;  // [수정] 응답 대기 시간(ms). 기본 3초.
// ===== [수정 구간 끝] =====

String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, -3*-2, 7/2)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    waiting = false;
    if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
    else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
    // [수정 예시] 다른 접두사 사용 시: rx.startsWith("RESULT:") → rx.substring(7)
  }
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      lastExpr = expr;
      loraSend(PEER_ADDRESS, expr);   // [수정] 계산식 그대로 전송 (프레임으로 감쌀 경우 makeFrame 사용)
      waiting = true;
      sendTime = millis();
    }
  }
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] 응답 없음");
  }
}
*/


// ================================================================
//  패턴 G — 계산기 B(계산·회신)
//  용도: A에서 온 "12+34" 파싱·계산 → "RES=46" 또는 "ERR=DIV0" 회신
//  이 보드: MY_ADDRESS=115  /  전송 보드 A: PEER_ADDRESS=116
// ================================================================

// 키워드: "계산기 B 보드", "식 파싱 계산", "0 나누기 오류 ERR=DIV0", "결과 회신"
// B 보드 (엔드노드 115): 수식 수신 → calculate() → "RES=값" 또는 "ERR=DIV0" 회신. A=패턴 F 쌍
// [필수] calcError 전역변수 포함 / [수정] 응답 형식 "RES=" 변경 가능
/*
// ----- 계산기 함수 (여기부터 복사) -----
String calcError = "";
String calcText  = "";

bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

bool isNumber(String s) {
  if (s.length()==0) return false;
  int start=0;
  if (s.charAt(0)=='+' || s.charAt(0)=='-') start=1;
  int digits=0, dots=0;
  for (int i=start; i<(int)s.length(); i++) {
    char c=s.charAt(i);
    if (c>='0'&&c<='9') digits++;
    else if (c=='.') dots++;
    else return false;
  }
  return digits>0 && dots<=1;
}

// [주의] 연산자 탐색: 첫 번째 문자가 '-'이면 음수 부호이므로 i=1 에서 시작
int findOperator(String e) {
  for (int i=1; i<(int)e.length(); i++) {
    char c=e.charAt(i);
    char p=e.charAt(i-1);
    if (isOp(c) && (p>='0'&&p<='9'||p=='.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError=""; calcText="";
  expr.trim();
  expr.replace(" ","");   // [유지 권장] 공백 제거 — 입력에 공백 있어도 안전
  int opPos = findOperator(expr);
  if (opPos<0) { calcError="FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos+1);
  if (!isNumber(left)||!isNumber(right)) { calcError="FORMAT"; return ""; }
  double a=left.toDouble(), b=right.toDouble(), r=0;
  if (op=='+') r=a+b;
  else if (op=='-') r=a-b;
  else if (op=='*') r=a*b;
  else if (op=='/') {
    if (b==0) { calcError="DIV0"; return ""; }  // [유지 권장] 0 나누기 에러
    r=a/b;
  }
  bool asInt = (left.indexOf('.')<0) && (right.indexOf('.')<0);
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);
  calcText = left+" "+String(op)+" "+right+" = "+res;
  return res;
}
// ----- 계산기 함수 끝 -----

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산 노드 B 대기 중");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String result = calculate(rx);
    // ===== [시험 수정 구간: 응답 형식] =====
    String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
    // [수정 예시] 프레임 형식: reply = (calcError=="") ? "@RES#"+result+"!" : "@ERR#"+calcError+"!"
    // ===== [수정 구간 끝] =====
    if (calcError=="") Serial.println("계산: " + calcText);
    loraSend(PEER_ADDRESS, reply);
  }
}
*/


// ================================================================
//  패턴 H — 과제14 엔드노드 1183 (LCD + RGB + reset 수신)
//  용도: 게이트웨이(1184)에서 카운트값 수신 → LCD표시 + RGB 색 변경
//        "reset" 수신 → 카운트 0·LED OFF·LCD 초기화 → 게이트웨이에 reset 회신
//  추가 include: #include <Wire.h>  #include <LiquidCrystal_I2C.h>
//  LCD: I2C 0x27, 16x2  /  RGB(캐소드공통): R=D7(13) G=D8(15) B=D3(0)
//  이 보드: MY_ADDRESS=1183  /  게이트웨이: PEER_ADDRESS=1184
// ================================================================

// 키워드: "과제 14주 엔드노드 1183", "LCD 카운트 출력", "RGB 색 순환", "reset 초기화"
// B 보드 (엔드노드 1183): 카운트 수신 → LCD+RGB / "reset" 수신 → 초기화 후 reset_ok 회신. A=패턴 I 쌍
// [수정] MY_ADDRESS=1183, PEER_ADDRESS=1184 / PIN_R/G/B / showCount() 색 매핑
/*
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);  // [수정] 주소 0x27 또는 0x3F

// ===== [시험 수정 구간] =====
#undef MY_ADDRESS
#undef PEER_ADDRESS
#define MY_ADDRESS   1183   // [수정] 엔드노드 주소 (전화번호 끝 4자리)
#define PEER_ADDRESS 1184   // [수정] 게이트웨이 주소 (전화번호 끝 4자리 + 1)
#define PIN_R 13   // [수정] D7(GPIO13) RGB 빨강 — LCD 사용 시 D1/D2는 충돌이므로 D7/D8/D3 사용
#define PIN_G 15   // [수정] D8(GPIO15) RGB 초록 — 부팅시 LOW 필요 → 캐소드공통+220Ω은 OK
#define PIN_B 0    // [수정] D3(GPIO0)  RGB 파랑 — 부팅시 HIGH 필요 → 캐소드공통+220Ω은 OK
// ===== [수정 구간 끝] =====

int count = 0;

void setRGB(int r, int g, int b) {
  analogWrite(PIN_R, r);  // [주의] 코어 2.x: 0~1023 / 코어 3.x: 0~255 기본 → setup에 analogWriteRange(255) 추가
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Count: " + String(n));
  // ===== [시험 수정 구간: 색 매핑] =====
  // [수정] 카운트 값에 따른 색 변경 조건 조정
  if      (n % 4 == 1) setRGB(255,   0,   0);  // 빨강
  else if (n % 4 == 2) setRGB(  0, 255,   0);  // 초록
  else if (n % 4 == 3) setRGB(  0,   0, 255);  // 파랑
  else                 setRGB(  0,   0,   0);  // 꺼짐 (n%4==0)
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  lcd.init(); lcd.backlight();   // [필수] LCD I2C 초기화 + 백라이트 켜기
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  setRGB(0, 0, 0);               // [유지 권장] 시작 시 RGB 꺼짐
  loraSetup();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("수신: " + rx);
  if (rx == "reset") {           // [수정] reset 명령어 문자열 변경 가능
    count = 0;
    setRGB(0, 0, 0);
    lcd.clear(); lcd.setCursor(0,0); lcd.print("Reset!");
    loraSend(PEER_ADDRESS, "reset_ok");  // [수정] 응답 메시지 변경 가능
  } else {
    count = rx.toInt();          // [수정] 정수 외 형식이면 파싱 방법 변경 필요
    showCount(count);
  }
}
*/


// ================================================================
//  패턴 I — 과제14 게이트웨이 1184 (터치카운트 전송 + reset 명령)
//  용도: 터치할 때마다 카운트++ → 엔드노드(1183)로 전송
//        모니터에 "reset" 입력 → 카운트 0·엔드노드에 "reset" 전송
//  터치스위치: D4(GPIO2, LOW=터치됨)
//  이 보드: MY_ADDRESS=1184  /  엔드노드: PEER_ADDRESS=1183
// ================================================================

// 키워드: "과제 14주 게이트웨이 1184", "터치 카운트 전송", "reset 명령"
// A 보드 (게이트웨이 1184): 터치 뗄 때 count++ → LoRa 전송 / 모니터 reset → 엔드노드 전달. B=패턴 H 쌍
// [수정] MY_ADDRESS=1184, PEER_ADDRESS=1183 / 누를 때 카운트: !nowTouch && lastTouch → nowTouch && !lastTouch
/*
#undef MY_ADDRESS
#undef PEER_ADDRESS
#define MY_ADDRESS   1184   // [수정] 게이트웨이 주소
#define PEER_ADDRESS 1183   // [수정] 엔드노드 주소
#define TOUCH_PIN 2   // D4(GPIO2). [수정] 다른 핀으로 변경 시 GPIO 번호 사용

int count = 0;
bool lastTouch = false;

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);   // [주의] 터치센서는 자체 출력이 있으므로 INPUT (INPUT_PULLUP 아님)
  loraSetup();
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}

void loop() {
  // 터치 상승 엣지 감지 (눌림→떼면 카운트)
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);  // [수정] 터치 시 LOW (센서 사양 확인)
  if (!nowTouch && lastTouch) {   // [수정] 뗄 때 카운트. "누를 때"면 조건 반전
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  lastTouch = nowTouch;

  // 모니터에서 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {        // [수정] reset 명령어 변경 가능. 패턴 H 의 rx == "reset" 과 일치시킬 것
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
  }

  // 엔드노드 응답 확인 (옵션)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);   // [유지 권장] 터치 디바운스 최소화. 인터럽트 방식으로 변경 시 제거 가능
}
*/


// ================================================================
//  패턴 J — 프레임 @CMD#VAL! 게이트웨이 (참고 패턴 — 04_LoRa_집중대비 L02_04)
//  용도: 프레임 형식 @CMD#VAL! 로 명령 전송 / 응답 파싱 출력
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
//  인접 파일: 04_LoRa_집중대비/02_양방향통신/L02_04_Frame_A_Gateway
// ================================================================

// 키워드: "프레임 @CMD#VAL!", "makeFrame/parseFrame", "게이트웨이 프레임 전송"
// A 보드 (게이트웨이 116): "LED 1" 입력 → @LED#1! 자동 변환 후 전송, 응답 파싱 출력. B=패턴 K 쌍
// [수정] FRAME_START/SEP/END 변경 시 B와 반드시 동일하게 / RESP_TIMEOUT 조정
/*
// ===== [시험 수정 구간] =====
#define FRAME_START  '@'     // [수정] 프레임 시작 문자 (B와 같게)
#define FRAME_SEP    '#'     // [수정] 명령/값 구분 문자
#define FRAME_END    '!'     // [수정] 프레임 끝 문자
const unsigned long RESP_TIMEOUT = 3000;   // [수정] 응답 대기 시간 (ms)
// ===== [수정 구간 끝] =====

String frameCmd = "";
String frameVal = "";
unsigned long sendTime = 0;
bool waiting = false;

// 참고: 명령과 값으로 프레임 만들기: makeFrame("LED","1") → "@LED#1!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 참고: 프레임 검사 + 분해 (B와 같은 규칙). 올바르면 true, frameCmd/frameVal 채움
bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;                     // 최소 "@A#1!"
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("입력: LED 1 / PWM 512 / ECHO hi / 또는 @LED#1! 그대로");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      int sp = line.indexOf(' ');
      String out = line;
      // [수정] 공백 구분 입력을 자동으로 프레임으로 변환 ("LED 1" → "@LED#1!")
      if (line.charAt(0) != FRAME_START && sp > 0) {
        String v = line.substring(sp + 1);
        v.trim();
        out = makeFrame(line.substring(0, sp), v);
      }
      sendTime = millis(); waiting = true;
      loraSend(PEER_ADDRESS, out);
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) {
    waiting = false;
    Serial.println("[응답] " + rx);
    if (parseFrame(rx)) {
      if (frameCmd == "ERR") Serial.println("  [B 오류] " + frameVal);
      else Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    }
  }
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음");
    waiting = false;
  }
}
*/


// ================================================================
//  패턴 K — 프레임 !CMD@VAL# 엔드노드 (참고 패턴 — 04_LoRa_집중대비 L02_05)
//  용도: 과제 13주 프레임 !CMD@VAL# 로 수신·처리·회신
//  이 보드: MY_ADDRESS=115  /  게이트웨이: PEER_ADDRESS=116
//  인접 파일: 04_LoRa_집중대비/02_양방향통신/L02_05_Frame2_B_EndNode
// ================================================================

// 키워드: "과제 13주 프레임 !CMD@VAL#", "handleCommand 처리", "ECHO/LED 명령"
// B 보드 (엔드노드 115): 프레임 수신 → parseFrame → handleCommand → makeFrame 회신. A=패턴 J 쌍
// [수정] FRAME_START='!' FRAME_SEP='@' FRAME_END='#' (A와 반드시 동일) / handleCommand() 명령 분기 추가
/*
// ===== [시험 수정 구간] =====
#define FRAME_START  '!'     // [수정] 과제13 프레임 시작 (A와 같게)
#define FRAME_SEP    '@'     // [수정] 명령/값 구분
#define FRAME_END    '#'     // [수정] 프레임 끝
// ===== [수정 구간 끝] =====

String frameCmd = "";
String frameVal = "";

String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// [수정] 아래 handleCommand() 에 필요한 명령을 추가·수정
String handleCommand(String cmd, String val) {
  cmd.toUpperCase();

  if (cmd == "LED") {
    // [수정] 명령 "LED", 값 "1" 또는 "ON" → 온보드 LED 켜기
    if (val == "1" || val.equalsIgnoreCase("ON"))  { digitalWrite(LED_BUILTIN, LOW);  return makeFrame("LED","ON");  }
    if (val == "0" || val.equalsIgnoreCase("OFF")) { digitalWrite(LED_BUILTIN, HIGH); return makeFrame("LED","OFF"); }
    return makeFrame("ERR","VAL");
  }
  if (cmd == "ECHO") {
    return makeFrame("ECHO", val);   // [수정] 에코: 받은 값 그대로 반환
  }
  // [추가 예시] TEMP 명령 (DHT22 필요 — 선언부에 DHT 추가 필수):
  // if (cmd == "TEMP") {
  //   float t = dht.readTemperature();
  //   if (isnan(t)) return makeFrame("ERR","DHT");
  //   return makeFrame("TEMP", String(t, 1));
  // }
  return makeFrame("ERR","CMD");     // [유지 권장] 모르는 명령 → ERR 회신
}
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);   // [유지 권장] 시작 시 LED 꺼짐 (부논리)
  loraSetup();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");

  String reply;
  if (!parseFrame(rx)) {
    Serial.println("  [프레임 오류]");
    reply = makeFrame("ERR","FRAME");
  } else {
    Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    reply = handleCommand(frameCmd, frameVal);
  }
  loraSend(PEER_ADDRESS, reply);
}
*/


// ================================================================
//  패턴 L — 인터럽트 + LoRa 게이트웨이 (참고 패턴 — 04_LoRa_집중대비 L07_01)
//  용도: D4 터치/버튼/PIR 하드웨어 인터럽트 → ISR은 플래그만 세팅
//        loop에서 "@INT#카운트!" 를 엔드노드로 LoRa 전송
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
//  인접 파일: 04_LoRa_집중대비/07_인터럽트_타이머/L07_01_IntSend_A_Gateway
// ================================================================

// 키워드: "인터럽트 LoRa", "IRAM_ATTR 플래그 방식", "ISR 금지 사항"
// A 보드 (게이트웨이 116): 하드웨어 인터럽트 → ISR은 플래그만 세팅 → loop에서 LoRa 전송. B=패턴 D/H
// [필수] IRAM_ATTR, volatile / [주의] ISR 내 Serial.print·delay·loraSend 절대 금지
/*
// ===== [시험 수정 구간] =====
#define INT_PIN      D4      // [수정] 인터럽트 핀. D4=GPIO2. PIR이면 같은 핀 사용 가능
#define INT_MODE     FALLING // [수정] FALLING(터치 순간) / RISING(PIR, 뗄 때) / CHANGE
const unsigned long DEBOUNCE_MS = 200;   // [수정] 채터링 방지 최소 시간(ms)
// ===== [수정 구간 끝] =====

volatile int intCount = 0;              // [필수] ISR과 loop 공유 → volatile 필수
volatile boolean intFlag = false;       // [필수] ISR → loop 알림 플래그
volatile unsigned long lastIntTime = 0; // [필수] 디바운스용 타임스탬프

// [필수] ISR: IRAM_ATTR 필수. ISR 안에서 Serial·delay·LoRa 송신 금지.
void IRAM_ATTR intOccur() {
  unsigned long now = millis();
  if (now - lastIntTime < DEBOUNCE_MS) return;  // 채터링 무시
  lastIntTime = now;
  intCount++;
  intFlag = true;   // loop 에 알림
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(INT_PIN, INPUT);   // [수정] 버튼(→GND)이면 INPUT_PULLUP
  attachInterrupt(digitalPinToInterrupt(INT_PIN), intOccur, INT_MODE);
}

void loop() {
  if (intFlag) {
    intFlag = false;           // 플래그 먼저 내리기 (새 인터럽트 놓치지 않음)
    int count = intCount;      // volatile 변수 복사
    Serial.println("[인터럽트] " + String(count) + "회");
    loraSend(PEER_ADDRESS, String(count));   // [수정] 메시지 형식 변경 가능
  }
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
*/


// ================================================================
//  패턴 M — ACK + 재전송 게이트웨이 (참고 패턴 — 04_LoRa_집중대비 L02_06)
//  용도: 메시지 송신 후 B에서 @ACK#n! 응답 대기 → 타임아웃 시 1회 재전송
//  이 보드: MY_ADDRESS=116  /  엔드노드: PEER_ADDRESS=115
//  인접 파일: 04_LoRa_집중대비/02_양방향통신/L02_06_AckRetry_A_Gateway
// ================================================================

// 키워드: "재전송", "ACK 응답", "신뢰성 LoRa", "@ACK#n! 프레임"
// A 보드 (게이트웨이 116): 전송 후 @ACK#n! 대기 → 타임아웃 시 MAX_RETRY 횟수 재전송
// [수정] ACK_TIMEOUT = 3000 / MAX_RETRY = 1 / B 보드: L02_06_AckRetry_B_EndNode 참조
/*
// ===== [시험 수정 구간] =====
const unsigned long ACK_TIMEOUT = 3000;  // [수정] ACK 대기 시간 (ms)
const int MAX_RETRY = 1;                  // [수정] 최대 재전송 횟수
// ===== [수정 구간 끝] =====

#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
int seq = 0;

String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

bool sendWithAck(int n, String text) {
  String msg = makeFrame("MSG", String(n) + ":" + text);  // @MSG#n:text!
  String ack = makeFrame("ACK", String(n));               // 기다릴 @ACK#n!
  for (int attempt = 0; attempt <= MAX_RETRY; attempt++) {
    if (attempt > 0) Serial.println("[재전송 " + String(attempt) + "회] #" + String(n));
    unsigned long t0 = millis();
    loraSend(PEER_ADDRESS, msg);
    while (millis() - t0 < ACK_TIMEOUT) {
      String rx = loraReceive();
      if (rx == ack) {
        Serial.println("[ACK 수신] #" + String(n) + " (" + String(millis()-t0) + " ms)");
        return true;
      }
      delay(1);   // 와치독 방지
    }
    Serial.println("[타임아웃] #" + String(n) + " ACK 없음");
  }
  Serial.println("[전송 실패] #" + String(n));
  return false;
}

void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  if (Serial.available()) {
    String text = Serial.readStringUntil('\n');
    text.trim();
    if (text.length() > 0) {
      seq++;
      sendWithAck(seq, text);
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
*/
