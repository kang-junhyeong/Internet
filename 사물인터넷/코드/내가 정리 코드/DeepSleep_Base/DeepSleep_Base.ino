// ★ 수면 시간 설정 (마이크로초 단위, 반드시 UL 붙이기!) ★
const unsigned long SLEEP_SEC = 30;                  // 30초
const unsigned long SLEEP_US  = SLEEP_SEC * 1000000UL;

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n=== Wake Up! (setup 시작) ===");

  // ★ 깨어나서 1회 수행할 작업 작성 (센서 읽기 / 출력 등) ★

  Serial.println(String(SLEEP_SEC) + "초 수면모드 진입");
  delay(300);  // 시리얼/전송 완료 대기 필수!

  ESP.deepSleep(SLEEP_US);  // 타이머 깨우기 (D0 <-> RST 연결)
  // ESP.deepSleep(0);      // 외부 깨우기 (터치 S -> RST 연결)
}

void loop() {
  // Deep-Sleep을 setup()에서 호출하면 loop()는 실행되지 않음
  // 조건부(예: 5회 측정 후, 시리얼 '3' 입력 시)로 진입하려면 loop() 안에서 호출
}