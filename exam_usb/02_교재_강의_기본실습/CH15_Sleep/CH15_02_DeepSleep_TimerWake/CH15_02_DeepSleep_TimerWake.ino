/*
 * ==================================================================
 * 코드명   : CH15_02_DeepSleep_TimerWake
 * 분류     : [수업] 강의 [실습 1] / 교재 실험 15-1 기반 (최소 수정: readingNum == 5 → >= 5)
 * 구현 기능: 2초마다 DHT22 온습도를 읽어 출력, 5번 읽은 뒤 30초 깊은 수면(ESP.deepSleep(30000000)).
 *            30초 뒤 D0(GPIO16)가 LOW를 내보내 RST → 보드 재시작(setup부터) → 반복
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 강의 p.33~36 / 교재 p.456~458 (ESP8266_DeepSleep_TimerWake),
 *            original_code/CH15/CH15-02_DeepSleepTimerWake_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, DHT22 1, 점퍼선 1 (D0-RST)
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1(VCC)-3V3, 2(DATA)-D7(GPIO13), 4-GND  (교재 그림 15.4. 강의는 D6=12)
 *            ★ 업로드 "후에" D0(GPIO16) ↔ RST 연결 (연결한 채 업로드하면 실패할 수 있음)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음
 * 예상 출력: Number of Reading : 1 / Humidity: 48.10 % / Temperature: 28.50 *C ... Number of Reading : 5
 *            30초 동안 수면모드로 들어 갑니다.  → (30초 후) 깨진 문자 한 줄(부팅 메시지 74880bps) → Number of Reading : 1
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin, sTime(µs), 읽는 횟수
 * 원본 대비: if(readingNum == 5) → if(readingNum >= 5). 원본은 readingNum++ 를 읽기 전에 하고
 *            DHT 실패 시 return 하므로 5번째 읽기가 실패하면 6이 되어 영영 잠들지 않음.
 *            DHTPin 은 교재판 13(D7) — 표준 핀이고 LoRa(D6)와 겹치지 않음. 강의판은 12(D6).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin=13;  // D7 DHT 센서에 연결된 핀 번호 변수 정의 (강의판 12 = D6)
const unsigned long sTime = 30000000; // 30초 (단위 µs)
// ===== [수정 구간 끝] =====
#define DHTType DHT22   // DHT 타입 결정 DHT 22
DHT dht(DHTPin, DHTType); // DHT 객체 생성

unsigned long lastTime=0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
int readingNum=0; // 센서 값을 읽은 횟수를 저장하는 변수 (깨어나면 setup부터 다시 → 0으로 초기화)

// 초기화: DHT22 준비 (깊은 수면에서 깨어날 때마다 다시 실행됨)
void setup() {
  pinMode(DHTPin, INPUT); // DHT 센서를 입력으로 설정
  Serial.begin(115200); // 통신속도 설정
  dht.begin(); //DHT 센서 초기화
}

// 반복: 2초마다 읽기, 5회 후 30초 깊은 수면
void loop() {
  if(millis()-lastTime >= 2000) { //  2초가 지났는지 확인
    lastTime=millis(); // 현재시간을 이전시간에 저장
    readingNum++; // 읽은 횟수를 증가
    Serial.println("\nNumber of Reading : "+String(readingNum));

    float h = dht.readHumidity(); // 습도 읽기
    float t = dht.readTemperature(); // 온도 읽기
    // 온도 값이나 습도 값을 읽을 수 있는지 체크
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 값을 읽는데 실패 !");
      return;
    }
    Serial.println("Humidity: "+(String)h+" %");
    Serial.println("Temperature: "+(String)t+" *C ");

    // ===== [시험 수정 구간: 읽는 횟수] =====
    if(readingNum >= 5) {   // [수정] 원본 == 5 → >= 5 (5번째 읽기 실패 시에도 잠들도록)
      Serial.println();
      Serial.println("30초 동안 수면모드로 들어 갑니다.");
      Serial.println();
      ESP.deepSleep(sTime); // 30초 동안 절전모드 진입
    }
    // ===== [수정 구간 끝] =====
  }
}
