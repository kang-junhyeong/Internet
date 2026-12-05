/*
 * ==================================================================
 * 코드명   : CH02_X01_WiFiScan
 * 분류     : [자체] 보충 — WiFi.mode + scanNetworks 주변 AP 목록 (강의 p.41~43 함수표, 예제 코드 없음)
 * 구현 기능: STA 모드로 주변 WiFi를 10초마다 검색해 번호, SSID, RSSI(dBm), 채널, 암호화 방식,
 *            BSSID(MAC), 숨김 여부를 시리얼에 표로 출력. 인터넷·AP 접속 불필요(주변 전파만 봄)
 * 장/주차  : 2장 WiFi / 2주 ([추가 내용] WiFi 모드·스캔)
 * 출처     : 자체 제작 (근거: 강의 [2주] p.41~43 WiFi.mode/scanNetworks/SSID(i)/RSSI(i)/channel(i)/BSSIDstr(i)/encryptionType(i)/isHidden(i) 함수표)
 * 준비 부품: NodeMCU 1
 * 라이브러리: ESP8266WiFi (코어 내장)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: 검색 시작... / 찾은 AP 수: 3 / 1: MyHome | -45 dBm | ch 6 | WPA2 | AA:BB:CC:DD:EE:FF | 표시 ...
 *            (주변에 AP가 없으면 "찾은 AP 없음")
 * 인터넷   : 불필요 (시험장 실행 가능)
 * 수정할 곳: [시험 수정 구간] 검색 → 검색 주기
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>

// ===== [시험 수정 구간] =====
const unsigned long SCAN_INTERVAL = 10000;   // 검색 주기(ms)
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;

// 암호화 방식 번호 → 이름
String encName(int type) {
  switch (type) {
    case ENC_TYPE_NONE: return "OPEN";
    case ENC_TYPE_WEP:  return "WEP";
    case ENC_TYPE_TKIP: return "WPA";
    case ENC_TYPE_CCMP: return "WPA2";
    case ENC_TYPE_AUTO: return "WPA/WPA2";
    default:            return "UNKNOWN(" + String(type) + ")";
  }
}

// 주변 AP 검색 후 목록 출력
void scanWiFi() {
  Serial.println("검색 시작...");
  int n = WiFi.scanNetworks();          // 동기(블로킹) 방식: 끝날 때까지 약 2초 대기, 찾은 개수 반환 (-1 오류)
  if (n < 0) { Serial.println("검색 오류"); return; }
  if (n == 0) { Serial.println("찾은 AP 없음"); return; }

  Serial.println("찾은 AP 수: " + String(n));
  for (int i = 0; i < n; i++) {
    Serial.print(String(i + 1) + ": ");
    Serial.print(WiFi.SSID(i));                         // 이름
    Serial.print(" | " + String(WiFi.RSSI(i)) + " dBm"); // 신호 세기 (0에 가까울수록 강함)
    Serial.print(" | ch " + String(WiFi.channel(i)));    // 채널 1~13
    Serial.print(" | " + encName(WiFi.encryptionType(i)));
    Serial.print(" | " + WiFi.BSSIDstr(i));             // AP MAC 주소
    Serial.println(WiFi.isHidden(i) ? " | 숨김" : " | 표시");
  }
  WiFi.scanDelete();                    // 검색 결과 메모리 해제
  Serial.println("----");
}

// 1회 실행: STA 모드, 기존 연결 끊고 첫 검색
void setup() {
  Serial.begin(115200);
  Serial.println();
  WiFi.mode(WIFI_STA);      // 스테이션 모드 (WIFI_AP / WIFI_AP_STA / WIFI_OFF 도 있음)
  WiFi.disconnect();        // 이전에 저장된 AP 자동 접속 해제
  delay(100);
  scanWiFi();
  lastTime = millis();
}

// 무한 반복: 주기마다 다시 검색
void loop() {
  if (millis() - lastTime > SCAN_INTERVAL) {
    lastTime = millis();
    scanWiFi();
  }
}
