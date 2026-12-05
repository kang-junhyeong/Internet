/*
 * ==================================================================
 * 코드명   : CH05_01_MagneticSwitch_LedBlink
 * 분류     : [수업] 교재 실험 5-1 기반 (원문 컴파일 오류 수정)
 * 구현 기능: 자석스위치가 떨어지면(문 열림, HIGH) LED를 0.5초 간격 점멸(millis), 붙으면(LOW) LED 끄기
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 교재 p.149~151 (실험 5-1, ESP8266_MagneticSensor_LedOnOff)
 *            original_code/CH05/CH05-01_MagneticSwitch_LedBlink_book.txt
 * 준비 부품: NodeMCU 1, 자석스위치 1, LED 1, 220Ω 1 (+ 외부 풀업 저항 1, 교재 그림은 220Ω 표기 / 10kΩ 권장)
 * 라이브러리: 없음
 * 핀 연결  : 3V3 - 풀업저항 - D4(GPIO2) - 자석스위치 - GND
 *            D5(GPIO14) - 220Ω - LED - GND
 *            (외부 저항이 없으면 [시험 수정 구간]의 DOOR_PIN_MODE를 INPUT_PULLUP으로)
 * 시리얼   : 115200 bps
 * 입력 예시: 자석을 떼기/붙이기
 * 예상 출력: Door is open !!!  (LED 점멸)   /   Door is closed !!!  (LED 꺼짐)   — 매 loop마다 출력됨(원문 동작)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 핀 모드, 점멸 간격
 * 원본 대비: 전역 변수 unsigned long time → lastTime 으로 이름 변경
 *            (ESP8266 코어의 time() 함수와 충돌: "'long unsigned int time' redeclared as different kind of entity" 컴파일 오류 확인).
 *            pinMode(doorPin,INPUT)의 INPUT과 500을 수정 구간 상수로 뺌(기본값은 원문과 동일).
 *            주의: 외부 풀업 220Ω이면 닫힘 시 약 15mA가 계속 흐름 → 10kΩ 또는 INPUT_PULLUP 권장.
 *            주의: D4(GPIO2)는 부팅 시 HIGH여야 함 → 자석이 붙은 채 리셋하면 부팅 실패 가능.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int doorPin=2; // 자석스위치에 연결된 핀 번호 변수 정의 (D4)
const int ledPin=14; // LED에 연결된 핀 번호 변수 정의 (D5)
#define DOOR_PIN_MODE INPUT   // 외부 풀업이면 INPUT(원문), 저항 없이 쓰면 INPUT_PULLUP
const unsigned long BLINK_INTERVAL = 500; // 점멸 간격(ms), 원문 500
// ===== [수정 구간 끝] =====

boolean ledBlinking; //LED 점멸 여부를 결정하는 변수
boolean ledValue=LOW; //LED 점멸 시 값을 저장하는 변수, 초기값 LOW
unsigned long lastTime; //millis() 함수가 리턴한 이전 시간을 저장하는 변수 (원문 time → 이름 충돌로 변경)

// 입력/출력 핀 설정, 시리얼 시작
void setup() {
  pinMode(doorPin,DOOR_PIN_MODE); // 자석스위치를 입력으로 설정
  pinMode(ledPin,OUTPUT); // LED를 출력으로 설정
  Serial.begin(115200); // 시리얼 개방, 통신속도 설정
}

// 문 상태 확인 → 열림이면 0.5초 간격 점멸, 닫힘이면 LED 끄기
void loop() {
  boolean doorStatus=digitalRead(doorPin); //자석스위치 상태를 읽음
  if(doorStatus) { // 자석스위치가 떨어져 있으면
    Serial.println("Door is open !!!");
    ledBlinking = true; //LED 점멸 허용
  }
  else { // 자석스위치가 붙어 있으면
    digitalWrite(ledPin,LOW); // LED 핀에 LOW 출력(LED 끄기)
    Serial.println("Door is closed !!!");
    ledBlinking = false; //LED 점멸 불허
  }

  if(ledBlinking) { //LED 점멸이 허용되었다면
   if(millis()-lastTime>=BLINK_INTERVAL) { // 0.5초가 지났는지 확인
      lastTime=millis(); // 현재시간을 이전시간에 저장
      ledValue=!ledValue; // LED 값을 반전
      digitalWrite(ledPin,ledValue); // LED(14번)에 값을 출력
   }
  }
}
