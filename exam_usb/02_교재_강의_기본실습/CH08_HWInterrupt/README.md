# CH08 하드웨어 인터럽트 (교재 8장 / 강의 9주)

컴파일 환경: arduino-cli, esp8266:esp8266:nodemcuv2, 코어 3.1.2 (2026-12-05). 한글 경로에서도 컴파일됨.
검증 상태: 모두 **컴파일 성공 / 실제 하드웨어 검증 필요** (보드 연결 없이 확인함).

## 스케치 목록

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH08_00_ISRForm | [수업] | attach/detachInterrupt, interrupts/noInterrupts 사용 데모 (시리얼 A/D) | 강의 p.10~11, 교재 p.216~217 | 터치/버튼 D4 | X | 성공 | 원문은 문법 조각뿐 → 실행 데모로 보완 |
| CH08_01_DoorPolling | [수업] | 자석스위치 폴링으로 문 열림/닫힘 출력 + LED | 강의 p.4, 교재 p.212 | 자석스위치 D5(220Ω 풀업), LED D6 | X | 성공 | loop 조각 → setup 추가, 출력 0.5초 간격 |
| CH08_02_DoorInterrupt | [수업] | 자석스위치 CHANGE 인터럽트(플래그) → 바뀔 때만 출력 | 강의 p.5, 교재 p.213 | 자석스위치 D5, LED D6 | X | 성공 | 개념도(ISR 본문 생략) → 실행 데모 |
| CH08_03_PIRPolling | [수업] | PIR 폴링, LOW→HIGH 에지에서 "움직임 감지!!!" | 강의 실습1, 교재 실험 8-1 | PIR D4 | X | 성공 | 원문 그대로 |
| CH08_04_PIRExtINT | [수업] | PIR RISING 인터럽트, ISR에서 출력 | 강의 실습2, 교재 실험 8-2 | PIR D4 | X | 성공 | ICACHE_RAM_ATTR→IRAM_ATTR, ISR 안 Serial 경고 주석 |
| CH08_05_PIRChangeLED | [수업] | PIR CHANGE 인터럽트, ISR에서 digitalRead로 상승/하강 구분 + LED | 강의 실습3, 교재 실험 8-3 | PIR D4, LED D5 | X | 성공 | 강의 주석 "(RISING 모드)" 오류 정정 |
| CH08_06_TouchRGB | [수업] | 터치(FALLING)마다 끄기→빨→초→파 순환 | 교재 실험 8-4 | 터치 D4, RGB D1/D2/D3 | X | 성공 | ★원문 그대로는 컴파일 에러 → ISR 선언 1줄 추가 |
| CH08_07_MQTT_PIR | [수업] | PIR CHANGE → 플래그 → loop에서 MQTT 발행 | 강의 p.21~31, 교재 실험 8-5 | PIR D4, LED D5 | **O (시험장 불가)** | 성공 | volatile 추가, ssid 자리표시자 |
| _EXTRA_자체제작/CH08_X01_ButtonToggleDebounce | [자체] | 버튼 ISR 플래그 + loop millis 디바운스로 LED 토글 | 자체 | 버튼/터치 D4, LED D5 | X | 성공 | 무시된 채터링 수 표시 |
| _EXTRA_자체제작/CH08_X02_EdgeModeSelect | [자체] | 시리얼 R/F/C로 RISING/FALLING/CHANGE 전환, 횟수·핀값 출력 | 자체 | 입력 D4 | X | 성공 | 임계 구역으로 변수 복사 |
| _EXTRA_자체제작/CH08_X03_InterruptCounter | [자체] | volatile 카운터, 1초마다 noInterrupts 구간에서 읽기+초기화 | 자체 | 입력 D4 | X | 성공 | RESET 명령 |
| _EXTRA_자체제작/CH08_X04_ModeChange | [자체] | 터치 인터럽트로 모드 0~3 순환 (끄기/켜기/느린·빠른 깜박임) | 자체 | 터치 D4, LED D5 | X | 성공 | 디바운스, millis 깜박임 |
| _EXTRA_자체제작/CH08_X05_DoorChangeLED | [자체] | 자석스위치 CHANGE로 열림/닫힘 + 열린 시간 + 장시간 열림 경고 | 자체 | 자석스위치 D5, LED D6 | X | 성공 | 디바운스 50ms |

`_ORIG_원문/` : original_code/CH08 원문 15개(.txt, 오류 포함, 컴파일 대상 아님).

## 시험장에서 알아둘 점 (컴파일하며 확인한 것)
1. **`void IRAM_ATTR 함수()`를 setup()보다 아래에 두면 "was not declared in this scope" 에러가 남.** IRAM_ATTR 함수는 Arduino가 자동 프로토타입을 만들지 않음 → ISR을 setup() 위에 두거나 위에 `void IRAM_ATTR 함수();` 선언을 추가. (교재 실험 8-4 원문이 이 에러로 컴파일 실패함)
   - 강의식 `ICACHE_RAM_ATTR void 함수()`는 자동 프로토타입이 되고 컴파일되지만 코어 3.x에서 deprecated 경고가 남. [수업] 스케치는 교재식 `void IRAM_ATTR`로 통일함.
2. ISR 규칙: IRAM_ATTR, 공유 변수 `volatile`, 매개변수·반환 없음, 짧게, ISR 안에서는 delay·Serial 쓰지 않기 (실습 2·3 원문은 ISR 안에서 Serial을 써서 [수업]판에 경고 주석만 달았음). 안전한 구조는 **ISR은 플래그만 세우고 loop에서 처리** (CH08_07, X01~X05).
3. D0(GPIO16)은 인터럽트 불가. 쓸 수 있는 핀은 D1~D8. D3·D4·D8은 부팅 스트래핑 핀이라 버튼을 누른 채로 리셋하지 말 것.
4. 모드: RISING / FALLING / CHANGE. 원문 표의 LOW는 ESP8266에서 레벨 인터럽트(ONLOW)라 계속 발생하므로 실습에는 쓰지 않음.
5. 터치스위치 IM120710023은 터치하면 LOW → FALLING (교재 기준). 쓰는 센서의 극성은 CH08_X02로 먼저 확인.
6. 자석스위치 회로는 D5를 쓰므로 LED는 D6으로 옮겼음(교재 "LED(3번)"은 어느 핀인지 설명이 없음).
