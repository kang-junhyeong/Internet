/*
 * ==================================================================
 * 코드명   : CH14_03_LoRa_Tx_SimpleMessage
 * 분류     : [수업] 강의 [실습 2] / 교재 실험 14-2 엔드 노드 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 엔드 노드(주소 115). setup에서 AT 명령으로 LoRa 설정 후
 *            2초마다 게이트웨이(116)로 "Welcome to Koreatech N" 송신 (N은 1씩 증가)
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 강의 p.33~35, 39 / 교재 p.425~428 (ESP8266_RYLR_Tx_SimpleMessage),
 *            original_code/CH14/CH14-03_TxSimpleMessage_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1  (짝: CH14_04_LoRa_Rx_SimpleMessage 또는 CH14_07 게이트웨이)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(입력 없음, 아무거나)
 * 입력 예시: 없음
 * 예상 출력: +OK ... LoRa Ready !! / AT+SEND=116,22,Welcome to Koreatech 1 (빈 줄) ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 내 주소(AT+ADDRESS), 상대 주소(AT+SEND=116), 주기(2000), 메시지
 * 원본 대비: 강의판 그대로(수정 없음). 교재판은 "Welcome to Koreatech"+value (공백 없음, 23바이트).
 *            요구사항 문구는 "숫자!" 이므로 시험에서 느낌표를 요구하면 +"!" 추가.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

#define DEBUG true // LoRa 응답 디버깅 용도
int value = 0; // 2초마다 페이로드 증가 값을 저장하는 변수
unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수

// 초기화: LoRa 모듈을 AT 명령으로 설정
void setup() {
   Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
   Serial2.begin(115200); // LoRa 모듈과 소프트웨어 시리얼 개방, 통신속도는 초기값(115200)으로 설정
   // ===== [시험 수정 구간: LoRa 설정] =====  (상대 보드와 PARAMETER/BAND/NETWORKID 같게, ADDRESS는 다르게)
   sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
   sendData("AT+RESET\r\n",300,DEBUG); // 모듈리셋
   sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
   sendData("AT+BAND=920900000\r\n",300,DEBUG); // RF 주파수를 920.9MHz로 설정
   sendData("AT+ADDRESS=115\r\n",300,DEBUG); // 모듈 주소 설정 (115)
   sendData("AT+NETWORKID=6\r\n",300,DEBUG); // 네트워크 ID 설정
   // ===== [수정 구간 끝] =====
   Serial.println("LoRa Ready !!");
}

// AT 명령을 보내고 timeout(ms) 동안 응답을 모아 반환 (debug면 모니터에 출력)
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃기간동안 처리
     while(Serial2.available()) { //LoRa 모듈이 보낸 포트2 수신버퍼에 수신데이터가 있는지 확인
        char c = Serial2.read(); //버퍼에서 1바이트 읽어 오기
        response+=c; //응답문자열 만들기
     }
  }
  if(debug) { //디버그가 참이면
     Serial.print(response); // 응답문자열을 시리얼 모니터에 출력
  }
  return response; // 응답문자열 반환
}

// 반복: 2초마다 게이트웨이(116)로 문자열 송신
void loop() {

  // ===== [시험 수정 구간: 송신 주기·상대 주소·메시지] =====
  if (millis() - lastTime > 2000) { // 2초가 지났는지 확인
   lastTime = millis(); // 현재시간을 이전시간에 저장
   ++value; // 값 증가

   String message="Welcome to Koreatech "+(String)value;
   Serial2.print("AT+SEND=116,"+(String)message.length()+","+message+"\r\n"); //LoRa 모듈로 전송
   Serial.println("AT+SEND=116,"+(String)message.length()+","+message+"\r\n"); //문자열 출력
  }
  // ===== [수정 구간 끝] =====
}
