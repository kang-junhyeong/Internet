/*
 * ==================================================================
 * 코드명   : CH15_00_SleepSnippets
 * 분류     : [수업] 강의 p.7/11/13 · 교재 p.452/454/455 수면모드 코드 조각 기반 (실행 틀 보충, 원문 오타 수정)
 * 구현 기능: 원문 조각 3종을 한 스케치에 모으고 DEMO_MODE로 골라 실행
 *            1 = 깊은 수면 타이머 깨우기 ESP.deepSleep(stime) 60초 (D0↔RST 필요)
 *            2 = 무기한 깊은 수면 ESP.deepSleep(0) (RST 버튼/터치스위치로 깨움)
 *            3 = 모뎀 수면 modemSleepBegin() → 10초 → modemSleepWake() (WiFi 공유기 필요)
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : original_code/CH15/CH15-00_SleepSnippets_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1 (+ 모드1: 점퍼선 D0-RST, 모드2: 터치스위치 S-RST/V-3V/R-GND 또는 보드 RST 버튼)
 * 라이브러리: ESP8266WiFi(코어 내장)
 * 핀 연결  : 모드1: 업로드 "후에" D0(GPIO16) ↔ RST 연결 / 모드2: RST에 스위치 / 모드3: 배선 없음
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음
 * 예상 출력: 모드1: "60초 동안 수면모드로 들어 감" → 60초 뒤 깨진 문자(부팅 메시지) → 다시 시작
 * 인터넷   : 모드1·2 불필요 / 모드3 WiFi 공유기 접속 필요(인터넷 자체는 불필요, 시험장엔 AP 없을 수 있음)
 * 수정할 곳: [시험 수정 구간] 검색 → DEMO_MODE, stime, ssid/password
 * 원본 대비: ESP.deepsleep(소문자 s, 원문 오타) → ESP.deepSleep. 원문은 부분 조각이라 setup()/loop(),
 *            setup_wifi()(다른 실습과 같은 형태), DEMO_MODE 선택 틀을 붙임. 조각 함수 본문은 원문 그대로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DEMO_MODE = 1;                 // 1: 타이머 깊은수면, 2: 무기한 깊은수면, 3: 모뎀 수면
const unsigned long stime = 60000000;    // 60초 (단위 마이크로초 µs! 30초 = 30000000)
const char* ssid = "your_ssid";          // 모드3에서만 사용
const char* password = "your_password";  // 모드3에서만 사용
// ===== [수정 구간 끝] =====

// WiFi 공유기(AP)에 연결 (다른 실습의 setup_wifi와 같은 형태)
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) { // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
}

// ---- (1) 강의 p.7 ② 수면 모드 진입 ----
// 모뎀수면모드 시작
void modemSleepBegin() {
 WiFi.disconnect(); // WiFi AP 연결 해제
 WiFi.forceSleepBegin(); // WiFi 종료
 delay(10); // WiFi가 종료될때 까지 대기
}

// ---- (2) 강의 p.7 ③ 수면모드 탈출 ----
// 모뎀수면모드에서 깨어나 일반모드로 복귀
 void modemSleepWake() {
 WiFi.forceSleepWake(); // WiFi 실행
 setup_wifi(); //WiFi 연결
}

// 초기화: 선택한 모드 안내
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("CH15 수면모드 조각 데모, DEMO_MODE = " + String(DEMO_MODE));
  if (DEMO_MODE == 3) {
    setup_wifi();      // 모뎀 수면 전에 WiFi 연결
  }
}

// 반복: 모드별 동작
void loop() {
  if (DEMO_MODE == 1) {
    // ---- (3) 강의 p.11 깊은 수면 타이머 깨우기 (예) ----
    Serial.println("60초 동안 수면모드로 들어 감");
    delay(100);                 // 출력이 다 나갈 시간
    ESP.deepSleep(stime); // 60초 동안 수면모드로 들어 감   (원문 ESP.deepsleep → deepSleep 수정)
  }
  else if (DEMO_MODE == 2) {
    // ---- (4) 강의 p.13 외부 깨우기 - 무기한 수면모드 ----
    Serial.println("RST 핀이 LOW가 될 때까지 무기한 수면모드");
    delay(100);
    ESP.deepSleep(0); //무기한 수면모드
  }
  else {
    // ---- 모뎀 수면: CPU는 계속 동작, 변수 유지, 리셋 없음 ----
    Serial.println("모뎀 수면 진입 (WiFi OFF) → 10초 대기");
    modemSleepBegin();
    delay(10000);
    Serial.println("모뎀 수면 탈출 (WiFi 재연결)");
    modemSleepWake();
    delay(5000);
  }
}
