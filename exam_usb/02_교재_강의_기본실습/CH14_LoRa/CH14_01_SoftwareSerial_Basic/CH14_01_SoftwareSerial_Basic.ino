/*
 * ==================================================================
 * 코드명   : CH14_01_SoftwareSerial_Basic
 * 분류     : [수업] 강의 p.25 / 교재 p.418 SoftwareSerial 사용법 부분 코드 기반 (실행 틀 보충, 원문 오타 수정)
 * 구현 기능: SoftwareSerial Serial2(12,14) 선언 → begin(115200) → LoRa 모듈에 "AT" 한 번 송신(print)
 *            → 모듈 응답을 1바이트씩 read() 해서 시리얼 모니터에 출력 (배선 확인용 최소 코드)
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 강의 p.24~25, 교재 p.418, original_code/CH14/CH14-01_SoftwareSerialSnippet_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12)=RxPin, RXD-D5(GPIO14)=TxPin (교차 연결)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음 (리셋하면 자동으로 AT 송신)
 * 예상 출력: AT 송신 → +OK
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 번호
 * 원본 대비: 교재판 "#define TxPin14"(공백 누락) → "#define TxPin 14".
 *            원문은 부분 코드(begin/read/print 문장만)라 setup()/loop() 틀을 붙이고 cmd 변수에 "AT\r\n"을 넣음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정 (모듈 TXD 연결)
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정 (모듈 RXD 연결)  ← 교재 "TxPin14" 오타 수정
// ===== [수정 구간 끝] =====

SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

// 초기화: 두 시리얼 개방 후 LoRa 모듈에 AT 송신
void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); // 시리얼 포트 초기화: LoRa 모듈 디폴트 전송률 115200

  delay(500);
  Serial.println();
  Serial.println("SoftwareSerial 테스트: LoRa 모듈에 AT 송신");
  String cmd = "AT\r\n"; // AT 명령은 반드시 \r\n 으로 끝남
  Serial2.print(cmd);    // LoRa 모듈로 쓰기(송신)
}

// 반복: LoRa 모듈이 보낸 바이트를 읽어 시리얼 모니터에 그대로 출력
void loop() {
  while (Serial2.available()) {  // 수신버퍼에 데이터가 있는 동안
    char ch = Serial2.read();    // 버퍼에서 1바이트 읽기(수신)
    Serial.print(ch);            // 시리얼 모니터에 출력
  }
}
