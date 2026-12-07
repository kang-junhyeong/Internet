#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입
#include <LiquidCrystal_I2C.h>  // LCD 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); //SoftwareSerial 객체 생성

const int rledPin = 0;
const int gledPin = 2;
const int bledPin = 13;

#define lcdAddress 0x27  // lcd 주소 값
#define lcdColumns 16    // 열의 수
#define lcdRows 2        // 행의 수
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);  // 인스턴스 생성
String InitMessage = "Welcome I2C LCD";                  // 초기메시지

#define DEBUG true // LoRa 응답 디버깅 용도
String rcvString=""; // LoRa 모듈로 부터 수신된 문자열을 저장하는 변수 선언

void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); // LoRa 모듈과 통신속도를 초기값(115200)으로 설정
  sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
  sendData("AT+RESET\r\n",300,DEBUG); // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
  sendData("AT+BAND=921100000\r\n",300,DEBUG); // RF 주파수를 921.1MHz로 설정
  sendData("AT+ADDRESS=3925\r\n",300,DEBUG); // 모듈 주소 설정
  sendData("AT+NETWORKID=5\r\n",300,DEBUG); // 네트워크 ID 설정
  Serial.println("LoRa Ready !!");

  pinMode(rledPin, OUTPUT);
  pinMode(gledPin, OUTPUT);
  pinMode(bledPin, OUTPUT);
  digitalWrite(rledPin, LOW);
  digitalWrite(gledPin, LOW);
  digitalWrite(bledPin, LOW);

  lcd.init();              // lcd 초기화
  lcd.backlight();         // 백라이트 켜기
  lcd.print(InitMessage);  // 초기메시지 문자열 출력

  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // 온보드 LED 끄기(부논리)
}

String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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

      int count = rxData.toInt();
      int ledState = count % 4;

      lcd.clear();
      lcd.print("led state");
      lcd.setCursor(0,1); // 커서를 2행 1열로 이동
      lcd.print(rxData);

      if (ledState == 0) {
        digitalWrite(rledPin, LOW);
        digitalWrite(gledPin, LOW);
        digitalWrite(bledPin, LOW);
      }
      else if (ledState == 1) {
        digitalWrite(rledPin, HIGH);
        digitalWrite(gledPin, LOW);
        digitalWrite(bledPin, LOW);
      }
      else if (ledState == 2) {
        digitalWrite(rledPin, LOW);
        digitalWrite(gledPin, HIGH);
        digitalWrite(bledPin, LOW);
      }
      else if (ledState == 3) {
        digitalWrite(rledPin, LOW);
        digitalWrite(gledPin, LOW);
        digitalWrite(bledPin, HIGH);
      }
    }
  }
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      digitalWrite(rledPin, LOW);
      digitalWrite(gledPin, LOW);
      digitalWrite(bledPin, LOW);
      lcd.clear();
      lcd.print("led state");
      lcd.setCursor(0, 1);
      lcd.print("0");
      Serial2.print("AT+SEND=3926,5,reset\r\n");
      Serial.println("reset 전송 완료");
    }
  }
}