#include <SoftwareSerial.h>  //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12                       // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14                       // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin);  //SoftwareSerial 객체 생성

const int touchSensorPin = 2;

boolean lastTouch = LOW;     //이전 터치스위치 상태
boolean currentTouch = LOW;  //현재 터치스위치 상태
int touchInputNum = 0;       //터치센서 입력 횟수를 저장하는 변수 선언

#define DEBUG true      // LoRa 응답 디버깅 용도
String rcvString = "";  // LoRa 모듈로부터 수신된 문자열을 저장하는 변수 선언

void setup() {
  Serial.begin(115200);                               // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200);                              // LoRa 모듈과 통신속도는 초기값(115200)으로 설정
  sendData("AT\r\n", 300, DEBUG);                     // LoRa 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);               // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);  // RF 파라미터 설정
  sendData("AT+BAND=921100000\r\n", 300, DEBUG);      // RF 주파수를 921.1MHz로 설정
  sendData("AT+ADDRESS=3926\r\n", 300, DEBUG);        // 모듈 주소 설정
  sendData("AT+NETWORKID=5\r\n", 300, DEBUG);         // 네트워크 ID 설정
  Serial.println("LoRa Ready !!");

  pinMode(touchSensorPin, INPUT);  // 터치센서를 입력으로 설정
}

String sendData(String command, const int timeout, boolean debug) {
  String response = "";                  //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);                // LoRa 모듈에 커맨드 전송
  long int time = millis();              // 현재시간을 저장
  while ((time + timeout) > millis()) {  //타임아웃 기간 동안 처리
    while (Serial2.available()) {        //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
      char c = Serial2.read();           //버퍼에서 1바이트 읽어오기
      response += c;                     //응답 문자열 추가
    }
  }
  if (debug) {               //디버그가 참이면
    Serial.print(response);  // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;  // 응답 문자열 반환
}

void loop() {
  if(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
    rcvString = Serial2.readStringUntil('\n'); // 수신버퍼에서 '\n' 문자까지 문자열을
                                              // 읽어 '\n' 문자전 까지 문자열 변수에 저장
    if(rcvString.startsWith("+RCV=")) { //읽어들인 문자열이 문자열 "+RCV="로 시작하는 확인
      Serial.println("-------------------------");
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
      Serial.println("-------------------------");
      if(rxData == "reset"){
        touchInputNum = 0;
        Serial.println("현재 터치: " + String(touchInputNum));
      }
    }
  }

  currentTouch = digitalRead(touchSensorPin);      //현재 터치스위치 상태 읽음
  if (lastTouch == HIGH && currentTouch == LOW) {  //터치스위치가 눌려 졌음
    touchInputNum++;                               // 4로 초기화하지 않고 계속 1씩 증가
    String sendDataStr = String(touchInputNum);
    Serial.println("현재 터치: " + sendDataStr);
    Serial2.print("AT+SEND=3925," + String(sendDataStr.length()) + "," + sendDataStr + "\r\n");
    delay(50);
  }

  lastTouch=currentTouch; //이전 터치스위치 상태를 현재 터치스위치 상태로 변경
}