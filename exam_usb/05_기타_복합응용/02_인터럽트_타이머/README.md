# 05-02 인터럽트·타이머 복합 응용 (LoRa 없음, [자체] 제작)

모든 스케치: 분류 **[자체]**, 시리얼 115200 bps(줄 끝 "새 줄"), 인터넷 불필요, esp8266 코어 3.1.2 / NodeMCU 1.0 으로 컴파일.
공통 규칙: ISR 은 `IRAM_ATTR` + `volatile` 변수, ISR 안에서는 플래그/카운트만 (Serial·delay·LCD(I2C)·DHT 읽기 금지 → loop 에서 처리).
실제 하드웨어 검증은 하지 않음(보드 미연결).

| 폴더 | 기능 | 부품/핀 | 관련 교재 실습 | 컴파일 |
|---|---|---|---|---|
| IT01_ButtonISRToggleLED | 버튼 ISR(에지) → LED 토글, ISR 안 시간 비교 디바운스 + 플래그 | 터치/버튼 D4, LED D5 | 8-2 Door 인터럽트, 8-4 PIR ExtINT | 성공 |
| IT02_ISRCountLCD | ISR 카운트 → I2C LCD "Count: n" + 시리얼, R = 초기화 | 터치 D4, LCD 0x27 (D1/D2) | 8장 + 10-3 LCD 카운터 | 성공 |
| IT03_ISRModeChangeLCD | ISR 로 4모드 순환 (OFF / LED ON / LED BLINK / RGB CYCLE), LCD·시리얼 표시, 시리얼 0~3 | 터치 D4, LED D5, LCD D1/D2, **RGB D6/D7/D8(재배치)** | 8-6 터치 RGB, 4-4 RGB, 10-3 | 성공 |
| IT04_TickerDHT22LCD | Ticker 2초 플래그 → loop 에서 DHT22 읽어 LCD(온도/습도) + 시리얼 | DHT22 D7, LCD D1/D2 | 9-1 Ticker, 6-3 DHT22, 10-4 | 성공 |
| IT05_TickerRGBSerialPeriod | Ticker RGB 순환, 시리얼 숫자(ms)로 주기 즉시 변경, STOP/START/S | RGB D1/D2/D3 | 9-4, 9-5 RGB Ticker | 성공 |
| IT06_ThreeTickers | Ticker 3개: LED 0.5초 토글 + 센서 3초(DHT22+A0) + 상태 1초 출력, `LED 200` 으로 주기 변경 | LED D5, DHT22 D7, 가변저항 A0 | 9-1 Ticker | 성공 |
| IT07_PIRTickerCountdownLCD | PIR RISING ISR → Ticker 1초 10초 카운트다운, LCD "Remain: n s", 그동안 LED ON, 재감지 시 10초부터 | PIR D4, LED D5, LCD D1/D2 | **9-2 PIR Ticker 10초 확장**, 9-7 플래그 구조 | 성공 |
| IT08_Timer1StopwatchLCD | HW Timer1 10ms 스톱워치, START/STOP·RESET 버튼 인터럽트, LCD mm:ss.cc, 시리얼 S/R | 버튼 D5·D6 (INPUT_PULLUP, 누르면 LOW), LCD D1/D2 | 9-6 Timer1 스톱워치 | 성공 |
| IT09_LongShortPress | CHANGE ISR + loop 디바운스로 짧게(LED 토글)/길게(누른 채 1초 → RGB 다음 색) 구분 | 터치 D4, LED D5, RGB D1/D2/D3 | 8-2 (CHANGE+플래그), 5-3 | 성공 |

## 핀 결정 메모
- **LCD(D1/D2) + RGB 동시 사용(IT03)**: RGB 를 R=D6(GPIO12), G=D7(GPIO13), B=D8(GPIO15) 로 이동. D8 은 부팅 시 LOW 필요 → LED+저항→GND 는 OK. (D3 는 부팅 스트래핑이라 피함)
- IT08: 버튼 2개를 D5/D6 + 내부 풀업으로 (부팅 스트래핑 핀 D3/D4/D8 회피). 터치센서(IM120710023)도 터치=LOW이므로 `#define PRESSED LOW` 그대로.
- 그 외 버튼/터치/PIR 은 표준 D4. `PRESSED LOW`(기본, 터치센서·푸시버튼) → INPUT_PULLUP + FALLING 자동 선택. (검수 수정: IO01·IO02·IT01·IT02·IT03·IT09 기본값 HIGH→LOW)
- LCD 주소 0x27 (화면이 안 나오면 0x3F, 또는 I2C 스캐너 CH10_01 실행).

## 문제 키워드 → 스케치
- "버튼 인터럽트로 LED 토글", "채터링 제거", "플래그 방식" → IT01
- "인터럽트 횟수 LCD 표시", "카운터" → IT02
- "인터럽트로 모드 변경", "모드 LCD 표시", "LCD + RGB" → IT03
- "2초마다 온습도 LCD", "Ticker + DHT22" → IT04
- "RGB 순차 점등 주기를 시리얼로 변경", "Ticker 재설정" → IT05
- "주기가 다른 작업 여러 개", "Ticker 2~3개", "상태 주기 출력" → IT06
- "PIR 감지 후 10초", "카운트다운 LCD", "하드웨어+타이머 인터럽트 결합" → IT07
- "스톱워치", "Timer1", "시작/정지/리셋 버튼" → IT08
- "길게 누름/짧게 누름", "누른 시간 측정" → IT09
