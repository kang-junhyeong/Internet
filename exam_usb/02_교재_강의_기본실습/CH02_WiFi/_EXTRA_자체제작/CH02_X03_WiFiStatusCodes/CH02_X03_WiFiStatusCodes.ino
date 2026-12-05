/*
 * ==================================================================
 * 코드명   : CH02_X03_WiFiStatusCodes
 * 분류     : [자체] 보충 — WiFi.status() 반환값(상태 코드) 표 출력 + 접속 시도 중 상태 변화 관찰
 * 구현 기능: ① wl_status_t 상수의 숫자 값과 이름을 표로 출력 (빈칸 문제 대비)
 *            ② 지정한 SSID에 접속을 시도하며 0.5초마다 현재 상태를 이름으로 출력,
 *               TIMEOUT 안에 연결 안 되면 포기하고 마지막 상태 출력 (교재 while 무한대기 대신)
 *            ③ MAC 주소, (연결되면) IP/RSSI 출력
 *            시험장처럼 AP가 없으면 WL_NO_SSID_AVAIL(1), 비번이 틀리면 WL_WRONG_PASSWORD(6)/WL_CONNECT_FAILED(4)
 * 장/주차  : 2장 WiFi / 2주
 * 출처     : 자체 제작 (근거: 강의 [2주] p.22 / 교재 p.47 WiFi.status() 반환값 표)
 * 준비 부품: NodeMCU 1
 * 라이브러리: ESP8266WiFi (코어 내장)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (재시도하려면 시리얼로 R 입력)
 * 예상 출력: 0 WL_IDLE_STATUS / 1 WL_NO_SSID_AVAIL / ... / 3 WL_CONNECTED ...
 *            [0.5s] WL_DISCONNECTED → ... → 결과: WL_NO_SSID_AVAIL (1)
 * 인터넷   : 불필요 (AP 없이도 실행 가능 — 실패 상태 확인용)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 타임아웃
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>

// ===== [시험 수정 구간] =====
const char* ssid     = "your_ssid";        // 접속 시도할 AP
const char* password = "your_password";
const unsigned long CONNECT_TIMEOUT = 15000;   // 접속 대기 최대 시간(ms)
// ===== [수정 구간 끝] =====

// 상태 번호 → 이름
String statusName(int s) {
  switch (s) {
    case WL_IDLE_STATUS:     return "WL_IDLE_STATUS";      // 0 대기
    case WL_NO_SSID_AVAIL:   return "WL_NO_SSID_AVAIL";    // 1 SSID 없음
    case WL_SCAN_COMPLETED:  return "WL_SCAN_COMPLETED";   // 2 스캔 완료
    case WL_CONNECTED:       return "WL_CONNECTED";        // 3 연결 성공
    case WL_CONNECT_FAILED:  return "WL_CONNECT_FAILED";   // 4 연결 실패
    case WL_CONNECTION_LOST: return "WL_CONNECTION_LOST";  // 5 연결 끊김
    case WL_WRONG_PASSWORD:  return "WL_WRONG_PASSWORD";   // 6 비번 틀림 (코어 3.x)
    case WL_DISCONNECTED:    return "WL_DISCONNECTED";     // 7 연결 안 됨
    case WL_NO_SHIELD:       return "WL_NO_SHIELD";        // 255
    default:                 return "UNKNOWN";
  }
}

// 상태 코드 표 출력
void printStatusTable() {
  Serial.println("=== WiFi.status() 반환값 ===");
  int codes[] = {WL_IDLE_STATUS, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED,
                 WL_CONNECT_FAILED, WL_CONNECTION_LOST, WL_WRONG_PASSWORD, WL_DISCONNECTED, WL_NO_SHIELD};
  for (int i = 0; i < 9; i++) {
    Serial.println(String(codes[i]) + "\t" + statusName(codes[i]));
  }
  Serial.println("=== WiFi.mode() 값: WIFI_OFF=" + String(WIFI_OFF) + " WIFI_STA=" + String(WIFI_STA) +
                 " WIFI_AP=" + String(WIFI_AP) + " WIFI_AP_STA=" + String(WIFI_AP_STA));
}

// 타임아웃을 두고 접속 시도하며 상태 변화 출력
void tryConnect() {
  Serial.println("접속 시도: " + String(ssid));
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  int last = -1;
  while (WiFi.status() != WL_CONNECTED && millis() - start < CONNECT_TIMEOUT) {
    int s = WiFi.status();
    if (s != last) {     // 상태가 바뀔 때만 출력
      Serial.println("[" + String((millis() - start) / 1000.0, 1) + "s] " + statusName(s) + " (" + String(s) + ")");
      last = s;
    }
    delay(500);
  }
  int s = WiFi.status();
  Serial.println("결과: " + statusName(s) + " (" + String(s) + ")");
  if (s == WL_CONNECTED) {
    Serial.print("IP: ");   Serial.println(WiFi.localIP());
    Serial.println("RSSI: " + String(WiFi.RSSI()) + " dBm");
  } else {
    WiFi.disconnect();   // 계속 재시도하지 않도록 중지
  }
  Serial.println("다시 시도: R 입력");
}

// 1회 실행: 표 출력, MAC 출력, 접속 시도
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  printStatusTable();
  Serial.println("MAC: " + WiFi.macAddress());
  tryConnect();
}

// 무한 반복: R 입력 시 재시도
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "R") tryConnect();
  }
}
