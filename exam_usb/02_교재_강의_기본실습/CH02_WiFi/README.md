# CH02 ESP8266 NodeMCU WiFi 통신

근거: 강의 [2주] ESP8266 NodeMCU / 교재 2장 (p.42~65) / `09_자료분석_검증보고서/survey/CH02_WiFi.md`
컴파일: arduino-cli, `esp8266:esp8266:nodemcuv2` (esp8266 코어 3.1.2). 보드가 연결되지 않아 **실제 하드웨어 검증은 필요**함.
시리얼 115200 bps. SSID/비밀번호는 `"your_ssid"` / `"your_password"` 자리표시자 → `[시험 수정 구간]`에서 바꿀 것.

**시험장(인터넷 없음) 실행 가능 여부**: CH02_03, CH02_04, X01, X02, X03 = 가능 / CH02_02 = 공유기(AP)만 있으면 가능(없으면 X02 SoftAP판 사용) / CH02_05 NTP = 불가.

## [수업] 원본 기반

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH02_02_WebServerHello | [수업] | STA 웹서버: "Hello World!!" + 10초 새로고침 카운터 | 강의 p.26~36 / 교재 실험 2-2 | 없음 (AP 필요) | 불필요 (AP 필요) | 성공 | 강의판 기준. 교재판은 "WiFiconnected" 공백 누락·주석만 다름 |
| CH02_03_toCharArray | [수업] | toCharArray 크기 len vs len+1 ("Hell"/"Hello") | 강의 p.37~38 | 없음 | 불필요 | 성공 | 원문 그대로 |
| CH02_04_c_str | [수업] | c_str() → const char*, strlen/strcpy | 강의 p.39 | 없음 | 불필요 | 성공 | 원문 주석 소문자 koreatech! 정정(주석만) |
| CH02_05_NTP_Time | [수업] | NTP(pool.ntp.org) 날짜·요일·시간 1초마다 출력 (실험 2-1) | 교재 p.55~59 / 강의 p.48~50(조각) | 없음 | **필요 — 시험장 실행 불가** | 성공 | 동기화 대기 없음(처음엔 1970년 출력) — 원문 그대로 |

스케치로 만들지 않은 원문 (`_ORIG_원문/` 에만 있음)
- CH02-01 ESP8266_LED: 1주 코드와 완전히 같음 → `../CH01_Serial_String/CH01_01_ESP8266_LED` 사용
- CH02-05 NTP 조각(강의·교재 snippet): 완성 스케치 CH02_05_NTP_Time 에 포함됨

## [자체] 보충 (`_EXTRA_자체제작/`)

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH02_X01_WiFiScan | [자체] | WiFi.mode(WIFI_STA) + scanNetworks 주변 AP 목록(SSID/RSSI/채널/암호화/BSSID/숨김) | 자체 (강의 p.41~43 함수표) | 없음 | 불필요 | 성공 | 10초마다 재검색 |
| CH02_X02_SoftAP_WebServer_LED | [자체] | SoftAP(192.168.4.1) 웹서버, 카운터 표시, /on /off 로 LED 제어, 404 | 자체 (CH02_02 구조 + softAP) | 온보드 LED D4, (선택) LED D5 | 불필요 (공유기도 불필요) | 성공 | AP "NodeMCU_AP"/"12345678"(8자 이상) |
| CH02_X03_WiFiStatusCodes | [자체] | WiFi.status() 코드 표 + 타임아웃 접속 시도 중 상태 변화 출력, MAC 출력 | 자체 (강의 p.22 / 교재 p.47 표) | 없음 | 불필요 | 성공 | AP 없으면 WL_NO_SSID_AVAIL(1) 확인. R 입력 재시도 |

WiFi.status() 값(코어 3.1.2 `wl_definitions.h`): 0 IDLE, 1 NO_SSID_AVAIL, 2 SCAN_COMPLETED, 3 CONNECTED, 4 CONNECT_FAILED, 5 CONNECTION_LOST, 6 WRONG_PASSWORD, 7 DISCONNECTED, 255 NO_SHIELD.

## `_ORIG_원문/`
`09_자료분석_검증보고서/original_code/CH02/*.txt` 를 수정 없이 복사한 것(컴파일 대상 아님).
