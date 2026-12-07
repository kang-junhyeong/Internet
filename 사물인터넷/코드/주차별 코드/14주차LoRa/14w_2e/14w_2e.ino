#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); //SoftwareSerial 객체 생성

#define DEBUG true //LoRa 응답 디버깅 용도
int value = 0; // 2초마다 페이로드 증가 값을 저장하는 변수
unsigned long lastTime= 0; // millis() 함수가 리턴한 이전시간을 저장하는 변수

void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); // LoRa모듈과 통신속도를 초기값(115200)으로 설정
  sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
  sendData("AT+RESET\r\n",300,DEBUG); // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
  sendData("AT+BAND=921100000\r\n",300,DEBUG); // RF 주파수를 920.9MHz로 설정
  sendData("AT+ADDRESS=3925\r\n",300,DEBUG); // 모듈 주소 설정 (115)
  sendData("AT+NETWORKID=5\r\n",300,DEBUG); // 네트워크 ID 설정
  Serial.println("LoRa Ready !!");
}

String sendData(String command, const int timeout, boolean debug) {
  String response = ""; // LoRa 모듈로부터 온 응답문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열에 추가
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
}

void loop(){
  if (millis() - lastTime > 2000) { // 2초가 지났는지 확인
    lastTime= millis(); // 현재시간을 이전시간에 저장
    ++value; // 값 증가

    String message="Welcome to Koreatech"+(String)value;
    //LoRa 모듈로 전송
    Serial2.print("AT+SEND=3926,"+(String)message.length()+","+message+"\r\n");
    //시리얼 모니터에 문자열 출력
    Serial.println("AT+SEND=3926,"+(String)message.length()+","+message+"\r\n");
  }
}