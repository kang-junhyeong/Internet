/*
 * ==================================================================
 * 코드명   : CH04_04_RGBSequence
 * 분류     : [수업] 강의 4주 Part2 [실습 1] / 교재 실험 4-4 기반
 * 구현 기능: 캐소드 공통형 RGB LED를 1초마다 끄기→빨강→초록→파랑→백색 순으로 반복 표시
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 강의 [4주] 디지털출력 p.29~34, 교재 p.121~123 (실험 4-4, ESP8266_RGBLED_Ctrl)
 *            original_code/CH04/CH04-04_RGBSequence_book.txt, CH04-04_RGBSequence_lec.txt
 * 준비 부품: NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 저항 3
 * 라이브러리: 없음
 * 핀 연결  : R - 220Ω - D1(GPIO5) / G - 220Ω - D2(GPIO4) / B - 220Ω - D3(GPIO0) / COM(가장 긴 다리) - GND
 *            (애노드 공통형이면 COM-3V3, HIGH/LOW 전부 반대)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: LED 끄기 / 빨간색 LED ON / 초록색 LED ON / 파란색 LED ON / 백색 LED ON  (1초 간격 반복)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → RGB 핀, 간격
 * 원본 대비: 교재판 기준(문자열 "빨간색/초록색/파란색"). 강의판은 문자열 "빨강색/초녹색(오타)/파랑색"과
 *            RGBLED_Display() 위치(loop 뒤)만 다름 → 로직 동일. delay(1000)을 STEP_DELAY 상수로 뺌.
 *            주의: D3(GPIO0)은 부팅 모드 핀. 업로드/부팅 실패 시 B 배선을 잠시 빼고 다시 시도.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
const unsigned long STEP_DELAY = 1000; // 색 바뀌는 간격(ms), 원본 delay(1000)
// ===== [수정 구간 끝] =====

// 번호에 맞는 색을 RGB LED에 출력 (0:꺼짐, 1:빨강, 2:초록, 3:파랑, 4:백색)
void RGBLED_Display(int Num){
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("LED 끄기");
    break;
    case 1 :
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("빨간색 LED ON");
    break;
    case 2 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("초록색 LED ON");
    break;
    case 3 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("파란색 LED ON");
    break;
    case 4 :
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("백색 LED ON");
    break;
  }
}

// RGB 핀 출력 설정, 모두 끄기, 시리얼 초기화
void setup() {
  pinMode(rLedPin, OUTPUT); // rLED를 출력 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력 설정
  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED 끄기)
  Serial.begin(115200); // 통신속도 설정
}

// 0~4번 색을 1초 간격으로 차례대로 표시
void loop() {
  for(int i=0;i<5;i++) { //for 문을 이용하여 3색 LED 순차 제어
    RGBLED_Display(i); //RGB LED색 출력(0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
    delay(STEP_DELAY); //1000ms=1초 지연
  }
}
