/*
 * ==================================================================
 * 코드명   : CH15_X01_DeepSleep_ResetReason_RTC
 * 분류     : [자체] 보충 — 교재/강의 범위 밖 API 사용 (ESP.getResetReason, RTC 사용자 메모리)
 * 구현 기능: 깨어날 때마다 (1) 리셋(깨어난) 원인 출력: 타이머 깨우기 / 외부 리셋(RST) / 전원 인가 등
 *            (2) RTC 사용자 메모리(ESP.rtcUserMemoryRead/Write)에 부팅 횟수를 저장 → 깊은 수면 후에도 유지
 *            (일반 전역변수는 깊은 수면 후 0으로 초기화되는 것과 비교) → 온보드 LED 3번 깜빡 → SLEEP_SEC초 깊은 수면
 * 장/주차  : 15장 수면모드 / 14주 (보충 — 시험 원문에는 없음)
 * 출처     : 자체 제작. ESP8266 Arduino 코어 3.1.2 API (survey/CH15_Sleep.md §5 "원문 외 참고")
 * 준비 부품: NodeMCU 1, 점퍼선 1 (D0-RST)
 * 라이브러리: 없음 (코어 내장 ESP 클래스 + SDK 헤더 user_interface.h)
 * 핀 연결  : 업로드 "후에" D0(GPIO16) ↔ RST 연결 / 온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음 (USB 다시 꽂기 = 전원 인가, RST 버튼 = 외부 리셋)
 * 예상 출력: ==== 부팅 ====
 *            리셋 원인 문자열 : Deep-Sleep Wake
 *            리셋 원인 번호   : 5 → 깊은 수면 타이머 깨우기
 *            RTC 부팅 횟수    : 3   (전원 끄면 1부터 다시)
 *            일반 변수 횟수   : 1   (깨어날 때마다 1 — RAM 초기화)
 *            10초 동안 깊은 수면
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_SEC
 * 원본 대비: 해당 없음(자체 제작)
 * 주의     : 보드/코어에 따라 깊은 수면 "중"에 RST 버튼을 눌러도 원인이 5(Deep-Sleep Wake)로 나올 수 있음
 *            → 타이머와 버튼 깨우기 구분이 안 될 수 있으니 실제 보드로 확인할 것.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

extern "C" {
#include <user_interface.h>   // rst_info 구조체(리셋 원인 번호) 정의 — ESP8266 SDK 헤더
}

// ===== [시험 수정 구간] =====
const unsigned long SLEEP_SEC = 10;   // 깊은 수면 시간(초)
const int LED_PIN = LED_BUILTIN;      // 온보드 LED (D4, LOW=켜짐)
// ===== [수정 구간 끝] =====

const uint32_t RTC_MAGIC = 0x1234ABCD; // RTC 값이 유효한지 표시하는 약속 값
uint32_t rtcData[2];                   // [0] = MAGIC, [1] = 부팅 횟수 (4바이트 블록 단위)
int ramCount = 0;                      // 비교용 일반 전역변수 (깊은 수면 후 항상 0부터)

// 리셋 원인 번호를 한글 설명으로
String reasonText(int reason) {
  if (reason == 0) return "전원 인가 (Power on)";
  if (reason == 1) return "하드웨어 워치독 리셋";
  if (reason == 2) return "예외(Exception) 리셋";
  if (reason == 3) return "소프트웨어 워치독 리셋";
  if (reason == 4) return "소프트웨어 재시작 (ESP.restart)";
  if (reason == 5) return "깊은 수면 타이머 깨우기 (D0→RST)";
  if (reason == 6) return "외부 리셋 (RST 버튼/RST 핀 LOW)";
  return "알 수 없음";
}

// 초기화: 원인 출력 → RTC 카운터 갱신 → LED → 깊은 수면
void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);         // LED 끄기

  int reason = ESP.getResetInfoPtr()->reason; // 숫자 원인 (rst_info)
  Serial.println();
  Serial.println("==== 부팅 ====");
  Serial.println("리셋 원인 문자열 : " + ESP.getResetReason());
  Serial.println("리셋 원인 번호   : " + String(reason) + " → " + reasonText(reason));

  // RTC 사용자 메모리 읽기 (offset 0, 8바이트)
  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  if (reason == 0 || rtcData[0] != RTC_MAGIC) { // 전원 인가 또는 값이 쓰레기면 초기화
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0;
    Serial.println("RTC 메모리 초기화 (전원 인가 또는 첫 실행)");
  }
  rtcData[1]++;                                 // 부팅 횟수 증가
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData)); // 다시 저장
  ramCount++;

  Serial.println("RTC 부팅 횟수    : " + String(rtcData[1]) + "   (전원 끄면 1부터 다시)");
  Serial.println("일반 변수 횟수   : " + String(ramCount) + "   (깨어날 때마다 1 — RAM 초기화)");

  for (int i = 0; i < 3; i++) {                 // 깨어났다는 표시
    digitalWrite(LED_PIN, LOW);
    delay(200);
    digitalWrite(LED_PIN, HIGH);
    delay(200);
  }

  Serial.println(String(SLEEP_SEC) + "초 동안 깊은 수면");
  delay(100);                                   // 출력이 다 나갈 시간
  ESP.deepSleep(SLEEP_SEC * 1000000UL);         // 단위 µs
}

// 반복: 사용 안 함 (깊은 수면에서 깨면 setup부터 다시 시작)
void loop() {
}
