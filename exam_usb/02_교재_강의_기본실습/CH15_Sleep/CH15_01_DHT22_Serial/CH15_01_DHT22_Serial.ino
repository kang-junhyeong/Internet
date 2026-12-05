/*
 * ==================================================================
 * 코드명   : CH15_01_DHT22_Serial
 * 분류     : [수업] 강의 14주 DHT22 기본 실습 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 2초마다 DHT22 온도·습도를 읽어 시리얼 모니터에 출력 (수면모드 실습의 기본 틀)
 * 장/주차  : 15장 수면모드 / 14주 (강의 전용, 교재 없음)
 * 출처     : 강의 p.17~20, original_code/CH15/CH15-01_DHT22_Serial_lec.txt
 * 준비 부품: NodeMCU 1, DHT22 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1(VCC)-3V3, 2(DATA)-D6(GPIO12), 3-NC, 4-GND   (강의 회로)
 *            ※ LoRa와 함께 쓰면 D6은 LoRa RxPin과 충돌 → DHTPin=13(D7, 교재·표준 핀)으로 바꿀 것
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음
 * 예상 출력: Humidity: 47.10 %
 *            Temperature: 29.10 *C
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin, 주기
 * 원본 대비: 수정 없음 (강의판 그대로)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin=12; // D6 DHT 센서에 연결된 핀 번호 변수 정의  (교재/LoRa 결합 시 13 = D7)
// ===== [수정 구간 끝] =====

// DHT 타입 결정
#define DHTType DHT22   // DHT 22  (AM2302)

DHT dht(DHTPin, DHTType); // DHT 인스턴스 생성

unsigned long lastTime=0; // millis()함수가 리턴한 이전 시간을 저장하는 변수

// 초기화: DHT22 준비
void setup() {
  pinMode(DHTPin, INPUT); // DHT 센서를 입력으로 설정
  Serial.begin(115200); // 통신속도 설정
  dht.begin(); //DHT 센서 초기화
}

// 반복: 2초마다 온습도 출력
void loop() {

  if(millis()-lastTime >=2000) { // millis() 함수가 리턴한 시간과 이전시간의 차가 2초 이상이면
    lastTime=millis(); // 현재시간을 이전시간에 저장

    float h = dht.readHumidity(); // 습도 읽기
    float t = dht.readTemperature(); // 온도 읽기

    // 온도 값이나 습도 값을 읽을 수 있는지 체크
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 값을 읽는데 실패 !");
      return;
    }

    Serial.println("Humidity: "+(String)h+" %");
    Serial.println("Temperature: "+(String)t+" *C ");

  }
}
