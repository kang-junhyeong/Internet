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

// ============================================================
// [기능 조립 가이드: LoRa 공통 블록]
// 시험 키워드: "LoRa 통신", "RYLR896", "AT 명령", "SoftwareSerial"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   #define MY_ADDRESS   115    // [수정] 내 주소 (A 보드=116, B 보드=115)
//   #define PEER_ADDRESS 116    // [수정] 상대 주소 (내 주소와 반대)
//   #define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
//   #define RxPin 12            // D6(GPIO12) ← LoRa TXD
//   #define TxPin 14            // D5(GPIO14) → LoRa RXD
//   SoftwareSerial Serial2(RxPin, TxPin);
//   #define DEBUG true
//   String rcvString = "";
//   int rxAddress = 0;
//   int rxRSSI    = 0;
//
// [3. FUNCTION]
//   sendData()     — AT 명령 전송 후 응답 수집 (수정 금지)
//   loraSetup()    — AT 초기화 순서 (수정 금지)
//   loraSend()     — 대상 주소로 문자열 전송
//   loraReceive()  — +RCV 수신 → payload 반환
//
// [4. SETUP]
//   loraSetup();   // 반드시 첫 번째 호출
//
// [5. LOOP]
//   String rx = loraReceive();
//   if (rx.length() > 0) { /* rx 처리 */ }
//
// [필수] 위 4개 함수는 모든 패턴에 항상 포함 (공통 블록 그대로 복사)
// [수정 조건] MY_ADDRESS, PEER_ADDRESS, NETWORK_ID 만 패턴별로 수정
// [주의] RxPin=12(D6), TxPin=14(D5) — GPIO 번호임, D 라벨과 혼동 금지
//        배선: RYLR896 TXD → NodeMCU D6(GPIO12), RXD ← NodeMCU D5(GPIO14)
// [결합] 다른 장(LCD·DHT·RGB)과 조합 시 공통 블록 위에 추가 include/선언 삽입
// ============================================================

// ----------------------------------------------------------------
// [필기] 핵심 개념
// ----------------------------------------------------------------
// LPWAN = Low Power Wide Area Network (저전력 장거리, 15km, 배터리 10년)
//   - 면허대역: LTE-M, NB-IoT(KT/LGU+)   비면허: LoRa(SKT), Sigfox
// LoRa = Long Range (Semtech, 2012, Cycleo 인수)
//   - 최대 50Kbps, 최대 1백만 노드, ISM 비면허 대역
//   - 국내: 920.9~923.3MHz (KR920), 유럽 868MHz, 북미 915MHz
// CSS(Chirp Spread Spectrum): up-chirp(주파수 증가) / down-chirp(주파수 감소)
//   SF 7~12 → SF 클수록: 감도↑, 거리↑, 전송속도↓, 전력↑
//   심볼율 = BW / 2^SF  /  DR0=SF12 250bps  DR5=SF7 5470bps
// LoRa vs LoRaWAN: LoRa=물리계층(Semtech), LoRaWAN=MAC계층(LoRa Alliance)
// RYLR896: Semtech SX1276, AT 명령, AES128, 3.3V(5V 금지), 115200bps 기본
// 오류코드: ERR=1(줄끝 없음) ERR=10(TX타임아웃) ERR=11(RX타임아웃)
//           ERR=12(CRC) ERR=13(240바이트 초과)
//
// AT 명령 순서 (setup에서 차례로):
//   AT                       → +OK
//   AT+RESET                 → +RESET +READY
//   AT+PARAMETER=10,7,1,7   → +OK  (SF10, BW125kHz, CR4/5, 프리앰블7)
//   AT+BAND=920900000        → +OK  (920.9MHz)
//   AT+ADDRESS=115           → +OK  (내 주소, 상대방은 별도)
//   AT+NETWORKID=6           → +OK  (두 보드 반드시 같아야)
// 송신: Serial2.print("AT+SEND=상대주소,길이,데이터\r\n")
// 수신: +RCV=보낸주소,길이,데이터,RSSI,SNR
// 모니터 줄끝: 손으로 AT 직접 입력 → "Both NL & CR"
//             readStringUntil('\n') 코드 → "새 줄"  (trim() 쓰면 둘 다 OK)
// 배선: RYLR896 VDD→3.3V, GND→GND, TXD→D6(GPIO12), RXD→D5(GPIO14)
//       주소는 0이면 브로드캐스트. NETWORKID 같아야 통신 가능.
// ----------------------------------------------------------------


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

// ============================================================
// [기능 조립 가이드: 패턴 A — AT 터미널]
// 시험 키워드: "AT 명령 직접 입력", "모듈 초기 설정 확인", "LoRa 주소/NETWORKID 설정"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   #define RxPin 12 / #define TxPin 14
//   SoftwareSerial Serial2(RxPin, TxPin);
//
// [3. FUNCTION]
//   없음 (loraSetup 미사용 — 직접 AT 입력)
//
// [4. SETUP]
//   Serial.begin(115200);
//   Serial2.begin(115200);
//
// [5. LOOP]
//   if (Serial2.available()) Serial.write(Serial2.read());   // LoRa→모니터
//   if (Serial.available()) { ... Serial2.print(cmd); }      // 모니터→LoRa
//
// [필수] 모니터 줄끝 반드시 "Both NL & CR" 으로 설정
// [수정 조건] 없음 — 그대로 사용
// [주의] loraSetup() 호출 불필요 — AT 명령을 직접 타이핑해 초기화
// A 보드 역할: 두 보드 모두 각자 이 패턴을 올려 직접 AT 입력
// B 보드 역할: 두 보드 모두 각자 이 패턴을 올려 직접 AT 입력
// [결합] 초기 설정 확인 후 다른 패턴(B~M)으로 교체
// ============================================================

// ================================================================
// [패턴 A 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "AT 명령으로 모듈 초기 설정을 확인하라"
//   2. "RYLR896 모듈에 직접 AT 명령을 입력해 주소·NETWORKID를 설정하라"
//   3. 시험장에서 모듈이 제대로 동작하는지 먼저 확인할 때
// 활성화 방법:
//   1. 아래 패턴 B/C/D... 중 현재 활성화된 것 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴 A의 setup() / loop() 는 주석 없이 맨 위에 있으므로 그대로 사용
//   3. loraSetup() 을 호출하지 않아도 됨 — 손으로 직접 AT 입력
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드] 두 보드 모두 이 패턴 사용 → 각자 주소·NETWORKID 직접 입력
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 B — 주기 송신 엔드노드 (단방향 송신)]
// 시험 키워드: "주기적으로 전송", "일정 간격마다", "카운터 증가 전송", "단방향 송신"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록에 포함
//
// [2. GLOBAL]
//   공통 블록 전체 + 아래 추가:
//   unsigned long interval = 2000;   // [수정] 전송 주기(ms)
//   int value = 0;
//   unsigned long lastTime = 0;
//
// [3. FUNCTION]
//   loraSetup(), loraSend() (공통 블록)
//
// [4. SETUP]
//   loraSetup();
//
// [5. LOOP]
//   if (millis() - lastTime > interval) {
//     lastTime = millis();
//     value++;
//     loraSend(PEER_ADDRESS, "Welcome to Koreatech " + String(value));
//   }
//
// [필수] loraSetup() 반드시 호출
// [수정 조건] interval(주기), 메시지 내용, MY_ADDRESS(=115), PEER_ADDRESS(=116)
// [주의] 수신 보드(패턴 C)에 같은 NETWORK_ID 설정 필수
// A 보드 역할: 없음 (이 패턴이 올라가는 보드 = 엔드노드 115)
// B 보드 역할: 이 패턴 — 주기 전송 담당
// 양쪽 공통: LoRa 공통 블록
// [결합] DHT22 주기 전송: message = String(dht.readTemperature()) 로 교체
//        → 선언부에 #include "DHT.h"  DHT dht(13, DHT22); 추가
//        → setup에 dht.begin(); 추가
// ============================================================

// ================================================================
// [패턴 B 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "A 보드가 주기적으로 메시지를 B 보드로 전송하라" (단방향 송신)
//   2. "일정 간격마다 센서 값을 LoRa로 전송하라" (interval 변수 조정)
//   3. "엔드노드가 카운터를 증가시키며 데이터를 전송한다"
// 활성화 방법:
//   1. 위 패턴 A의 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. [시험 수정 구간] 에서 interval, 메시지 내용 수정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴이 올라가는 보드 = 엔드노드 (주소 115)
//   게이트웨이(116)에는 패턴 C 업로드
// [수정 예시] 전송 주기 2초 → 5초: interval = 5000 으로 변경
// [수정 예시] 메시지 "Hello" 로 변경: message = "Hello " + String(value)
// [추가 예시] DHT22 값 주기 전송: message = String(dht.readTemperature())
//            → 패턴 D/E 의 loraSetup() + dht.begin() 조합 사용 권장
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 C — 수신파싱 게이트웨이 (단방향 수신)]
// 시험 키워드: "수신 출력", "단방향 수신", "+RCV 파싱", "게이트웨이"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//
// [2. GLOBAL]
//   공통 블록 전체 + String rcvString; (공통 블록에 포함)
//
// [3. FUNCTION]
//   loraSetup() (공통 블록)
//   ※ 이 패턴은 공통 loraReceive() 대신 직접 파싱 — 콤마 포함 데이터 주의
//
// [4. SETUP]
//   loraSetup();
//
// [5. LOOP]
//   if (Serial2.available()) {
//     rcvString = Serial2.readStringUntil('\n');
//     if (rcvString.startsWith("+RCV=")) {
//       // 콤마 기준 직접 파싱 → rxData 출력
//     }
//   }
//
// [필수] loraSetup() 호출
// [수정 조건] MY_ADDRESS(=116), 출력 내용(Serial.println 부분)
// [주의] 직접 파싱(c3 기준)은 데이터에 콤마 포함 시 잘림 → 콤마 포함이면 loraReceive() 사용
//        rxData 비교 전 rxData.trim() 추가 권장
// A 보드 역할: 이 패턴 — 수신 출력 담당 (게이트웨이 116)
// B 보드 역할: 패턴 B — 주기 송신 (엔드노드 115)
// [결합] LCD 출력 추가: Serial.println(rxData) → lcd.print(rxData) 로 교체
//        → #include <LiquidCrystal_I2C.h>  LiquidCrystal_I2C lcd(0x27,16,2)
//        → setup에 lcd.init(); lcd.backlight(); 추가
// ============================================================

// ================================================================
// [패턴 C 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "B 보드에서 오는 메시지를 수신해 시리얼 모니터에 출력하라" (단방향 수신)
//   2. "+RCV 형식을 직접 파싱해서 주소·데이터를 출력하라" (교수님 원본 파싱 방식)
//   3. 수신 데이터를 확인하는 디버깅 용도
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴이 올라가는 보드 = 게이트웨이 (주소 116) — 수신 전용
//   엔드노드(115)에는 패턴 B 업로드
// [주의] 이 패턴은 교수님 원본 파싱(세 번째 콤마 기준) 사용.
//        데이터에 콤마가 있으면 잘릴 수 있음 → 콤마 포함 데이터는 공통 블록의 loraReceive() 사용
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 D — 양방향 엔드노드 (요청→응답 B 보드)]
// 시험 키워드: "B 보드 명령 처리", "센서 값 회신", "원격 LED 제어",
//             "양방향 LoRa B쪽", "요청 수신 후 응답"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//   #include "DHT.h"              // DHT22 사용 시
//
// [2. GLOBAL]
//   공통 블록 전체 (MY_ADDRESS=115, PEER_ADDRESS=116) +
//   DHT dht(13, DHT22);   // D7(GPIO13)
//
// [3. FUNCTION]
//   loraSetup(), loraSend(), loraReceive() (공통 블록)
//
// [4. SETUP]
//   loraSetup();
//   dht.begin();
//   pinMode(LED_BUILTIN, OUTPUT);
//   digitalWrite(LED_BUILTIN, HIGH);   // 부논리: HIGH=꺼짐
//
// [5. LOOP]
//   String rx = loraReceive();
//   if (rx.length() == 0) return;
//   if (rx == "DHT") { /* 온습도 측정 후 loraSend */ }
//   else if (rx == "LED ON")  { digitalWrite(LED_BUILTIN, LOW);  }
//   else if (rx == "LED OFF") { digitalWrite(LED_BUILTIN, HIGH); }
//
// [필수] loraSetup(), dht.begin(), LED_BUILTIN pinMode 초기화
// [수정 조건] 명령 문자열(rx ==), DHT 핀 번호(GPIO 번호), 응답 메시지 형식
// [주의] 온보드 LED D4(GPIO2) 부논리 — LOW=켜짐, HIGH=꺼짐
//        D5(GPIO14)는 LoRa TxPin과 충돌 → 외부 LED는 D7(GPIO13) 사용 권장
// A 보드 역할: 패턴 E — 명령 전송 (게이트웨이 116)
// B 보드 역할: 이 패턴 — 명령 처리·응답 (엔드노드 115)
// 양쪽 공통: LoRa 공통 블록
// A 보드에서만 필요: Serial.readStringUntil 명령 입력, 응답 출력
// B 보드에서만 필요: DHT 선언·초기화, LED 제어, 온습도 측정·전송
// [결합] RGB LED 추가:
//   #define PIN_R 5  #define PIN_G 4  #define PIN_B 0   // D1/D2/D3 (LCD 미사용 시)
//   void setRGB(int r, int g, int b) { analogWrite(PIN_R,r); analogWrite(PIN_G,g); analogWrite(PIN_B,b); }
//   else if (rx == "RED")   { setRGB(255,0,0); }
// [결합] 서보 추가:
//   #include <Servo.h>  Servo sv;
//   setup: sv.attach(13,500,2400);   // D7
//   else if (rx == "SERVO90") sv.write(90);
// ============================================================

// ================================================================
// [패턴 D 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "B 보드가 A의 명령을 받아 센서 값을 회신한다" (요청/응답 엔드노드)
//   2. "LED ON·OFF 를 LoRa로 원격 제어한다" (원격 액추에이터 엔드노드)
//   3. "양방향 LoRa 통신에서 B 보드 역할을 구현하라"
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. 반드시 헤더에 #include "DHT.h" 가 있는지 확인 (공통 블록 위로 이동)
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = B 보드 (엔드노드, 주소 115) — 명령 처리
//   A 보드(게이트웨이, 주소 116)에는 패턴 E 업로드
// [수정 예시] 온도 → 습도로 변경: float h = dht.readHumidity(); msg = String(h)
// [수정 예시] "LED ON" → "LEDON" 명령: rx == "LEDON" 으로 변경
// [수정 예시] 외부 LED(D7) 제어: #define LED_PIN 13 으로 선언 후 LED_PIN 사용
//            (D4 온보드 LED 대신. D5는 LoRa가 사용 중이므로 사용 금지)
// [추가 예시] RGB LED 제어 추가:
//            #define PIN_R 5  #define PIN_G 4  #define PIN_B 0 (D1/D2/D3)
//            else if (rx == "RED")   { analogWrite(PIN_R,255); ... }
//            → 04_LoRa_집중대비/04_LED_RGB_PWM/L04_02_RGBColor_B_EndNode 참조
// [추가 예시] 서보 제어 추가:
//            #include <Servo.h>  Servo sv;  sv.attach(13,500,2400);
//            else if (rx == "SERVO90") sv.write(90);
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 E — 양방향 게이트웨이 (명령 전송 A 보드)]
// 시험 키워드: "A 보드 명령 전송", "창 2개 띄워 서로 통신", "게이트웨이 역할",
//             "입력한 명령을 LoRa로 전송", "양방향 LoRa A쪽"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//
// [2. GLOBAL]
//   공통 블록 전체 (MY_ADDRESS=116, PEER_ADDRESS=115)
//
// [3. FUNCTION]
//   loraSetup(), loraSend(), loraReceive() (공통 블록)
//
// [4. SETUP]
//   loraSetup();
//
// [5. LOOP]
//   // 모니터 입력 → 엔드노드 전송
//   while (Serial.available()) {
//     String command = Serial.readStringUntil('\n');
//     command.trim();
//     if (command.length() == 0) continue;
//     loraSend(PEER_ADDRESS, command);
//   }
//   // 엔드노드 응답 수신 출력
//   String rx = loraReceive();
//   if (rx.length() > 0) Serial.println("Rx Data: " + rx);
//
// [필수] loraSetup(), trim() (개행 제거 — 명령 비교 오류 방지)
// [수정 조건] MY_ADDRESS(=116), PEER_ADDRESS(=115), 응답 출력 형식
// [주의] trim() 없으면 "DHT\r" 가 "DHT"와 불일치 → 반드시 포함
//        모니터 줄끝 "새 줄" 권장. "Both NL&CR"도 trim() 덕분에 가능.
// A 보드 역할: 이 패턴 — 명령 입력·전송·응답 출력 (게이트웨이 116)
// B 보드 역할: 패턴 D — 명령 처리·응답 (엔드노드 115)
// 양쪽 공통: LoRa 공통 블록
// A 보드에서만 필요: Serial.readStringUntil, loraSend(명령), 응답 출력
// B 보드에서만 필요: 명령 분기(if rx=="DHT"), 처리 로직, loraSend(응답)
// [결합] 응답 LCD 출력:
//   #include <LiquidCrystal_I2C.h>  LiquidCrystal_I2C lcd(0x27,16,2);
//   setup: lcd.init(); lcd.backlight();
//   loop 수신 후: lcd.clear(); lcd.setCursor(0,0); lcd.print(rx.substring(0,16));
// [결합] 타임아웃 추가: 패턴 F 의 waiting/sendTime/REPLY_TIMEOUT 구조 복사
// ============================================================

// ================================================================
// [패턴 E 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "A 보드가 명령을 LoRa로 보내고, B 보드의 응답을 출력한다" (게이트웨이 역할)
//   2. "창 2개 띄워 서로 통신" 문제에서 명령 입력 보드
//   3. 작년 선배 증언: MQTT 양방향 → LoRa 양방향으로 대체된 패턴 (A쪽)
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. MY_ADDRESS=116, PEER_ADDRESS=115 로 설정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = A 보드 (게이트웨이, 주소 116) — 명령 전송
//   B 보드(엔드노드, 주소 115)에는 패턴 D 업로드
// [수정 예시] 응답을 LCD에 출력:
//            #include <LiquidCrystal_I2C.h>  LiquidCrystal_I2C lcd(0x27,16,2)
//            setup에 lcd.init(); lcd.backlight();
//            수신 후: lcd.clear(); lcd.setCursor(0,1); lcd.print(rx);
// [수정 예시] 타임아웃 추가: 패턴 F 의 waiting/sendTime/REPLY_TIMEOUT 구조 복사
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 F — 계산기 A (식 전송·결과 출력)]
// 시험 키워드: "계산기 A 보드", "식 입력 전송", "결과 수신 출력",
//             "타임아웃 3초", "LoRa 계산기"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//
// [2. GLOBAL]
//   공통 블록 전체 (MY_ADDRESS=116, PEER_ADDRESS=115) +
//   const unsigned long REPLY_TIMEOUT = 3000;   // [수정] 응답 대기 ms
//   String lastExpr = "";
//   bool waiting = false;
//   unsigned long sendTime = 0;
//
// [3. FUNCTION]
//   loraSetup(), loraSend(), loraReceive() (공통 블록)
//
// [4. SETUP]
//   loraSetup();
//
// [5. LOOP]
//   // 수신 처리 (결과 출력)
//   String rx = loraReceive();
//   if (rx.length() > 0) {
//     waiting = false;
//     if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
//     else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
//   }
//   // 모니터 입력 처리 (식 전송)
//   if (Serial.available()) {
//     String expr = Serial.readStringUntil('\n'); expr.trim();
//     if (expr.length() > 0) { lastExpr=expr; loraSend(PEER_ADDRESS,expr); waiting=true; sendTime=millis(); }
//   }
//   // 타임아웃 체크
//   if (waiting && millis()-sendTime > REPLY_TIMEOUT) { waiting=false; Serial.println("[타임아웃]"); }
//
// [필수] REPLY_TIMEOUT, waiting 플래그, lastExpr 저장
// [수정 조건] REPLY_TIMEOUT(기본 3000ms), 응답 접두사("RES="/"ERR="), LCD 출력 추가
// [주의] loraSend 직후 loraReceive 호출 → waiting=true 로 타임아웃 관리
// A 보드 역할: 이 패턴 — 식 입력·전송·결과 출력 (게이트웨이 116)
// B 보드 역할: 패턴 G — 식 파싱·계산·결과 회신 (엔드노드 115)
// 양쪽 공통: LoRa 공통 블록
// [결합] LCD 결과 출력:
//   lcd.clear(); lcd.setCursor(0,0); lcd.print(lastExpr+"=");
//   lcd.setCursor(0,1); lcd.print(rx.substring(4));
// [결합] 프레임 형식 "RES=" → "@RES#결과!":
//   if (rx.startsWith("@RES#")) { String res = rx.substring(rx.indexOf('#')+1, rx.length()-1); }
// ============================================================

// ================================================================
// [패턴 F 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "A 보드에서 계산식 입력 → B 보드가 계산 → A 보드에 결과 출력" (A 담당)
//   2. 작년 선배 증언: "MQTT 양방향 계산기" → LoRa 대체 버전에서 A쪽 보드
//   3. "타임아웃 3초 안에 응답 없으면 오류 출력"
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. MY_ADDRESS=116, PEER_ADDRESS=115 / B 보드에는 패턴 G 업로드
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = A 보드 (입력 및 결과 출력)
//   B 보드에는 패턴 G (계산 및 결과 회신) 업로드
// [수정 예시] 타임아웃 5초로 변경: const unsigned long REPLY_TIMEOUT = 5000
// [수정 예시] "RES=" 대신 "@RES#결과!" 프레임: rx.startsWith("@RES#") 로 변경
//            String res = rx.substring(rx.indexOf('#')+1, rx.length()-1)
// [추가 예시] 결과 LCD 출력:
//            lcd.clear(); lcd.setCursor(0,0); lcd.print(lastExpr + "=");
//            lcd.setCursor(0,1); lcd.print(rx.substring(4));
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 G — 계산기 B (계산 처리·결과 회신)]
// 시험 키워드: "계산기 B 보드", "식 파싱", "사칙연산", "0 나누기 오류",
//             "결과 회신", "LoRa 계산기 엔드노드"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//
// [2. GLOBAL]
//   공통 블록 전체 (MY_ADDRESS=115, PEER_ADDRESS=116) +
//   String calcError = "";   // calculate() 가 에러 시 채움
//   String calcText  = "";   // 계산 로그용 문자열
//
// [3. FUNCTION]
//   loraSetup(), loraSend(), loraReceive() (공통 블록)
//   isOp(), isNumber(), findOperator(), calculate()  — 계산기 함수
//
// [4. SETUP]
//   loraSetup();
//
// [5. LOOP]
//   String rx = loraReceive();
//   if (rx.length() > 0) {
//     String result = calculate(rx);
//     String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
//     loraSend(PEER_ADDRESS, reply);
//   }
//
// [필수] calculate() 함수 전체 복사 (calcError 전역 변수 포함)
// [수정 조건] 응답 형식("RES="/"ERR="), 소수점 자리수 String(r,2)
// [주의] findOperator(): 첫 문자가 '-' 이면 i=1 에서 탐색 — 음수 처리
//        0으로 나누기: b==0 판별 후 calcError="DIV0" 반환 (필수)
// A 보드 역할: 패턴 F — 식 전송·결과 출력 (게이트웨이 116)
// B 보드 역할: 이 패턴 — 계산 처리·결과 회신 (엔드노드 115)
// 양쪽 공통: LoRa 공통 블록
// [결합] LCD 계산 결과 표시:
//   lcd.clear(); lcd.setCursor(0,0); lcd.print(calcText.substring(0,16));
// [결합] 프레임 형식:
//   reply = (calcError=="") ? "@RES#"+result+"!" : "@ERR#"+calcError+"!"
// ============================================================

// ================================================================
// [패턴 G 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "B 보드가 A에서 받은 계산식을 계산해 결과를 회신한다" (계산 담당 엔드노드)
//   2. "0으로 나누기 시 오류 메시지를 반환하라"
//   3. 작년 선배 증언: "MQTT 계산기" → LoRa 대체 B쪽 보드
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. MY_ADDRESS=115, PEER_ADDRESS=116 / A 보드에는 패턴 F 업로드
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = B 보드 (계산 처리, 주소 115)
//   A 보드(주소 116)에는 패턴 F 업로드
// [수정 예시] 결과 형식 "RES=" → "@RES#값!" 프레임:
//            reply = "@RES#" + result + "!" (calcError == "" 일 때)
//            reply = "@ERR#" + calcError + "!"
// [추가 예시] 계산 결과를 LCD에도 출력:
//            lcd.clear(); lcd.setCursor(0,0); lcd.print(calcText.substring(0,16));
// [수정 예시] 계산 결과 소수점 2자리 → 4자리: String(r, 4) 로 변경
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 H — 과제14 엔드노드 1183 (LCD+RGB+reset)]
// 시험 키워드: "과제 14주", "엔드노드 1183", "LCD 카운트 출력",
//             "RGB 색 순환", "reset 수신 초기화"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//   #include <Wire.h>
//   #include <LiquidCrystal_I2C.h>
//
// [2. GLOBAL]
//   공통 블록 (MY_ADDRESS=1183, PEER_ADDRESS=1184) +
//   LiquidCrystal_I2C lcd(0x27, 16, 2);
//   #define PIN_R 13  // D7
//   #define PIN_G 15  // D8 — 부팅 시 LOW 필요, 캐소드공통+저항은 OK
//   #define PIN_B 0   // D3 — 부팅 시 HIGH 필요, 캐소드공통+저항은 OK
//   int count = 0;
//
// [3. FUNCTION]
//   loraSetup(), loraSend(), loraReceive() (공통 블록)
//   setRGB(int r, int g, int b)   — analogWrite 세 핀
//   showCount(int n)              — LCD 출력 + RGB 색 변경
//
// [4. SETUP]
//   lcd.init(); lcd.backlight();
//   pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
//   setRGB(0, 0, 0);
//   loraSetup();
//
// [5. LOOP]
//   String rx = loraReceive();
//   if (rx.length() == 0) return;
//   if (rx == "reset") { count=0; setRGB(0,0,0); lcd.clear(); loraSend(PEER_ADDRESS,"reset_ok"); }
//   else { count = rx.toInt(); showCount(count); }
//
// [필수] loraSetup(), lcd.init(), setRGB() 함수
// [수정 조건] MY_ADDRESS(=1183), PEER_ADDRESS(=1184), PIN_R/G/B, 색 매핑(showCount)
// [주의] RGB 핀 D8(GPIO15) 부팅시 LOW, D3(GPIO0) 부팅시 HIGH
//        LCD I2C D1(SCL)/D2(SDA) — RGB 핀과 겹치지 않도록 D7/D8/D3 사용
//        analogWriteRange: 코어 2.x=0~1023, 코어 3.x=0~255 — setup에 analogWriteRange(255) 추가 권장
// A 보드 역할: 패턴 I — 터치 카운트 송신 (게이트웨이 1184)
// B 보드 역할: 이 패턴 — LCD+RGB 출력·reset 처리 (엔드노드 1183)
// 양쪽 공통: LoRa 공통 블록 (#undef/#define으로 주소 재정의)
// A 보드에서만 필요: 터치핀 감지, count++ 로직, loraSend(count), reset 명령 전달
// B 보드에서만 필요: LCD 초기화, RGB 핀 초기화, showCount(), reset 처리
// [결합] 패턴 H와 I의 주소는 반드시 교차: H의 MY=I의 PEER, H의 PEER=I의 MY
// ============================================================

// ================================================================
// [패턴 H 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "과제 14주(1) LoRa 센서 제어" — 엔드노드 1183 역할 (LCD+RGB+reset)
//   2. "수신한 숫자를 LCD에 출력하고 RGB를 색상 순환으로 변경하라"
//   3. "reset 명령을 받으면 초기화 후 게이트웨이에도 알림을 보내라"
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. MY_ADDRESS=1183, PEER_ADDRESS=1184 로 수정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = B 보드 엔드노드 (주소 1183) — LCD+RGB 출력
//   A 보드(게이트웨이, 주소 1184)에는 패턴 I 업로드
// [수정 예시] LCD 주소 0x27 → 0x3F: LiquidCrystal_I2C lcd(0x3F, 16, 2) 로 변경
// [수정 예시] RGB 핀 교재 기본(R=D1,G=D2,B=D3)으로 변경:
//            #define PIN_R 5  #define PIN_G 4  #define PIN_B 0
//            단, LCD(D1/D2)와 충돌 → LCD 사용 시 D7/D8/D3 권장
// [수정 예시] 색 매핑 변경: showCount() 의 setRGB() 인수 조정
// [추가 예시] 카운트 값에 따라 LCD 2행에 색 이름도 출력:
//            String colorName = (n%4==1)?"RED":(n%4==2)?"GREEN":(n%4==3)?"BLUE":"OFF";
//            lcd.setCursor(8, 0); lcd.print(colorName);
// [주의] RGB 핀 D8(GPIO15)는 부팅 시 LOW 필요. D3(GPIO0)는 부팅 시 HIGH 필요.
//        부팅이 안 되면 RGB G(D8)·B(D3) 선을 잠시 빼고 리셋 후 꽂기.
// [연동 수정] 패턴 H와 I의 주소(MY_ADDRESS, PEER_ADDRESS)는 반드시 서로 교차해야 함
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 I — 과제14 게이트웨이 1184 (터치카운트+reset)]
// 시험 키워드: "과제 14주", "게이트웨이 1184", "터치 카운트 전송",
//             "reset 명령", "터치스위치 D4"
//
// [1. INCLUDE]
//   #include <SoftwareSerial.h>   // 공통 블록
//
// [2. GLOBAL]
//   공통 블록 (MY_ADDRESS=1184, PEER_ADDRESS=1183) +
//   #define TOUCH_PIN 2   // D4(GPIO2)
//   int count = 0;
//   bool lastTouch = false;
//
// [3. FUNCTION]
//   loraSetup(), loraSend(), loraReceive() (공통 블록)
//
// [4. SETUP]
//   pinMode(TOUCH_PIN, INPUT);   // 터치센서 자체 출력 → INPUT (PULLUP 아님)
//   loraSetup();
//
// [5. LOOP]
//   // 터치 상승 엣지 감지 (뗄 때 카운트)
//   bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);
//   if (!nowTouch && lastTouch) { count++; loraSend(PEER_ADDRESS, String(count)); }
//   lastTouch = nowTouch;
//   // 모니터 reset 명령
//   if (Serial.available()) {
//     String cmd = Serial.readStringUntil('\n'); cmd.trim();
//     if (cmd == "reset") { count=0; loraSend(PEER_ADDRESS, "reset"); }
//   }
//   delay(50);   // 디바운스
//
// [필수] loraSetup(), pinMode(TOUCH_PIN, INPUT), 엣지 감지 로직
// [수정 조건] MY_ADDRESS(=1184), PEER_ADDRESS(=1183), TOUCH_PIN,
//             "누를 때" 카운트 원하면: if (nowTouch && !lastTouch) 로 변경
// [주의] TOUCH_PIN = D4(GPIO2) — 부팅 시 HIGH 필요, 터치=LOW 출력 센서와 호환
//        delay(50)은 디바운스 최소화용 — 인터럽트 방식으로 대체 가능 (패턴 L 참조)
// A 보드 역할: 이 패턴 — 터치 감지·전송·reset (게이트웨이 1184)
// B 보드 역할: 패턴 H — LCD+RGB 출력·reset 처리 (엔드노드 1183)
// 양쪽 공통: LoRa 공통 블록 (#undef/#define으로 주소 재정의)
// A 보드에서만 필요: 터치핀 감지, count++ 로직, loraSend(count), reset 전송
// B 보드에서만 필요: LCD 초기화·출력, RGB 색 변경, reset 수신 처리
// [결합] 인터럽트 방식으로 변경 (패턴 L 구조):
//   volatile bool touched = false;
//   void IRAM_ATTR touchISR() { touched = true; }
//   setup: attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);
//   loop:  if (touched) { touched=false; count++; loraSend(PEER_ADDRESS,String(count)); }
// ============================================================

// ================================================================
// [패턴 I 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "과제 14주(1) LoRa 센서 제어" — 게이트웨이 1184 역할 (터치카운트 송신)
//   2. "터치스위치를 누를 때마다 카운트를 증가시켜 LoRa로 전송하라"
//   3. "시리얼 모니터에서 reset 입력 시 카운트를 0으로 초기화하고 엔드노드에 전달하라"
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. MY_ADDRESS=1184, PEER_ADDRESS=1183 으로 수정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = A 보드 게이트웨이 (주소 1184) — 터치 감지 + 전송
//   B 보드(엔드노드, 주소 1183)에는 패턴 H 업로드
// [수정 예시] 터치 핀 D4 → D3: #define TOUCH_PIN 0
//            단, D3(GPIO0)는 부팅 시 HIGH 필요 — 평소 HIGH 출력 터치센서는 OK
// [수정 예시] 뗄 때 → 누를 때 카운트:
//            if (nowTouch && !lastTouch) 로 변경
// [추가 예시] 인터럽트로 변경 (Polling → 인터럽트):
//            volatile bool touched = false;
//            void IRAM_ATTR touchISR() { touched = true; }
//            setup에: attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);
//            loop에: if (touched) { touched=false; count++; loraSend(...); }
//            → 패턴 L (참고 패턴) 의 인터럽트 구조 참조
// [연동 수정] 패턴 H와 I의 주소는 반드시 서로 교차 → H의 MY_ADDRESS = I의 PEER_ADDRESS
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 J — 프레임 @CMD#VAL! 게이트웨이]
// 시험 키워드: "교재 12·13장 프레임", "@CMD#VAL! 형식", "프레임 파싱 게이트웨이"
//
// [1. INCLUDE]  #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   공통 블록 (MY_ADDRESS=116, PEER_ADDRESS=115) +
//   #define FRAME_START '@'  #define FRAME_SEP '#'  #define FRAME_END '!'
//   const unsigned long RESP_TIMEOUT = 3000;
//   String frameCmd="", frameVal="";  unsigned long sendTime=0;  bool waiting=false;
//
// [3. FUNCTION]  makeFrame(), parseFrame() + 공통 블록
//
// [4. SETUP]  loraSetup();
//
// [5. LOOP]
//   모니터 입력 → 공백 구분 → makeFrame() → loraSend()
//   loraReceive() → parseFrame() → 결과 출력
//
// [수정 조건] FRAME_START/SEP/END, RESP_TIMEOUT
// [결합] 과제 13주 프레임 !CMD@VAL# 으로: FRAME_START='!' FRAME_SEP='@' FRAME_END='#'
// A 보드 역할: 이 패턴 / B 보드 역할: 패턴 K (또는 L02_04_Frame_B_EndNode)
// ============================================================

// ================================================================
// [패턴 J 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "교재 12·13장 @CMD#VAL! 프레임을 LoRa 통신에 적용하라"
//   2. "명령과 값을 구분자로 묶어 LoRa 전송 → B에서 파싱 처리"
//   3. 프레임 형식 오류 시 @ERR#FRAME! 응답이 필요한 문제
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. FRAME_START='@', FRAME_SEP='#', FRAME_END='!' 확인 (B와 반드시 일치)
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = A 보드 게이트웨이 (주소 116) — 명령 프레임 전송
//   B 보드(주소 115)에는 패턴 K 또는 L02_04_Frame_B_EndNode 업로드
// [수정 예시] 프레임 문자 과제 13주 형식으로 변경:
//            FRAME_START='!', FRAME_SEP='@', FRAME_END='#' (패턴 K 참조)
// [수정 예시] 타임아웃 5초: const unsigned long RESP_TIMEOUT = 5000
// [수정 예시] 명령어 추가: "SERVO 90" → 자동으로 @SERVO#90! 프레임으로 감싸짐
// 참고: 완전한 코드는 04_LoRa_집중대비/02_양방향통신/L02_04_Frame_A_Gateway 참조
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 K — 프레임 !CMD@VAL# 엔드노드]
// 시험 키워드: "과제 13주 프레임", "!CMD@VAL# 형식", "프레임 파싱 엔드노드",
//             "LED@ON# 명령 처리", "ECHO 반환"
//
// [1. INCLUDE]  #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   공통 블록 (MY_ADDRESS=115, PEER_ADDRESS=116) +
//   #define FRAME_START '!'  #define FRAME_SEP '@'  #define FRAME_END '#'
//   String frameCmd="", frameVal="";
//
// [3. FUNCTION]  makeFrame(), parseFrame(), handleCommand() + 공통 블록
//
// [4. SETUP]
//   pinMode(LED_BUILTIN, OUTPUT); digitalWrite(LED_BUILTIN, HIGH);
//   loraSetup();
//
// [5. LOOP]
//   String rx = loraReceive();
//   if (rx.length()==0) return;
//   if (!parseFrame(rx)) reply = makeFrame("ERR","FRAME");
//   else reply = handleCommand(frameCmd, frameVal);
//   loraSend(PEER_ADDRESS, reply);
//
// [수정 조건] FRAME_START/SEP/END, handleCommand() 내 명령 분기 추가
// [결합] DHT 명령 추가: if (cmd=="TEMP") return makeFrame("TEMP", String(dht.readTemperature(),1));
// A 보드 역할: 패턴 J (또는 L02_05_Frame2_A_Gateway) / B 보드 역할: 이 패턴
// ============================================================

// ================================================================
// [패턴 K 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "과제 13주 !CMD@VAL# 프레임을 LoRa 엔드노드에 적용하라"
//   2. "!LED@ON# !LEDPWM@512# !GET@COUNT# 명령을 처리하고 회신하라"
//   3. 패턴 J 의 B 보드 역할 (프레임 !CMD@VAL# 버전)
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. FRAME_START='!', FRAME_SEP='@', FRAME_END='#' 확인 (A와 반드시 일치)
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = B 보드 엔드노드 (주소 115) — 명령 수신·처리
//   A 보드(주소 116)에는 패턴 J 의 프레임 문자를 ! @ # 로 변경하거나
//   04_LoRa_집중대비/L02_05_Frame2_A_Gateway 를 그대로 사용
// [수정 예시] 프레임 형식 @CMD#VAL! 로 변경:
//            FRAME_START='@', FRAME_SEP='#', FRAME_END='!' (패턴 J 참조)
// [수정 예시] 명령 추가: handleCommand() 에 else if (cmd == "SERVO") { ... } 추가
// [추가 예시] DHT 명령 추가:
//            if (cmd == "TEMP") { float t=dht.readTemperature(); return makeFrame("TEMP",String(t,1)); }
// 참고: 완전한 코드는 04_LoRa_집중대비/02_양방향통신/L02_05_Frame2_B_EndNode 참조
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 L — 인터럽트+LoRa 게이트웨이]
// 시험 키워드: "인터럽트 LoRa", "IRAM_ATTR", "플래그 방식", "ISR 금지 사항"
//
// [1. INCLUDE]  #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   공통 블록 (MY_ADDRESS=116, PEER_ADDRESS=115) +
//   #define INT_PIN D4  #define INT_MODE FALLING
//   const unsigned long DEBOUNCE_MS = 200;
//   volatile int intCount=0;  volatile boolean intFlag=false;
//   volatile unsigned long lastIntTime=0;
//
// [3. FUNCTION]
//   void IRAM_ATTR intOccur()   // ISR: millis 디바운스, intCount++, intFlag=true
//   공통 블록 함수
//
// [4. SETUP]
//   loraSetup();
//   pinMode(INT_PIN, INPUT);
//   attachInterrupt(digitalPinToInterrupt(INT_PIN), intOccur, INT_MODE);
//
// [5. LOOP]
//   if (intFlag) { intFlag=false; loraSend(PEER_ADDRESS, String(intCount)); }
//
// [필수] IRAM_ATTR, volatile, 플래그 방식 (ISR 안에서 loraSend 금지)
// [수정 조건] INT_PIN, INT_MODE(FALLING/RISING/CHANGE), DEBOUNCE_MS
// [주의] ISR 내 Serial.print/delay/loraSend 절대 금지
// A 보드 역할: 이 패턴 / B 보드 역할: 패턴 D 또는 H
// ============================================================

// ================================================================
// [패턴 L 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "인터럽트로 터치/버튼을 감지해 LoRa로 카운트를 전송하라"
//   2. "ISR에서 직접 LoRa 송신하면 안 된다 — 플래그 방식으로 구현하라"
//   3. 패턴 I(폴링 방식 카운트)에서 인터럽트 방식으로 변경 요청
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. INT_PIN, INT_MODE 수정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = A 보드 게이트웨이 (주소 116) — 인터럽트 감지 + 전송
//   B 보드(주소 115)에는 수신 처리 패턴 D 또는 H 업로드
// [수정 예시] RISING 인터럽트 (PIR 감지 시): INT_MODE = RISING
// [수정 예시] 디바운스 시간 단축: DEBOUNCE_MS = 50 (반응 빠르게)
// [수정 예시] 인터럽트 핀 D3로 변경: INT_PIN = D3 (GPIO0, 부팅시 HIGH 주의)
// [추가 예시] Ticker 타이머 주기 전송으로 대체:
//            #include <Ticker.h>  Ticker tk;
//            void timerSend() { loraSend(PEER_ADDRESS, String(count)); }
//            setup에: tk.attach(2.0, timerSend);  // 2초마다
// [주의] ISR 안에서 Serial.print·delay·loraSend 금지 → 반드시 플래그(volatile bool)로 처리
// [주의] ISR 선언에 IRAM_ATTR(또는 ICACHE_RAM_ATTR) 필수
// 참고: 완전한 코드는 04_LoRa_집중대비/07_인터럽트_타이머/L07_01_IntSend_A_Gateway 참조
// ================================================================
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

// ============================================================
// [기능 조립 가이드: 패턴 M — ACK+재전송 게이트웨이]
// 시험 키워드: "재전송", "ACK 응답", "신뢰성 LoRa", "@ACK#n! 프레임"
//
// [1. INCLUDE]  #include <SoftwareSerial.h>
//
// [2. GLOBAL]
//   공통 블록 (MY_ADDRESS=116, PEER_ADDRESS=115) +
//   const unsigned long ACK_TIMEOUT = 3000;   // [수정]
//   const int MAX_RETRY = 1;                   // [수정]
//   #define FRAME_START '@'  #define FRAME_SEP '#'  #define FRAME_END '!'
//   int seq = 0;
//
// [3. FUNCTION]
//   makeFrame(), sendWithAck() — ACK 대기 + 재전송 루프
//   공통 블록 함수
//
// [4. SETUP]  loraSetup();
//
// [5. LOOP]
//   모니터 입력 → seq++ → sendWithAck(seq, text)
//
// [수정 조건] ACK_TIMEOUT, MAX_RETRY, 프레임 문자
// [주의] sendWithAck() 내부에서 loraReceive() 폴링 → 다른 LoRa 수신과 충돌 가능
// A 보드 역할: 이 패턴 / B 보드 역할: @ACK#n! 반환 엔드노드 (L02_06_AckRetry_B_EndNode)
// ============================================================

// ================================================================
// [패턴 M 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "전송 후 응답이 없으면 재전송 로직을 구현하라"
//   2. "확인 응답(ACK) 방식으로 신뢰성 있는 LoRa 통신을 구현하라"
//   3. 거리 멀어서 패킷 손실 가능성이 있는 환경에서 안정성 필요 시
// 활성화 방법:
//   1. 위의 활성 setup()/loop() 전체를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
//   3. ACK_TIMEOUT, MAX_RETRY 조정
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [A 보드 vs B 보드]
//   이 패턴 = A 보드 게이트웨이 (주소 116) — ACK 대기 + 재전송
//   B 보드(주소 115)에는 @MSG#n:text! 수신 후 @ACK#n! 반환 코드 필요
//   (04_LoRa_집중대비/02_양방향통신/L02_06_AckRetry_B_EndNode 참조)
// [수정 예시] 타임아웃 5초, 최대 2회 재전송:
//            ACK_TIMEOUT=5000, MAX_RETRY=2
// 참고: 완전한 코드는 04_LoRa_집중대비/02_양방향통신/L02_06_AckRetry_A_Gateway 참조
// ================================================================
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
