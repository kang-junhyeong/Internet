/*
 * ==================================================================
 * 코드명   : CH04_05_SerialRGBCtrl
 * 분류     : [수업] 교재 실험 4-5 기반 (교재 전용, 강의에는 없음)
 * 구현 기능: 시리얼 모니터 숫자 0~4로 RGB LED 색 선택 (0:끄기 1:빨강 2:초록 3:파랑 4:백색)
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 교재 p.123~125 (실험 4-5, ESP8266_SerialMonitor_RGBLED_Ctrl)
 *            original_code/CH04/CH04-05_SerialRGBCtrl_book.txt
 * 준비 부품: NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 저항 3
 * 라이브러리: 없음
 * 핀 연결  : R - 220Ω - D1(GPIO5) / G - 220Ω - D2(GPIO4) / B - 220Ω - D3(GPIO0) / COM - GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 필수
 * 입력 예시: 0  /  1  /  2  /  3  /  4
 * 예상 출력:  입력 명령 :1
 *            빨간색 LED ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → RGB 핀
 * 원본 대비: 원문 로직 그대로. StringPayload.trim() 한 줄 추가('\r' 제거).
 *            주의(원문 동작): 숫자가 아닌 문자("a")는 toInt()가 0 → LED 꺼짐. 5~9 등은 변화 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로부터 받은 문자열을 저장하는 변수
boolean catchFrame=false; //문자열 수신 완료 결정 변수, 초기값으로 false 설정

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

// 한 줄을 받아 숫자로 바꾼 뒤 해당 색 출력
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    char ch=Serial.read(); //버퍼에서 1바이트 읽음
    if(ch != '\n') { //수신문자가 종료문자인지 확인
      StringPayload+=ch; //수신문자를 문자열에 추가
    }
    else {
      catchFrame=true; //문자열이 정상적으로 수신 완료
    }
  }

  if(catchFrame) { // 문자열이 정상적으로 수신되었는지 확인
    StringPayload.trim(); // [추가] 앞뒤 공백과 '\r' 제거
    Serial.println(" 입력 명령 :"+StringPayload);
    int color=StringPayload.toInt(); // 문자열을 숫자로 변환
    RGBLED_Display(color); //RGB LED색 출력(0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
    catchFrame=false; // 전송 문자열 분석을 종료하고 초기화
    StringPayload=""; // 수신문자열 초기화
  }
}
