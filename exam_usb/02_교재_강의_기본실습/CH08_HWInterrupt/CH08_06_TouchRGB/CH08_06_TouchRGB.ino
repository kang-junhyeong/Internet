/*
 * ==================================================================
 * 코드명   : CH08_06_TouchRGB
 * 분류     : [수업] 교재 [실험 8-4] p.223~225 (교재 전용, 원문 그대로 + 표시만 추가)
 * 구현 기능: 터치스위치를 터치할 때마다(FALLING) 끄기→빨강→초록→파랑→끄기… 순서로 RGB LED 순차 점등
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 교재 p.223~225, original_code/CH08/CH08-06_TouchRGB_book.txt
 * 준비 부품: NodeMCU 1, 터치스위치 IM120710023 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V, G(그림 표기 "R")-GND
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM(캐소드)-GND
 * 시리얼   : 사용 안 함 (원문에 Serial.begin 없음)
 * 입력 예시: (터치스위치를 한 번씩 터치)
 * 예상 출력: LED 색 변화 끄기 → 빨강 → 초록 → 파랑 → 끄기 …
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 인터럽트 모드
 * 원본 대비: ★원문 그대로는 컴파일 에러 "'touchOccur' was not declared in this scope" (실제 확인).
 *            IRAM_ATTR가 붙은 함수는 Arduino 자동 프로토타입이 만들어지지 않아서, ISR이 setup()보다
 *            뒤에 있으면 에러 → setup() 앞에 함수 선언 "void IRAM_ATTR touchOccur(void);" 한 줄 추가.
 *            (시험장 팁: ISR 함수를 setup() 위로 옮겨도 해결됨) 그 외 수정 없음.
 *            ※디바운스 없음 → 한 번 터치에 2칸 이상 넘어갈 수 있음(디바운스 예는 _EXTRA_자체제작/CH08_X01, CH08_X04 참고)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin=2; // D4 터치센서에 연결된 핀 번호 변수 정의
const int rLedPin= 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin= 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin= 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
// ===== [수정 구간 끝] =====

volatile int touchInputNum=0; //터치센서 입력 횟수를 저장하는 변수 선언

void IRAM_ATTR touchOccur(void); // [추가] ISR 함수 선언 (IRAM_ATTR 함수는 자동 프로토타입이 안 됨)

void setup() {
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력 (rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력 (gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력 (bLED 끄기)

  pinMode(touchSensorPin, INPUT); // 터치센서를 입력으로 설정
  // D4 핀 사용, ISR 지정, 하강에지에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);
}

// 인터럽트 서비스 루틴: 터치 횟수 증가 (0~3 순환)
void IRAM_ATTR touchOccur(void) { // 인터럽트 서비스 루틴
  touchInputNum++; // 회수 증가
  if(touchInputNum == 4) touchInputNum=0; // 터치 입력이 4의 배수이면 초기화
}

// 번호에 따라 RGB LED 색 출력 (0:끄기, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num) {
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

void loop() {

  RGBLED_Display(touchInputNum); //RGB LED 색 출력
                                 //(0:끄기, 1:빨간색, 2:초록색, 3:파란색)
}
