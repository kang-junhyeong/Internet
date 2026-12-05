/*
 * ==================================================================
 * 코드명   : CH06_X01_MapPercent
 * 분류     : [자체] 보충 — map() 함수 연습 (6장 수업 자료에는 map() 없음)
 * 구현 기능: 0.5초마다 가변저항 ADC 값(0~1023)을 map()으로 0~100% 로 변환, 전압(mV)·막대그래프와 함께 출력
 * 장/주차  : 6장 아날로그 입력 (7장 map() 선행) / 6~7주
 * 출처     : 자체 제작 (CH06_02_VarR 응용, map/constrain 은 교재 7장 p.198~199)
 * 준비 부품: NodeMCU 1, 10k옴 가변저항 1
 * 라이브러리: 없음
 * 핀 연결  : 가변저항 1-3V, 2(와이퍼)-A0, 3-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: ADC: 512 | 1651 mV | 50 % | ##########----------
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 주기, 매핑 범위(OUT_MIN/OUT_MAX)
 * 원본 대비: 해당 없음 (자체 제작)
 *            map(값, 0, 1023, 0, 100) 은 정수 나눗셈(소수점 버림). 범위 밖 값은 제한 안 함 → constrain() 사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int varRPin = A0;              // 가변저항 핀
const unsigned long INTERVAL = 500;  // 출력 주기(ms)
const int OUT_MIN = 0;               // 변환 후 최솟값 (예: 0%)
const int OUT_MAX = 100;             // 변환 후 최댓값 (예: 100%) — 0~180(서보), 0~255(8비트 PWM) 등으로 변경 가능
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0; // 이전 출력 시각

// 시리얼 초기화
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("map() 데모: 가변저항 → 0~100%");
}

// 주기마다 ADC 값을 % 로 변환해 출력
void loop() {
  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();

    int getVarR = analogRead(varRPin);                       // 0~1023
    getVarR = constrain(getVarR, 0, 1023);                   // 범위 제한
    int percent = map(getVarR, 0, 1023, OUT_MIN, OUT_MAX);   // 0~100 으로 매핑
    int voltage_mV = getVarR * 3300 / 1023;                  // 전압(mV)

    Serial.print("ADC: " + String(getVarR));
    Serial.print(" | " + String(voltage_mV) + " mV");
    Serial.print(" | " + String(percent) + " %");
    Serial.println(" | " + makeBar(getVarR));
  }
}

// ADC 값(0~1023)을 20칸 막대 문자열로 변환
String makeBar(int adc) {
  int n = map(adc, 0, 1023, 0, 20); // 채울 칸 수
  String bar = "";
  for (int i = 0; i < 20; i++) {
    if (i < n) bar += "#";
    else bar += "-";
  }
  return bar;
}
