/*
 * ==================================================================
 * 코드명   : CH06_02_VarR
 * 분류     : [수업] 강의 6주 [실습2] / 교재 실험 6-4 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 1초마다 가변저항(A0) 10비트 ADC 값(0~1023)과 전압(mV)을 시리얼 출력
 * 장/주차  : 6장 아날로그 입력 / 6주
 * 출처     : 강의 [6주] p.15~16, 교재 p.180 (실험 6-4, 스케치명 ESP8266_VarR)
 *            original_code/CH06/CH06-02_VarR_lec.txt, CH06-02_VarR_book.txt
 * 준비 부품: NodeMCU 1, 10k옴 가변저항 1
 * 라이브러리: 없음
 * 핀 연결  : 가변저항 1(Vcc)-3V, 2(가운데, 와이퍼)-A0, 3(GND)-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: ADC 값 : 512 ===> input voltage : 1651 mV
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 주기
 * 원본 대비: 강의본 기준(전역변수). 교재본은 getVarR/voltage_mV 를 loop() 안 지역변수로 선언 — 동작 동일.
 *            로직 변경 없음. 주기만 상수 INTERVAL 로 분리(값 1000 동일)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int varRPin = 0;                // 가변저항과 연결된 핀 번호 변수 정의 (0 = A0)
const unsigned long INTERVAL = 1000;  // 출력 주기(ms)
// ===== [수정 구간 끝] =====

int getVarR = 0; // ADC 값
int voltage_mV; // 전압 값

// 시리얼 초기화
void setup() {
  Serial.begin(115200); //통신속도 설정
}

// ADC 값과 전압(mV) 출력
void loop() {
  getVarR = analogRead(varRPin); //아날로그 입력핀에서 AD값 읽음
  voltage_mV = getVarR*3300/1023; // mV 단위로 전압값 환산 (ESP8266 int=32비트라 오버플로 없음)

  Serial.print("ADC 값 : "+(String)getVarR+" ===> ");
  Serial.println("input voltage : "+(String)voltage_mV +" mV");

  delay(INTERVAL); // 1000ms 지연
}
