/*
 * ==================================================================
 * 코드명   : CH10_02_BH1750Serial
 * 분류     : [수업] 강의 [실습 1] / 교재 실험 10-2 기반 (원문 오류 수정)
 * 구현 기능: BH1750FVI 조도값을 Wire로 직접 읽어 (상위*256+하위)/1.2 lux 를 시리얼 모니터/플로터에 출력
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 강의 [11주] I2C통신 p.27~30 [실습 1], 교재 p.279~280 (실험 10-2)
 *            original_code/CH10/CH10-02_BH1750Serial_lec.txt, CH10-02_BH1750Serial_book.txt
 * 준비 부품: NodeMCU 1, BH1750FVI 1
 * 라이브러리: Wire(코어 내장)  ※ BH1750 라이브러리 사용 안 함(교수님 방식: Wire 직접)
 * 핀 연결  : BH1750 VCC-3V, GND-GND, ADD-GND(0x23), SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps (툴 → 시리얼 플로터로도 확인 가능)
 * 입력 예시: (없음)
 * 예상 출력: 295.83  (손으로 가리면 값이 작아짐)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주기(INTERVAL), 센서 주소(ADD=VCC 이면 0x5C)
 * 원본 대비: 교재판 voidsetup()/voidloop()/floatlux 공백 누락 수정 → void setup()/void loop()/float lux.
 *            주기: 요구사항 "5초마다" 와 교재 5000 채택 (강의 코드는 2000 = 2초 → 강의대로 하려면 INTERVAL=2000).
 *            그 외 로직(write(0x10) → requestFrom(0x23,2) → read×2 → /1.2) 원문 그대로.
 *            ※ 센서 미연결 시 while(Wire.available()<2) 에서 무한대기(WDT 리셋) 가능 — 원본 동작 유지.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h> //I2C 라이브러리 삽입

// ===== [시험 수정 구간] =====
const unsigned long INTERVAL = 5000; // 측정 주기(ms) — 교재 5000(5초), 강의 2000(2초)
byte lightSensorAddress = 0x23;      // 7비트 조도센서 주소(ADD=GND → 0x23, ADD=VCC → 0x5C)
byte lightSensorCmd = 0x10;          // continuously H-resolution mode 지정 (1 lx 해상도)
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;   // millis() 함수가 리턴한 이전 시간을 저장하는 변수
byte numReadByte;             // 조도센서로부터 읽을 바이트 수를 저장하는 변수 선언
byte firstByte, secondByte;   // 조도센서로부터 읽을 2바이트를 저장할 변수 선언

// 시리얼과 I2C 시작
void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Wire.begin();         // I2C 객체 시작
}

// INTERVAL 마다 조도값을 읽어 출력
void loop() {
  if (millis() - lastTime > INTERVAL) { // 5초가 지났는지 확인
    lastTime = millis();                // 현재시간을 이전시간에 저장

    //조도센서 주소 0x23에 0(쓰기)을 붙인 값을 슬레이브에 전달
    Wire.beginTransmission(lightSensorAddress);
    Wire.write(lightSensorCmd); //"continuously H-resolution mode" 커맨드 전달
    Wire.endTransmission();     //write() 함수에 의해 버퍼에 저장된 바이트를 전송

    numReadByte = 2;            // 슬레이브 장치로부터 읽을 바이트 수 설정
    //마스터가 슬레이브에 바이트수 만큼의 데이터 요청
    Wire.requestFrom(lightSensorAddress, numReadByte);
    while (Wire.available() < 2) ; //2바이트 수신대기

    firstByte = Wire.read();  // 첫 번째 바이트(상위 8비트)를 읽음
    secondByte = Wire.read(); // 두 번째 바이트(하위 8비트)를 읽음
    float lux = (firstByte * 256 + secondByte) / 1.2; // 조도 값 계산
    Serial.println(lux); // 시리얼 모니터에 조도 값 출력 (소수 2자리)
  }
}
