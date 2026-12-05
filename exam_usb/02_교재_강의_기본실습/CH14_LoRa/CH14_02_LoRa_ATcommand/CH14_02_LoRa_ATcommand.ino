/*
 * ==================================================================
 * 코드명   : CH14_02_LoRa_ATcommand
 * 분류     : [수업] 강의 [실습 1] / 교재 실험 14-1 기반 (교재 조판 오타 수정)
 * 구현 기능: 시리얼 모니터 ↔ LoRa 모듈(RYLR896) 바이트 중계. 모니터에 AT 커맨드를 직접 입력해서
 *            모듈 설정 변경/확인. 두 보드에 모두 올리면 손으로 AT+SEND 쳐서 보드끼리 대화 가능.
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 강의 p.28~32, 교재 p.420~425 (ESP8266_RYLR_ATcommand),
 *            original_code/CH14/CH14-02_ATcommand_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1 (대화 실험은 각 2개)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "Both NL & CR" (필수! 아니면 +ERR=1)
 * 입력 예시: AT / AT+RESET / AT+PARAMETER=10,7,1,7 / AT+BAND=920900000 / AT+ADDRESS=115 /
 *            AT+NETWORKID=6 / AT+BAND? / AT+SEND=116,5,HELLO
 * 예상 출력: +OK / +RESET +READY / +BAND=920900000 / (상대 보드) +RCV=115,5,HELLO,-40,11
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 번호
 * 원본 대비: 강의판 그대로. 교재판 조판 오타 voidsetup()/voidloop()/charch= 는 강의판 형태로 정상화.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
// ===== [수정 구간 끝] =====
SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

// 초기화: 시리얼 모니터, LoRa 모듈 시리얼 개방
void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); //LoRa 모듈과 시리얼 개방, 통신속도는 초기값(115200)으로 설정
}

// 반복: LoRa→모니터, 모니터→LoRa 바이트 중계
void loop() {

  if(Serial2.available()>0) {//LoRa 모듈이 보낸 포트2 수신버퍼에 수신 데이터가 있는지 확인
    while(Serial2.available()) { // 포트2 수신버퍼에 수신 데이터가 있는 동안 동작
      char ch=Serial2.read(); //버퍼에서 1바이트 읽어 오기
      Serial.print(ch); // 읽어온 데이터를 시리얼 모니터에 출력
    }
  }

  if(Serial.available()>0) { //시리얼 모니터에서 보낸 포트0 수신버퍼에 수신 데이터가 있는지 확인
    String cmd=""; // AT 커맨드를 저장할 스트링 초기화

    while(Serial.available()) { // 포트0 수신버퍼에 수신 데이터가 있는 동안 동작
      cmd += (char)Serial.read(); //버퍼에서 1바이트씩 읽어와 커맨드 스트링에 추가
    }
    Serial2.print(cmd); // 읽어온 AT 커맨드를 LoRa 모듈로 송신 ("Both NL & CR"이면 끝에 \r\n 포함)
  }
}
