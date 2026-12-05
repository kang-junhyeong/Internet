/*
 * ==================================================================
 * 코드명   : CH05_02_Touch_RGB
 * 분류     : [수업] 강의 5주 [실습 1] / 교재 실험 5-2 기반
 * 구현 기능: 터치할 때마다(HIGH→LOW, 하강 에지) RGB LED를 끄기→빨강→초록→파랑→끄기… 순으로 변경
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 강의 [5주] 디지털입력 p.28~30, 교재 p.151~153 (실험 5-2, ESP8266_RGBLED_TouchSensor)
 *            original_code/CH05/CH05-02_Touch_RGB_lec.txt, CH05-02_Touch_RGB_book.txt
 * 준비 부품: NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치 S - D4(GPIO2), V - 3V3, G(그림 표기 R) - GND
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 * 시리얼   : 사용 안 함 (원문)
 * 입력 예시: 터치센서 터치
 * 예상 출력: LED 색 변화만 (시리얼 출력 없음)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 색 개수(COLOR_COUNT)
 * 원본 대비: 강의·교재 로직 동일(주석 오타 "파랑강색" 등만 다름) → 하나로 통합. 로직 변경 없음.
 *            "touchInputNum == 4"의 4를 COLOR_COUNT 상수로 뺌(값 동일). 디바운스 없음(원문).
 *            터치센서는 터치 없음=HIGH, 터치=LOW (액티브 LOW). TTP223 등 액티브 HIGH 모듈이면 에지 조건 반대로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin=2; // D4 터치센서에 연결된 핀 번호 변수 정의
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
const int COLOR_COUNT = 4; // 색 단계 수(0~3), 원문 4
// ===== [수정 구간 끝] =====

boolean lastTouch=LOW; //이전 터치스위치 상태
boolean currentTouch=LOW; //현재 터치스위치 상태
int touchInputNum=0; //터치센서 입력 횟수를 저장하는 변수 선언

// 입력/출력 핀 설정, RGB 끄기
void setup() {
  pinMode(touchSensorPin, INPUT); // 터치센서를 입력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED 끄기)
}

// 하강 에지(터치 순간)마다 색 번호 증가
void loop() {

  currentTouch=digitalRead(touchSensorPin); //현재 터치스위치 상태 읽음

  if(lastTouch==HIGH && currentTouch==LOW) { //터치스위치가 눌러졌음
    touchInputNum++; // 터치입력 증가
    if(touchInputNum == COLOR_COUNT) touchInputNum=0; // 터치입력이 4의 배수이면 초기화
  }
  RGBLED_Display(touchInputNum); //RGB LED에 색 출력(0:끄기, 1:빨간색, 2:초록색, 3:파란색)

  lastTouch=currentTouch; //이전 터치스위치 상태를 현재 터치스위치 상태로 변경
}

// 번호에 맞는 색 출력 (0:꺼짐, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num){

  switch (Num) {
   case 0 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
     break;
   case 1 :
       digitalWrite(rLedPin, HIGH);  //rLED 켜기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
     break;
   case 2 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, HIGH);  //gLED 켜기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
     break;
   case 3 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, HIGH);  //bLED 켜기
     break;
  }
}
