/*
 * ==================================================================
 * 코드명   : CH14_04_LoRa_Rx_SimpleMessage
 * 분류     : [수업] 강의 [실습 2] / 교재 실험 14-2 게이트웨이 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 게이트웨이(주소 116). LoRa로 받은 줄을 출력하고 "+RCV=" 줄이면
 *            콤마 위치(indexOf/substring)로 송신주소·길이·데이터(Payload) 추출해 출력
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 강의 p.33, 36~39 / 교재 p.428~431 (ESP8266_RYLR_Rx_SimpleMessage),
 *            original_code/CH14/CH14-04_RxSimpleMessage_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1  (짝: CH14_03_LoRa_Tx_SimpleMessage)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "Both NL & CR"(강의 화면 설정. 입력은 하지 않음)
 * 입력 예시: 없음
 * 예상 출력: ----------------------------
 *            수신 데이터 스트링 : +RCV=115,22,Welcome to Koreatech 6,-38,42
 *            수신 데이터 스트링 길이 : 42      (끝의 '\r' 포함이라 +1)
 *            Rx Data (Payload) : Welcome to Koreatech 6
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 내 주소(AT+ADDRESS=116)
 * 원본 대비: 강의판 그대로(수정 없음). 교재판은 "LoRaReady !!"(공백 없음)만 다름.
 *            참고: 페이로드에 콤마가 있으면 rxData가 잘림 → _EXTRA_자체제작/CH14_X03 길이 기반 파싱 참고.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

#define DEBUG true // LoRa 응답 디버깅 용도
String rcvString=""; // LoRa 모듈로 부터 수신된 문자열을 저장하는 변수 선언

// 초기화: LoRa 모듈을 AT 명령으로 설정
void setup() {
   Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
   Serial2.begin(115200); // LoRa 모듈과 시리얼 개방, 통신속도는 초기값(115200)으로 설정
   // ===== [시험 수정 구간: LoRa 설정] =====
   sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
   sendData("AT+RESET\r\n",300,DEBUG); // 모듈리셋
   sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
   sendData("AT+BAND=920900000\r\n",300,DEBUG); // RF 주파수를 920.9MHz로 설정
   sendData("AT+ADDRESS=116\r\n",300,DEBUG); // 모듈 주소 설정 (116)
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

// 반복: LoRa 수신 줄을 읽어 +RCV 파싱
void loop() {
  if(Serial2.available()){ // LoRa 모듈이 보낸 포트2 수신버퍼에 수신 데이터가 있는지 확인
     rcvString = Serial2.readStringUntil('\n'); //수신버퍼에서 문자 '\n' 까지 읽어 들여 문자열 변수에 저장

     Serial.println("----------------------------");
     Serial.println("수신 데이터 스트링 : "+rcvString); //문자열 출력
     Serial.println("수신 데이터 스트링 길이 : "+(String)rcvString.length()); //문자열 출력

     if(rcvString.startsWith("+RCV=")) { //읽어들인 문자열이 문자열 "+RCV="로 시작하는 확인

        int fstCommaPosi=rcvString.indexOf(","); // 첫번째 콤마 위치
        String TxAddress = rcvString.substring(rcvString.indexOf("=")+1,fstCommaPosi); //송신기 주소 ID 추출

        int sndCommaPosi=rcvString.indexOf(",", fstCommaPosi+1); //두번째 콤마 위치
        String dataLength = rcvString.substring(fstCommaPosi+1,sndCommaPosi); // 데이터 길이 추출

        int thirdCommaPosi=rcvString.indexOf(",", sndCommaPosi+1); // 세번째 콤마 위치
        String rxData = rcvString.substring(sndCommaPosi+1,thirdCommaPosi); // 수신 데이터 추출

        Serial.println("Rx Data (Payload) : "+rxData); //문자열 출력
        Serial.println("----------------------------");
     }
  }
}
