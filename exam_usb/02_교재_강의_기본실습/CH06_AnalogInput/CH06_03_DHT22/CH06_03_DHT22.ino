/*
 * ==================================================================
 * 코드명   : CH06_03_DHT22
 * 분류     : [수업] 교재 실험 6-2 기반 + 강의 6주 p.30 DHT 사용법 조각 (핀 번호 오류 수정)
 * 구현 기능: 2초마다 DHT22 온도·습도를 읽어 시리얼 출력 (읽기 실패 시 메시지)
 * 장/주차  : 6장 아날로그 입력(온습도 센서) / 6주
 * 출처     : 교재 p.176~177 (실험 6-2, 스케치명 ESP8266_DHT22), 강의 [6주] p.28~30 [추가 내용]
 *            original_code/CH06/CH06-03_DHT22_book.txt, CH06-03_DHTsnippet_lec.txt
 * 준비 부품: NodeMCU 1, DHT22(AM2302) 1  (센서 단품이면 10k옴 풀업 저항: DATA-3V)
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1(전원)-3V, 2(DATA)-D7(GPIO13), 3-NC, 4(GND)-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: DHT22 test!
 *            Humidity: 45.20 %  Temperature: 24.80 *C
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin, DHTType(DHT11 이면 DHT11), 주기
 * 원본 대비: 교재본 기준, 로직 변경 없음.
 *            - 강의 조각의 DHTPin=21 은 ESP8266에 없는 GPIO(ESP32 자료 잔재) → 교재대로 13(D7) 사용
 *            - 주기 2000 을 상수 INTERVAL 로 분리(값 동일)
 *            - 이상값(예: 140.7C)이 나오면 _EXTRA_자체제작/CH06_X03_DHT22_Diagnostic 실행
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin=13; // D7 DHT 센서에 연결된 핀 번호 변수 정의 (강의 조각의 21은 오류)
#define DHTType DHT22   // DHT 타입 결정 DHT22  (DHT11 센서면 DHT11 로 변경)
const unsigned long INTERVAL = 2000; // 읽기 주기(ms) — DHT22는 2초 이상 권장
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성
unsigned long lastTime=0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수

// 센서·시리얼 초기화
void setup() {
  pinMode(DHTPin, INPUT); // DHT 센서가 연결된 핀을 입력 설정
  Serial.begin(115200); // 통신속도 설정
  Serial.println("DHT22 test!");

  dht.begin(); //DHT 센서 초기화
}

// 2초마다 온습도 읽고 출력
void loop() {
  if(millis()-lastTime >=INTERVAL) { //2초가 지났는지 확인
   lastTime=millis(); // 현재시간을 이전시간에 저장

   float h = dht.readHumidity(); // 습도 읽기
   float t = dht.readTemperature(); // 온도 읽기 (섭씨)
   // 읽은 값이 NaN(Not a Number)인지 확인
   if (isnan(h) || isnan(t)) {
     Serial.println("DHT 센서 읽기 실패 !");
     return;
   }

   Serial.print("Humidity: "+(String)h+" %"+"  "); // 습도 출력
   Serial.println("Temperature: "+(String)t+" *C "); // 온도 출력
  }
}
