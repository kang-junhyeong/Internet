/*
 * ==================================================================
 * 코드명   : CH14_05_LoRa_BiDir_EndNode
 * 분류     : [수업] 교재 실험 14-3 엔드 노드 기반 (최소 수정: trim() 추가)
 * 구현 기능: 엔드 노드(주소 115). 게이트웨이(116)에서 온 명령에 따라
 *            "DHT" → DHT22 온습도를 읽어 게이트웨이로 회신 / "LED ON"·"LED OFF" → 온보드 LED 켜기·끄기
 * 장/주차  : 14장 LoRa / 13주 (교재 전용, 강의 PDF에는 없음)
 * 출처     : 교재 p.431~435 (실험 14-3, ESP8266_RYLR_Tx_biDirectionComm),
 *            original_code/CH14/CH14-05_TxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1  (짝: CH14_06_LoRa_BiDir_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 1(VCC)-3V3, 2(DATA)-D7(GPIO13), 4-GND / 온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (이 보드에서는 입력하지 않음)
 * 입력 예시: (게이트웨이 모니터에서) DHT  /  LED ON  /  LED OFF
 * 예상 출력: 수신 데이터 스트링 : +RCV=116,3,DHT,-50,40
 *            Rx Data (Payload) : DHT
 *            AT+SEND=116,38,<Temperature: 24.70 / Humidity: 31.50>
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 내 주소(115), 회신 주소(116), DHT 핀, 명령 문자열
 * 원본 대비: rxData 추출 직후 rxData.trim() 한 줄 추가 — 게이트웨이 모니터가 "Both NL & CR"이라
 *            "LED ON\r"처럼 '\r'이 붙어 와도 비교가 성공하도록 함 (원본은 "새 줄"에서만 동작).
 *            그 외 로직·문자열·주소는 원본 그대로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입
#include "DHT.h" // DHT 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); //SoftwareSerial 객체 생성

// ===== [시험 수정 구간] =====
const int DHTPin=13;  // D7 DHT 센서에 연결된 핀 번호 변수 정의
#define DHTType DHT22  // DHT 타입 결정 DHT22
// ===== [수정 구간 끝] =====
DHT dht(DHTPin, DHTType); // DHT 객체 생성

#define DEBUG true // LoRa 응답 디버깅 용도
String rcvString=""; // LoRa 모듈로 부터 수신된 문자열을 저장하는 변수 선언

// 초기화: LoRa 설정(주소 115), DHT22, 온보드 LED
void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); // LoRa 모듈과 통신속도를 초기값(115200)으로 설정
  // ===== [시험 수정 구간: LoRa 설정] =====
  sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
  sendData("AT+RESET\r\n",300,DEBUG); // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
  sendData("AT+BAND=920900000\r\n",300,DEBUG); // RF 주파수를 920.9MHz로 설정
  sendData("AT+ADDRESS=115\r\n",300,DEBUG); // 모듈 주소 설정 (115)
  sendData("AT+NETWORKID=6\r\n",300,DEBUG); // 네트워크 ID 설정
  // ===== [수정 구간 끝] =====
  Serial.println("LoRa Ready !!");

  pinMode(DHTPin, INPUT); // DHT 센서가 연결된 핀을 입력으로 설정
  Serial.println("DHT22 test!");
  dht.begin(); //DHT 센서 초기화

  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // 온보드 LED 끄기(부논리)
}

// AT 명령을 보내고 timeout(ms) 동안 응답을 모아 반환 (debug면 모니터에 출력)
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

// 반복: +RCV 수신 → 명령(DHT / LED ON / LED OFF) 처리
void loop() {
  if(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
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
      rxData.trim(); // [추가] 앞뒤 공백·'\r' 제거 → "Both NL & CR"로 보내도 비교 성공
      Serial.println("Rx Data (Payload) : "+rxData); //문자열 출력
      Serial.println("----------------------------");

      // ===== [시험 수정 구간: 명령 처리] =====
      if (rxData == "DHT") {
        float humid = dht.readHumidity(); // 습도 읽기
        float temp = dht.readTemperature(); // 온도 읽기

        // 읽은 값이 NaN(Not a Number)인지 확인
        if (isnan(humid) || isnan(temp)) {
          Serial.println("DHT 센서 읽기 실패 !");
          return;
        }

        String tempHumidString="<Temperature: "+(String) temp+" / "
+"Humidity: "+(String) humid+">";   // 콤마를 쓰지 않은 형식(수신측 콤마 파싱 때문)
       // 게이트웨이(주소 116)로 데이터 전송
       Serial2.print("AT+SEND=116,"+(String)tempHumidString.length()
+","+tempHumidString+"\r\n");
        delay(500);  // 전송완료를 위해 대기
       Serial.println("AT+SEND=116,"+(String)tempHumidString.length()
+","+tempHumidString+"\r\n");
      }
      else if (rxData == "LED ON") {
        digitalWrite(LED_BUILTIN, LOW); // 온보드 LED 켜기
      }
      else if (rxData == "LED OFF") {
        digitalWrite(LED_BUILTIN, HIGH); // 온보드 LED 끄기
      }
      // ===== [수정 구간 끝] =====
    }
  }
}
