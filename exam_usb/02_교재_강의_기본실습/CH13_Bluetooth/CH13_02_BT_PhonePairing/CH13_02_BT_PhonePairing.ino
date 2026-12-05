/*
 * ==================================================================
 * 코드명   : CH13_02_BT_PhonePairing
 * 분류     : [수업] 교재 실험 13-2 (ESP8266_BT_Phone_Pairing) 기반 (원문 그대로)
 * 구현 기능: 스마트폰 "Serial Bluetooth Terminal" 앱 → HC-06 → NodeMCU 로 받은 문자열을
 *            시리얼 모니터에 "input value : ..." 로 출력
 * 장/주차  : 13장 블루투스 / 12주
 * 출처     : 교재 p.381~386 (실험 13-2, 그림 13.12~13.24), 강의 p.47~48(SPP, 앱)
 *            original_code/CH13/CH13-02_BT_PhonePairing_book.txt
 * 준비 부품: NodeMCU 1, HC-06 1, 스마트폰(Android, Serial Bluetooth Terminal - Kai Morich)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : HC-06 VCC-3.3V, GND-GND, TXD → D6(GPIO12), RXD ← D7(GPIO13)
 * 시리얼   : 시리얼 모니터 115200 bps / HC-06 38400 bps (실험 13-1 에서 AT+BAUD6 으로 바꾼 값)
 * 입력 예시: (앱에서) welcome!!!
 * 예상 출력: input value : welcome!!!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → BT 통신속도 (과제 13주는 57600)
 * 원본 대비: 원본 로직 그대로. 통신속도를 수정 구간 상수로 뺌.
 *            페어링 순서: 폰 설정 > 블루투스 > myBT 선택 > PIN 4321 → 앱 메뉴 > Devices >
 *            Bluetooth Classic > myBT → "Connected"
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 13 // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정
const long BT_BAUD = 38400; // [실험 13-1]에서 설정된 통신속도 (과제 13주: 57600)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // SoftwareSerial 인스턴스 생성

String myString=""; //BT로부터 수신된 문자열을 저장하는 변수 선언

void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial3.begin(BT_BAUD); // BT와 시리얼 개방, [실험 13-1]에서 설정된 통신속도로 설정
}

// BT 수신 문자를 모아 한 번에 출력
void loop() {
  while (Serial3.available()) { // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    char myChar = (char) Serial3.read(); //버퍼에서 1바이트 읽어오기
    myString+=myChar; //수신문자를 문자열에 추가
    delay(5); // 5ms 지연
  }

  if (!myString.equals("")) { //수신문자열이 비어있는지 확인
    Serial.println("input value : "+myString); // 수신문자열을 시리얼 모니터에 출력
    myString=""; //수신문자열을 초기화
  }
}
