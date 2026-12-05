/*
 * ==================================================================
 * 코드명   : CH07_06_RGB_RandomColor
 * 분류     : [수업] [7주차 추가] RGB LED 제어_랜덤함수와 PWM이용 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 0.5초마다 random(256)으로 R,G,B 값(0~255)을 만들어 RGB LED에 PWM 출력 (8비트 범위)
 * 장/주차  : 7장 아날로그 출력(PWM) / 7주 추가자료
 * 출처     : [7주차 추가]RGB LED 제어_랜덤함수와 PWM이용.pdf p.1~2 (<추가 1>), 교재에는 없음
 *            original_code/CH07/CH07-06_RGB_RandomColor_lec.txt
 * 준비 부품: NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220옴 저항 3
 * 라이브러리: 없음
 * 핀 연결  : R-220옴-D1(GPIO5), G-220옴-D2(GPIO4), B-220옴-D3(GPIO0), COM(긴 다리)-GND
 *            (애노드 공통형이면 COM-3V, 값 반전 255-값 필요)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: ======================
 *            RGB : 123 45 210
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 주기
 * 원본 대비: 로직 변경 없음. 주기 500 을 상수 INTERVAL 로 분리(값 동일). lastTime 초기값 0 명시
 *            analogWriteRange(255) — 이 스케치는 0~255 (LED 실습 0~1023 과 혼동 주의)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
const unsigned long INTERVAL = 500; // 색 변경 주기(ms)
// ===== [수정 구간 끝] =====

int rValue, gValue, bValue;

unsigned long lastTime = 0; //millis() 함수가 리턴한 이전 시간을 저장하는 변수

// PWM 범위, 핀, 난수 초기화
void setup() {

  analogWriteRange(255); //또는 ,analogWriteResolution(8) 8비트 해상도

  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED 끄기)

  Serial.begin(115200); // 시리얼 개방, 통신속도 설정

  randomSeed(analogRead(A0)); // 떠 있는 A0 잡음으로 난수 초기화
}

// 0.5초마다 랜덤 색 출력
void loop() {

  if(millis()-lastTime>INTERVAL) { //millis()함수가 리턴한 시간과 이전시간의 차가 0.5초이상이면
    lastTime=millis();  // 현재시간을 이전시간에 저장

    Serial.println("\n======================");

    rValue = random(256); //0~255
    Serial.print("RGB : "+(String)rValue);
    analogWrite(rLedPin, rValue);

    gValue = random(256); //0~255
    Serial.print(" "+(String)gValue);
    analogWrite(gLedPin, gValue);

    bValue = random(256); //0~255
    Serial.println(" "+(String)bValue);
    analogWrite(bLedPin, bValue);
  }
}
