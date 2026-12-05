/*
 * ==================================================================
 * 코드명   : CH06_04_DHT22_SerialMonitor
 * 분류     : [수업] 교재 실험 6-3 기반 (줄바꿈 문자 무시 1줄 추가)
 * 구현 기능: 시리얼 입력 1/2/3 → DHT22 온도 / 습도 / 온도+습도 출력
 * 장/주차  : 6장 아날로그 입력(온습도 센서) / 6주
 * 출처     : 교재 p.178~179 (실험 6-3, 스케치명 ESP8266_DHT22_SerialMonitor)
 *            original_code/CH06/CH06-04_DHT22_SerialMonitor_book.txt
 * 준비 부품: NodeMCU 1, DHT22(AM2302) 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1(전원)-3V, 2(DATA)-D7(GPIO13), 3-NC, 4(GND)-GND
 * 시리얼   : 115200 bps, 줄 끝 "line ending 없음"(교재 지정). 새 줄/CR 설정이어도 동작하도록 보완함
 * 입력 예시: 1   /   2   /   3
 * 예상 출력: --------------------------------------
 *            Temperature: 24.80 *C
 *            --------------------------------------
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin, DHTType / [시험 수정 구간: 명령 처리] → case
 * 원본 대비: - 수신 문자가 '\r' 또는 '\n' 이면 무시하는 if 1줄 추가
 *              (원본은 "Both NL & CR" 설정 시 구분선만 반복 출력되는 문제)
 *            - #define 줄 주석의 이중 "// //" 오식 정리. 그 외 로직 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin=13; // D7 DHT 센서에 연결된 핀 번호 변수 정의
#define DHTType DHT22   // DHT 타입 결정 DHT22
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성
char choice; // 수행하고자하는 기능 입력 값(1~3)
boolean readDone=false; // 수신버퍼에서 읽고 한번만 출력

// 센서 초기화 및 메뉴 출력
void setup() {
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  Serial.println("DHT22 test!");

  dht.begin(); //DHT 센서 초기화
  Serial.println("================================================");
  Serial.println("1. 현재 온도"); // 문자열 출력
  Serial.println("2. 현재 습도"); // 문자열 출력
  Serial.println("3. 현재 온도 및 습도"); // 문자열 출력
  Serial.println(""); // 문자열 출력
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)"); // 문자열 출력
  Serial.println("================================================");
}

// 1바이트 명령을 받아 선택한 값 출력
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read(); //수신버퍼에서 1바이트 읽어오기
    readDone=true;
    if (choice=='\r' || choice=='\n') readDone=false; // [추가] 줄바꿈 문자는 무시
  }

  if (readDone) {
    float h = dht.readHumidity(); // 습도 읽기
    float t = dht.readTemperature(); // 온도 읽기

    // 읽은 값이 NaN(Not a Number)인지 확인
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 읽기 실패 !");
      return;  // (원본 그대로: readDone 이 true 로 남아 다음 loop 에서 재시도)
    }
    Serial.println("--------------------------------------");
    // ===== [시험 수정 구간: 명령 처리] =====
    switch(choice) {
      case '1' : Serial.println("Temperature: "+(String)t+" *C "); break;
      case '2' : Serial.println("Humidity: "+(String)h+" %"); break;
      case '3' : Serial.println("Temperature: "+(String)t+" *C ");
                 Serial.println("Humidity: "+(String)h+" %");
                 break;
    }
    // ===== [수정 구간 끝] =====
    Serial.println("--------------------------------------");
    readDone=false;
  }
}
