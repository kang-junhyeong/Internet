# CH09 타이머 인터럽트 (교재 9장 / 강의 10주)

컴파일 환경: arduino-cli, esp8266:esp8266:nodemcuv2, 코어 3.1.2 (2026-12-05). 한글 경로에서도 컴파일됨.
검증 상태: 모두 **컴파일 성공 / 실제 하드웨어 검증 필요** (보드 연결 없이 확인함).

## 스케치 목록

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH09_01_TickerLEDBlink | [수업] | Ticker attach(2)로 LED 2초 반전 | 강의 실습1, 교재 실험 9-1 | LED D5 | X | 성공 | 원문 그대로 |
| CH09_02_PIRTicker10s | [수업] | PIR RISING → Ticker 1초 × 10 동안 LED 켬 | 강의 실습2, 교재 실험 9-2 | PIR D4, LED D5 | X | 성공 | volatile 추가, ISR 안 Serial/attach 경고 주석 |
| CH09_03_PIRHWTimer1 | [수업] | PIR RISING → Timer1(DIV16, 5,000,000틱=1초) × 10 | 강의 실습3, 교재 실험 9-3 | PIR D4, LED D5 | X | 성공 | ★교재 `#define timeSeconds10` 오류 수정, Timer1 ISR에 IRAM_ATTR |
| CH09_04_RGBTicker1s | [수업] | Ticker attach_ms(1000)로 끄기→빨→초→파 | 교재 실험 9-4 | RGB D1/D2/D3 | X | 성공 | 원문 그대로 |
| CH09_05_RGBTicker100ms | [수업] | 0.1초 Ticker를 10번 세어 1초마다 색 변경 | 교재 실험 9-5 | RGB D1/D2/D3 | X | 성공 | 상수만 분리(과제 10주: 200ms×5) |
| CH09_06_StopWatchHWTimer10ms | [수업] | 분 입력 → Timer1 10ms(50,000틱) 스톱워치 mm:ss.cc | 교재 실험 9-6 | USB만 | X | 성공 | trim() 추가 |
| CH09_07_MQTTPIRTicker | [수업] | PIR + Ticker 10초, 플래그 3개 → loop에서 MQTT 발행 | 강의 p.22~33, 교재 실험 9-7 | PIR D4, LED D5 | **O (시험장 불가)** | 성공 | ★교재 timeSeconds10 수정, volatile·ISR 선언 추가 |
| CH09_09_DelayVsMillis | [수업] | delay(차단) vs millis(비차단) 깜박임 비교, 버튼 반응 확인 | 강의 p.5, 교재 그림 9.2 | LED D5, 버튼 D6 | X | 성공 | 개념 조각 → 실행 데모 |
| _EXTRA_자체제작/CH09_X01_TickerDHT22 | [자체] | Ticker 2초 플래그 → loop에서 DHT22 측정 | 자체 | DHT22 D7 | X | 성공 | NaN 처리 |
| _EXTRA_자체제작/CH09_X02_TwoTickers | [자체] | Ticker 2개: LED 0.5초 반전 + DHT22 2초 측정, detach 명령 | 자체 | LED D5, DHT22 D7 | X | 성공 | LED ON/OFF, FAST/SLOW |
| _EXTRA_자체제작/CH09_X03_Timer1TickCalc | [자체] | 주기(ms) 입력 → DIV1/16/256 틱 계산표 + Timer1 시작 + 실측 주기 | 자체 | LED D5 | X | 성공 | `D256 2000` 식 분주 지정 |
| _EXTRA_자체제작/CH09_X04_TouchTimerRGB | [자체] | **과제 10주 로직(MQTT 없이)**: 터치 하강→0.2초 타이머, 1초마다 RED→GREEN→BLUE→OFF, 상승→즉시 끔 | task/10.png | 터치 D4, RGB D1/D2/D3 | X | 성공(Timer1·Ticker 둘 다) | `USE_TICKER`로 타이머 종류 선택, `[MQTT 자리]` 주석 |
| _EXTRA_자체제작/CH09_X05_Countdown | [자체] | 초/분:초 입력 카운트다운, 일시정지/정지, 종료 시 LED 알람 | 자체 | LED D5 | X | 성공 | Ticker 2개 |

`_ORIG_원문/` : original_code/CH09 원문 13개(.txt, 오류 포함, 컴파일 대상 아님). CH09-08(IDE 캡처 조각)은 8장 MQTT PIR 코드 일부라서 따로 스케치를 만들지 않음 → `CH08_HWInterrupt/CH08_07_MQTT_PIR` 참고.

## Ticker 라이브러리 확인 결과
- 9장 코드의 `attach / attach_ms / detach`는 **ESP8266 코어 내장 Ticker**(`...\esp8266\3.1.2\libraries\Ticker`, Ticker@1.0) API임. 컴파일 로그에서 후보가 이것 하나뿐임을 확인함(`Alternatives for Ticker.h: [Ticker@1.0]`). **따로 설치할 필요 없음.**
- 강의 캡처의 "Ticker by Stefan Staub"은 API가 다른 별도 라이브러리라서, 그것이 설치된 PC에서 "Multiple libraries were found for Ticker.h" 경고가 나오고 에러가 나면 사용된 경로가 esp8266 코어 쪽인지 확인할 것.
- Ticker 콜백은 하드웨어 ISR이 아니라 코어 소프트웨어 타이머에서 호출되므로 IRAM_ATTR이 없어도 됨(교재는 붙이고 강의는 안 붙임). Timer1 ISR(`timer1_attachInterrupt`)은 진짜 ISR이라 **IRAM_ATTR 필수**.

## 시험장에서 알아둘 점 (컴파일하며 확인한 것)
1. **교재 실험 9-3, 9-7의 `#define timeSeconds10`은 컴파일 에러** → `#define timeSeconds 10`.
2. **`void IRAM_ATTR 함수()`는 자동 프로토타입이 안 됨.** 교재 실험 9-2 원문(printCounter에 IRAM_ATTR, 사용하는 곳보다 아래에 정의)은 "'printCounter' was not declared" 에러로 컴파일 실패함(실제 확인). ISR을 위로 옮기거나 위에 선언 한 줄 추가.
3. 틱 계산: **ticks = 주기(초) × 80,000,000 / 분주비**, 최대 8,388,607.
   - DIV1(TIM_DIV1=0) 80MHz: 1ms = 80,000, 최대 약 0.105초
   - DIV16(TIM_DIV16=1) 5MHz: 1초 = 5,000,000 / 0.2초 = 1,000,000 / 10ms = 50,000, 최대 약 1.68초
   - DIV256(TIM_DIV256=**3**) 312.5kHz: 1초 = 312,500 / 2초 = 625,000, 최대 약 26.8초
   - 2초 이상을 DIV16으로 하려면 ISR에서 횟수를 세기(9-5 방식).
4. `timer1_enable(분주, TIM_EDGE, TIM_LOOP)` = 초기화, `timer1_write(ticks)` = 주기 설정·시작, `timer1_disable()` = 해제. Timer0은 WiFi가 쓰므로 사용자는 Timer1 하나뿐.
5. ISR/콜백에서는 플래그만 세우고 Serial·센서 읽기·MQTT 발행은 loop에서 (CH09_06, CH09_07, X01~X05 구조). 9-2·9-3 원문은 ISR 안에서 Serial을 써서 [수업]판에 경고 주석만 달았음.
6. MQTT 실습(CH09_07)은 시험장에서 WiFi 연결 while에서 멈춤 → 과제 10주형 문제는 CH09_X04처럼 시리얼 출력으로 대신하고 `[MQTT 자리]`만 표시해 둘 것.
