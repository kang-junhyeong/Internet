/*
 * ==================================================================
 * 코드명   : CH15_03_DeepSleep_ExternalWake
 * 분류     : [수업] 강의 [실습 2] / 교재 실험 15-2 기반 (원문 그대로, DHT 핀만 교재판 D7)
 * 구현 기능: 깨어나면 DHT22 온습도를 한 번 읽어 출력 → 무기한 깊은 수면 ESP.deepSleep(0).
 *            RST 에 연결한 터치스위치를 터치했다 떼면(상승 에지) 재시작 → 다시 1회 측정 → 수면 반복
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 강의 p.37~39 / 교재 p.458~460 (ESP8266_DeepSleep_TouchExternalWake),
 *            original_code/CH15/CH15-03_DeepSleepExternalWake_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, DHT22 1, 터치스위치(IM120710023) 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : 터치스위치 S-RST, V-3V3, R-GND (D0-RST 연결 안 함)
 *            DHT22 1(VCC)-3V3, 2(DATA)-D7(GPIO13), 4-GND  (교재 그림 15.6. 강의는 D6=12)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 터치스위치 터치 후 떼기 (또는 보드 RST 버튼)
 * 예상 출력: --------------------
 *            Humidity: 45.30 % / Temperature: 28.60 *C
 *            RST 핀이 LOW일 때까지 무기한 수면모드로 들어 갑니다.
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin
 * 원본 대비: 로직 수정 없음. DHTPin 은 교재판 13(D7). 첫 읽기가 NaN이면 return 후 loop가 재시도하므로
 *            원본대로 둠(안정화가 필요하면 setup 끝에 delay(2000) 추가 — 원문에는 없음).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin=13;  // D7 DHT 센서에 연결된 핀 번호 변수 정의 (강의판 12 = D6)
// ===== [수정 구간 끝] =====
#define DHTType DHT22   // DHT 타입 결정 DHT 22
DHT dht(DHTPin, DHTType); // DHT 객체 생성

// 초기화: DHT22 준비 (깨어날 때마다 다시 실행됨)
void setup() {
  pinMode(DHTPin, INPUT); // DHT 센서를 입력으로 설정
  Serial.begin(115200); // 통신속도 설정
  dht.begin(); //DHT 센서 초기화
}

// 반복: 1회 측정 후 무기한 수면 (실패하면 다시 시도)
void loop() {
  // 온습도 값 읽기
  float h = dht.readHumidity(); // 습도 읽기
  float t = dht.readTemperature(); // 온도 읽기
  // 온도 값이나 습도 값을 읽을 수 있는지 체크
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 값을 읽는데 실패 !");
    return;
  }
  Serial.println("--------------------");
  Serial.println("Humidity: "+(String)h+" %");
  Serial.println("Temperature: "+(String)t+" *C ");
  Serial.println();

  Serial.println("RST 핀이 LOW일 때까지 무기한 수면모드로 들어 갑니다.");
  ESP.deepSleep(0);  // 무기한 수면모드 진입
}
