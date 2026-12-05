/*
 * ==================================================================
 * 코드명   : CH14_06_LoRa_BiDir_Gateway
 * 분류     : [수업] 교재 실험 14-3 게이트웨이 기반 (최소 수정: trim() + 빈 줄 무시 추가)
 * 구현 기능: 게이트웨이(주소 116). 시리얼 모니터에 입력한 한 줄을 엔드 노드(115)로 AT+SEND,
 *            엔드 노드가 보낸 +RCV 응답(온습도 등)을 파싱해 출력
 * 장/주차  : 14장 LoRa / 13주 (교재 전용, 강의 PDF에는 없음)
 * 출처     : 교재 p.436~440 (실험 14-3, ESP8266_RYLR_Rx_biDirectionComm),
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1  (짝: CH14_05_LoRa_BiDir_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(교재 지시). trim() 추가로 "Both NL & CR"도 동작
 * 입력 예시: DHT  /  LED ON  /  LED OFF
 * 예상 출력: LED ON / ---- / AT+SEND=115,6,LED ON / ----
 *            수신 데이터 스트링 : +RCV=115,38,<Temperature: 24.70 / Humidity: 31.50>,-37,43
 *            Rx Data (Payload) : <Temperature: 24.70 / Humidity: 31.50>
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 내 주소(116), 상대 주소(AT+SEND=115)
 * 원본 대비: command를 읽은 직후 command.trim() 추가(끝의 '\r' 제거 → 길이도 정확해짐),
 *            빈 줄(엔터만)이면 송신하지 않음(원본은 AT+SEND=115,0, 를 보내 +ERR 발생).
 *            그 외 로직·출력 형식은 원본 그대로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); //SoftwareSerial 객체 생성

#define DEBUG true // LoRa 응답 디버깅 용도
String rcvString=""; // LoRa 모듈로부터 수신된 문자열을 저장하는 변수 선언

// 초기화: LoRa 설정(주소 116)
void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); // LoRa 모듈과 시리얼 개방, 통신속도는 초기값(115200)으로 설정
  // ===== [시험 수정 구간: LoRa 설정] =====
  sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
  sendData("AT+RESET\r\n",300,DEBUG); // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
  sendData("AT+BAND=920900000\r\n",300,DEBUG); // RF 주파수를 920.9MHz로 설정
  sendData("AT+ADDRESS=116\r\n",300,DEBUG); // 모듈 주소 설정 (116)
  sendData("AT+NETWORKID=6\r\n",300,DEBUG); // 네트워크 ID 설정
  // ===== [수정 구간 끝] =====
  Serial.println("LoRa Ready !!");
}

// AT 명령을 보내고 timeout(ms) 동안 응답을 모아 반환 (debug면 모니터에 출력)
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 추가
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
}

// 반복: 모니터 입력 → 엔드 노드로 송신 / LoRa 수신 → +RCV 파싱 출력
void loop() {
  while(Serial.available()) { //수신버퍼에 수신 데이터가 있는지 확인 (시리얼 모니터로부터 수신)
    String command=Serial.readStringUntil('\n'); // 수신버퍼에서 '\n' 문자까지 문자열을
                                                 // 읽어 '\n' 문자전 까지 문자열 변수에 저장
    command.trim(); // [추가] 끝의 '\r'·공백 제거 ("Both NL & CR" 대응)
    if (command.length() == 0) continue; // [추가] 빈 줄이면 송신 안 함
    Serial.println(command); //문자열 출력
    // ===== [시험 수정 구간: 상대 주소] =====
    // 엔드 노드(주소115)로 문자열 전송
    Serial2.print("AT+SEND=115,"+(String)command.length()+","+command+"\r\n");
    delay(300);
    Serial.println("----------------------------");
    Serial.print("AT+SEND=115,"+(String)command.length()+","+command+"\r\n");
    Serial.println("----------------------------");
    // ===== [수정 구간 끝] =====
  }

  if(Serial2.available()){ //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
    rcvString = Serial2.readStringUntil('\n'); // 수신버퍼에서 '\n' 문자까지 문자열을
                                               // 읽어 '\n' 문자전 까지 문자열 변수에 저장
    if(rcvString.startsWith("+RCV=")) { //읽어들인 문자열이 문자열 "+RCV="로 시작하는 확인
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : "+rcvString); //문자열 출력
      Serial.println("수신 데이터 스트링 길이 : "+(String)rcvString.length()); //문자열 출력
      int fstCommaPosi=rcvString.indexOf(","); // 첫번째 콤마 위치
      //송신기 주소 ID 추출
      String TxAddress= rcvString.substring(rcvString.indexOf("=")+1, fstCommaPosi);
      int sndCommaPosi=rcvString.indexOf(",", fstCommaPosi+1); //두번째 콤마 위치
      // 데이터 길이 추출
      String dataLength= rcvString.substring(fstCommaPosi+1,sndCommaPosi);
      int thirdCommaPosi=rcvString.indexOf(",", sndCommaPosi+1); //세번째 콤마 위치
       // 수신 데이터 추출
      String rxData= rcvString.substring(sndCommaPosi+1,thirdCommaPosi);
      Serial.println("Rx Data (Payload) : "+rxData); //문자열 출력
      Serial.println("----------------------------");
    }
  }
}
