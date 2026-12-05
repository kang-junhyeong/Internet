# CH03 MQTT 사물인터넷 망 구축 및 맛보기

근거: 강의 [3주] MQTT 프로토콜 / 교재 3장 (p.66~107) / `09_자료분석_검증보고서/survey/CH03_MQTT.md`
컴파일: arduino-cli, `esp8266:esp8266:nodemcuv2` (esp8266 코어 3.1.2, PubSubClient 설치본). 보드가 연결되지 않아 **실제 하드웨어 검증은 필요**함.
시리얼 115200 bps. SSID/비밀번호는 `"your_ssid"` / `"your_password"` 자리표시자.

**이 폴더의 스케치는 모두 인터넷(공용 브로커 test.mosquitto.org:1883)이 필요 → 시험장 실행 불가.**
인터넷 없이 연습할 부분: 계산 로직 = `../CH01_Serial_String/_EXTRA_자체제작/CH01_X06_Calculator`, 문자열 파싱 = CH01 X 시리즈.

## [수업] 원본 기반

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH03_01_mqttText | [수업] | 2초마다 nodeMCU/Text 에 "hello world N" 발행 | 강의 실험 3 p.40~42 / 교재 실험 3-1 | 없음 | **필요 — 시험장 실행 불가** | 성공 | 강의판 기준. 교재판은 주석·"WiFiconnected"만 다름 |
| CH03_02_mqttTextWill | [수업] | CH03_01 + Will 메시지(비정상 종료 알림) + KeepAlive 20초 | 강의 실험 4 p.46~49 / 교재 실험 3-2 | 없음 | **필요 — 시험장 실행 불가** | 성공 | 교재 "const booleanwillRetain"(컴파일 오류)은 강의판으로 해결 |

스케치로 만들지 않은 원문 (`_ORIG_원문/` 에만 있음)
- CH03-00 PubSubClient API 표: 함수 원형 목록(참고용). 콜백 원형 표기 `const char[] topic` 은 C++ 문법상 불가 → 실제는 `void callback(char* topic, byte* payload, unsigned int length)`
- CH03-02 willMsgIncluded IDE 캡처(1~14행): 교수님 실제 파일 단편(브로커 mqtt-dashboard.com, willTopic "nodeMCU/status" 주석 줄). 원문 그대로 복사했으며 **캡처에 찍힌 실제 SSID/비밀번호가 들어 있음**(스케치에는 사용하지 않음)
- CH03-03 IoT MQTT Panel 앱 설정: 보드 코드 없음

## [자체] 보충 (`_EXTRA_자체제작/`)

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH03_X01_MQTT_SubscribeCallback | [자체] | 구독 2토픽 + callback(payload→String, 토픽 분기), LED 제어·상태 발행, 시리얼→발행 | 자체 (3장에 구독 코드 없음, 4장 4-6 콜백 형태 참고) | 온보드 LED D4 | **필요 — 시험장 실행 불가** | 성공 | reconnect() 안에서 subscribe |
| CH03_X02_MQTT_Calc_A_Requester | [자체] | 계산기 A: 시리얼 식 → calc/req 발행, calc/res 구독 → 결과 출력, 응답 타임아웃 | 자체 (작년 기출 유형) | (온보드 LED 대기 표시) | **필요 — 시험장 실행 불가** | 성공 | B와 토픽 일치 필수 |
| CH03_X03_MQTT_Calc_B_Calculator | [자체] | 계산기 B: calc/req 구독 → 파싱·계산 → calc/res 발행 | 자체 (작년 기출 유형) | (온보드 LED 처리 표시) | **필요 — 시험장 실행 불가** | 성공 | 콜백은 저장만, 계산·발행은 loop(). 계산 함수 = CH01_X06 |

계산기 2보드 사용법: A보드에 X02, B보드에 X03 업로드 → 두 보드 같은 WiFi → A 시리얼 모니터에 `12+34` 입력 → `결과: 12+34=46`.
공용 브로커라 다른 조와 토픽이 겹칠 수 있음 → A·B 둘 다 토픽 앞에 고유 이름(예: `조이름/calc/req`)을 붙일 것.

## `_ORIG_원문/`
`09_자료분석_검증보고서/original_code/CH03/*.txt` 를 수정 없이 복사한 것(컴파일 대상 아님).
