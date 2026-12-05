/*
 * ==================================================================
 * 코드명   : CH13_01_BT_ATcommand
 * 분류     : [수업] 교재 실험 13-1 (ESP8266_BT_ATcommand) / 강의 p.41~46 기반 (원문 그대로)
 * 구현 기능: PC 시리얼 모니터 ↔ NodeMCU ↔ HC-06 중계. 시리얼 모니터에서 AT 커맨드를 입력하면
 *            Serial3(SoftwareSerial)로 HC-06 에 보내고, HC-06 응답을 시리얼 모니터에 출력
 * 장/주차  : 13장 블루투스 / 12주(강의 [12주] 시리얼통신_BT 후반부)
 * 출처     : 교재 p.373~381 (실험 13-1, 그림 13.3, 표 13.4), 강의 p.43(AT 표) p.45(SoftwareSerial) p.46(연결)
 *            original_code/CH13/CH13-01_BT_ATcommand_book.txt, CH13-01_SoftwareSerial_snippet_*.txt
 * 준비 부품: NodeMCU 1, HC-06 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : HC-06 VCC-3.3V, GND-GND, HC-06 TXD → D6(GPIO12, RxPin), HC-06 RXD ← D7(GPIO13, TxPin)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄"(Newline) / HC-06 9600 bps(초기값)
 * 입력 예시: AT   /   AT+NAMEmyBT   /   AT+PIN4321   /   AT+BAUD6
 * 예상 출력: AT : OK  /  AT+NAMEmyBT : OKsetname  /  AT+PIN4321 : OKsetPIN  /  AT+BAUD6 : OK38400
 *            (과제 13주 예: AT+NAMEkhj9080 → OKsetname, AT+PIN1183 → OKsetPIN, AT+BAUD7 → OK57600)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → HC-06 현재 통신속도 (AT+BAUD 변경 후에는 그 속도로 바꿔 다시 업로드)
 * 원본 대비: 원본 로직 그대로. 통신속도를 수정 구간 상수로 뺀 것만 다름.
 *            (참고) AT 설정은 스마트폰과 연결되지 않은 상태(HC-06 LED 깜빡임)에서 해야 함.
 *            "Both NL & CR" 이면 '\r' 이 붙어 HC-06 이 명령을 인식 못할 수 있음 → "새 줄" 사용.
 *            설정 속도를 바꿔 가며 쓰려면 _EXTRA_자체제작/CH13_X01_BT_ATRelay_Baud 참고.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 *
 * [AT 커맨드 표 — 강의 p.43 = 교재 표 13.4]
 *   AT           → OK          (연결 확인)
 *   AT+NAMEname  → OKsetname   (이름, 초기 HC-06)
 *   AT+PINxxxx   → OKsetPIN    (비밀번호 4자리, 초기 1234)
 *   AT+BAUDn     → OK<속도>     (초기 9600)
 *   AT+VERSION   → OKlinorV1.8
 *   BAUD 코드: 1=1200 2=2400 3=4800 4=9600 5=19200 6=38400 7=57600 8=115200
 *              9=230400 A=460800 B=921600 C=1382400
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정 (← HC-06 TXD)
#define TxPin 13 // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정 (→ HC-06 RXD)
const long BT_BAUD = 9600; // HC-06 현재 통신속도 (초기값 9600, AT+BAUD6 후 38400, AT+BAUD7 후 57600)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // SoftwareSerial 인스턴스 생성

void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial3.begin(BT_BAUD); // 블루투스 모듈과 시리얼 개방, 통신속도는 초기값(9600)으로 설정
}

// 시리얼 모니터 → HC-06 / HC-06 → 시리얼 모니터 중계
void loop() {
  if (Serial.available()>0) { //수신버퍼에 수신 데이터가 있는지 확인 (시리얼 모니터로부터 수신)
    String cmd = Serial.readStringUntil('\n'); //수신버퍼에서 커맨드 종료 문자까지 읽음
    Serial.println();
    Serial.print(cmd+" : "); // 시리얼 모니터에 AT 커맨드 출력
    Serial3.print(cmd ); // 읽어온 AT 커맨드를 블루투스 모듈로 송신
  }

  if (Serial3.available()>0) { // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    while(Serial3.available()) { // 수신버퍼에 수신 데이터가 있는 동안 동작
      char ch = Serial3.read(); //버퍼에서 1바이트 읽어오기
      Serial.print(ch); // 읽어온 데이터를 시리얼 모니터에 출력
    }
  }
}
