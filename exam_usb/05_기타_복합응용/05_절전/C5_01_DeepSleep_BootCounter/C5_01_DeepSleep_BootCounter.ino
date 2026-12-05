/*
 * ==================================================================
 * 코드명   : C5_01_DeepSleep_BootCounter
 * 분류     : [자체] 15장 깊은 수면 타이머 깨우기 + RTC 메모리 부팅 카운터
 * 구현 기능: SLEEP_SEC 초 간격으로 깊은 수면 ↔ 깨어남 반복.
 *            깨어날 때마다 RTC 사용자 메모리(깊은 수면 중에도 유지)에 저장한 부팅 횟수를 1 증가시켜 출력,
 *            대략 경과 시간(= (횟수-1) × SLEEP_SEC) 과 리셋 원인(ESP.getResetReason()) 출력,
 *            온보드 LED 를 부팅 횟수만큼(최대 5번) 깜빡임.
 *            MAX_BOOTS 회에 도달하면 "측정 종료" 후 무기한 수면(ESP.deepSleep(0)) — 0 이면 무제한 반복.
 *            일반 전역 변수(ramCount)는 깨어날 때마다 0 으로 초기화됨을 비교 출력.
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 자체 제작 (ESP.deepSleep(us) 와 D0↔RST 배선: original_code/CH15/CH15-02_DeepSleepTimerWake_book.txt,
 *            RTC 메모리·리셋 원인 API 는 원문에 없음 — 코어 3.1.2 API)
 * 준비 부품: NodeMCU 1, 점퍼선 1
 * 라이브러리: 없음 (코어 내장 ESP 클래스)
 * 핀 연결  : 업로드 "후에" D0(GPIO16) ↔ RST 점퍼 연결 (타이머 깨우기 필수, 업로드 할 때는 뺄 것)
 *            온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (USB 다시 꽂기 → 카운터 1부터 다시)
 * 예상 출력: ===== 깨어남 =====
 *            리셋 원인 : Deep-Sleep Wake
 *            RTC 부팅 횟수 : 3  (일반 변수 ramCount : 1)
 *            대략 경과 시간 : 20 초
 *            10초 동안 깊은 수면 (D0-RST 연결 확인)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_SEC, MAX_BOOTS
 * 원본 대비: 해당 없음(자체 제작)
 * 주의     : D0-RST 가 연결된 채로는 업로드가 실패할 수 있음 → 점퍼를 빼고 업로드.
 *            보드가 수면 중이면 업로드가 안 되므로 RST 버튼을 누른 직후(깨어난 직후) 업로드.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const unsigned long SLEEP_SEC = 10;   // 수면 시간(초)
const uint32_t MAX_BOOTS = 0;         // 이 횟수만큼 깨어나면 무기한 수면, 0 = 무제한
const int LED_PIN = LED_BUILTIN;      // D4 온보드 LED (LOW=켜짐)
// ===== [수정 구간 끝] =====

const uint32_t RTC_MAGIC = 0xA5A5C3C3; // RTC 값이 유효함을 나타내는 약속 값
uint32_t rtcData[2];                   // [0]=MAGIC, [1]=부팅 횟수 (RTC 메모리는 4바이트 단위)
int ramCount = 0;                      // 비교용 일반 변수 (깊은 수면 후 항상 0)

// 온보드 LED n 번 깜빡임
void blinkLED(int n) {
  for (int i = 0; i < n; i++) {
    digitalWrite(LED_PIN, LOW);  delay(150);
    digitalWrite(LED_PIN, HIGH); delay(150);
  }
}

// 1회 실행: (깨어날 때마다 여기부터 다시 시작)
void setup() {
  Serial.begin(115200);
  delay(100);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);   // LED 끄기

  String reason = ESP.getResetReason();      // "Deep-Sleep Wake" / "Power On" / "External System" 등
  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  if (rtcData[0] != RTC_MAGIC || reason == "Power On") { // 첫 전원 인가 → 초기화
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0;
  }
  rtcData[1]++;                                          // 부팅 횟수 증가
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));   // RTC 메모리에 저장
  ramCount++;

  Serial.println();
  Serial.println("===== 깨어남 =====");
  Serial.println("리셋 원인 : " + reason);
  Serial.println("RTC 부팅 횟수 : " + String(rtcData[1]) + "  (일반 변수 ramCount : " + String(ramCount) + ")");
  Serial.println("대략 경과 시간 : " + String((rtcData[1] - 1) * SLEEP_SEC) + " 초");

  blinkLED(rtcData[1] > 5 ? 5 : rtcData[1]);   // 횟수만큼(최대 5) 깜빡

  if (MAX_BOOTS > 0 && rtcData[1] >= MAX_BOOTS) {
    Serial.println(String(MAX_BOOTS) + "회 완료 → 측정 종료, RST 를 누를 때까지 무기한 수면");
    rtcData[1] = 0;                                      // 다음 RST 때 1부터
    ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));
    delay(100);
    ESP.deepSleep(0);                                    // 무기한 수면
  }

  Serial.println(String(SLEEP_SEC) + "초 동안 깊은 수면 (D0-RST 연결 확인)");
  delay(100);                                            // 출력이 다 나갈 시간
  ESP.deepSleep(SLEEP_SEC * 1000000UL);                  // 단위: 마이크로초
}

// 반복: 사용 안 함 (깊은 수면에서 깨면 setup 부터 다시)
void loop() {
}
