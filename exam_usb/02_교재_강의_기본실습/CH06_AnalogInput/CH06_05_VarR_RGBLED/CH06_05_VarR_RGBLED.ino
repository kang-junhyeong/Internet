/*
 * ==================================================================
 * 코드명   : CH06_05_VarR_RGBLED
 * 분류     : [수업] 교재 실험 6-5 기반 (출력 문자열 오타만 수정)
 * 구현 기능: 0.5초마다 가변저항 ADC 값 구간에 따라 RGB LED 색 표시
 *            0~204 꺼짐 / 205~409 빨강 / 410~614 초록 / 615~819 파랑 / 820~1023 백색
 * 장/주차  : 6장 아날로그 입력 / 6주
 * 출처     : 교재 p.181~183 (실험 6-5, 원문 스케치명 VarR_Read_RGBLcd = RGBLed 오기)
 *            original_code/CH06/CH06-05_VarR_RGBLED_book.txt
 * 준비 부품: NodeMCU 1, 10k옴 가변저항 1, 캐소드 공통형 3색 RGB LED 1, 220옴 저항 3
 * 라이브러리: 없음
 * 핀 연결  : 가변저항 Vcc-3V, 와이퍼-A0, GND-GND
 *            RGB LED R-220옴-D1(GPIO5), G-220옴-D2(GPIO4), B-220옴-D3(GPIO0), COM(긴 다리)-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: 512==>초록색 LED ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 / loop() 안 구간 경계값
 * 원본 대비: - 출력 문자열 "초녹색 LED ON" → "초록색 LED ON" (오타)
 *            - 그 외 로직 변경 없음. (부품표 "220K옴"은 오기, 220옴이 맞음)
 *            주의: D3(GPIO0)은 부팅 모드 핀 — 부팅 실패 시 B를 다른 핀으로 옮길 것
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int varR=0; // 가변저항과 연결된 핀 번호 변수 정의 (A0)
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
// ===== [수정 구간 끝] =====

int colorSelect=0; // 색 값을 저장하는 변수 선언

// 핀·시리얼 초기화
void setup() {
  pinMode(rLedPin, OUTPUT); // rLED를 출력 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력 (rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력 (gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력 (bLED 끄기)
  Serial.begin(115200); // 시리얼 개방, 통신속도 설정
}

// ADC 값 구간 판단 후 색 출력
void loop() {
  int getVarR=analogRead(varR); //아날로그 입력 핀에서 AD값 읽음
  Serial.print((String)getVarR+"==>");

  if (getVarR <= 204) colorSelect = 0;
  else if (getVarR <= 409) colorSelect = 1;
  else if (getVarR <= 614) colorSelect = 2;
  else if (getVarR <= 819) colorSelect = 3;
  else if (getVarR <= 1023) colorSelect = 4;
  RGBLED_Display(colorSelect); //RGB LED색 출력
                               //(0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
  delay(500); // 500ms 지연
}

// 번호에 따라 RGB LED 색 출력 (0:꺼짐 1:빨강 2:초록 3:파랑 4:백색)
void RGBLED_Display(int Num) {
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
       Serial.println("빨강색 LED ON");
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
       Serial.println("파랑색 LED ON");
       break;
    case 4 :
       digitalWrite(rLedPin, HIGH);  //rLED 켜기
       digitalWrite(gLedPin, HIGH);  //gLED 켜기
       digitalWrite(bLedPin, HIGH);  //bLED 켜기
       Serial.println("백색 LED ON");
       break;
  }
}
