# 모의 실기시험 SET12 (고난도·종합) — LoRa 통합 관제 시스템 + 터치·타이머 RGB

> 분류: [자체] 모의시험(자체 작성). 실제 출제 문제가 아님. **가장 어려운 세트** — 마지막 점검용.
> 문제1 = **[예상]** (GET/SET 요청·응답 + 푸시 이벤트 + 재전송, 양쪽 모니터·LCD) · 문제2 = **[과제 변형]** (task/10.png 과제 10주의 MQTT 모니터링을 시리얼로)

| 항목 | 내용 |
|---|---|
| 시험 시간(가정) | 120분 (문제1 85분 / 문제2 35분) |
| 배점 | 문제1 70점 · 문제2 30점 |
| 보드 | NodeMCU 2개 — 보드 A(관제, 116), 보드 B(현장 노드, 115) |
| 시리얼 | 115200 bps, 줄 끝 "새 줄", 시리얼 모니터 창 2개 |
| 인터넷 | 사용 불가 |

---

## 문제 1. LoRa 통합 관제 시스템 (70점) [예상]

### 부품·핀
- 보드 A: RYLR896(TXD-D6, RXD-D5), I2C LCD(SCL-D1, SDA-D2)
- 보드 B: RYLR896(TXD-D6, RXD-D5), RGB LED(캐소드 공통, R=D1 G=D2 B=D3), 터치스위치(S=D4), DHT22(DATA=D7)

### 프레임 규약 (모든 메시지는 `@명령#값!`)
| A 시리얼 입력 | A→B | B→A 응답 |
|---|---|---|
| `GET TEMP` | `@GET#TEMP!` | `@TEMP#24.5!` |
| `GET HUMI` | `@GET#HUMI!` | `@HUMI#40.1!` |
| `GET ALL` | `@GET#ALL!` | `@ALL#24.5,40.1!` |
| `GET STATE` | `@GET#STATE!` | `@STATE#RGB=RED,AUTO=10,TOUCH=3!` |
| `SET RGB RED` (OFF/RED/GREEN/BLUE/WHITE) | `@RGB#RED!` | `@ACK#RGB=RED!` |
| `SET PWM 255,0,128` (각 0~255) | `@PWM#255,0,128!` | `@ACK#PWM=255,0,128!` |
| `SET AUTO 10` (0~600초, 0=끄기) | `@AUTO#10!` | `@ACK#AUTO=10!` |
| (B 푸시) 터치 | – | `@EVT#n,색!` |
| (B 푸시) 자동 보고 | – | `@PUSH#24.6,40.0!` |
| 오류 | – | `@ERR#CMD!`(모르는 명령) / `@ERR#VAL!`(값 오류) / `@ERR#DHT!`(센서 실패) |

### 요구사항
1. (5점) LoRa 설정 BAND 920900000, PARAMETER 10,7,1,7, NETWORKID 6, A=116, B=115.
2. (5점) A는 부팅 시와 `HELP` 입력 시 명령 메뉴를 출력한다. 명령은 대소문자를 구분하지 않는다.
3. (15점) GET 명령: B가 DHT22를 측정하여 응답, A 모니터에 `→ 온도 24.5 C, 습도 40.1 %`, A LCD 1행 `T:24.5C H:40.1%` 갱신. GET STATE 는 B의 현재 색·자동 보고 주기·터치 횟수 반환.
4. (15점) SET 명령: B가 적용 후 ACK 회신, A 모니터 `→ B 적용 완료: RGB=RED`, LCD 2행 `ACK RGB=RED`. 값이 잘못되면(`SET PWM 300,0,0`, `SET RGB PINK`, `SET AUTO -1`) B는 `@ERR#VAL!`, A는 `→ B 오류: VAL`.
5. (10점) 푸시: B 터치(하강 에지 **인터럽트**)마다 B의 RGB가 OFF→RED→GREEN→BLUE→WHITE→OFF 로 바뀌고 `@EVT#n,색!` 을 A로 보낸다. A 모니터 `[이벤트] B 터치 #n → B RGB 색`, LCD 2행 `EVT#n 색`.
6. (5점) `SET AUTO n` 후 B는 n초마다 `@PUSH#t,h!` 를 보내고 A는 `[자동 보고]` 출력 + LCD 1행 갱신. 푸시는 A의 요청 대기 상태에 영향을 주지 않아야 한다.
7. (10점) 신뢰성: A는 요청 후 3초 안에 응답이 없으면 1회 재전송(`[재전송 1]`), 그래도 없으면 `[타임아웃]` + LCD 2행 `No reply`. 응답 대기 중 새 명령은 거절(`이전 명령 응답 대기 중`).
8. (5점) B 모니터에도 수신 프레임과 처리 결과를 모두 출력한다.

### 채점 체크리스트
- [ ] 메뉴/대소문자 무시
- [ ] GET TEMP/HUMI/ALL/STATE 응답 및 LCD 1행
- [ ] SET RGB/PWM/AUTO + ACK, 값 오류 ERR#VAL
- [ ] 터치 인터럽트 → 색 순환 + EVT 푸시, A LCD 2행
- [ ] AUTO 주기 보고, AUTO 0 으로 끄기
- [ ] 재전송 1회 후 타임아웃, 대기 중 명령 거절
- [ ] 데이터에 콤마 있는 프레임(ALL/PUSH/PWM/STATE)이 잘리지 않음 (길이 기반 파싱)
- [ ] 양쪽 모니터 로그

### 풀이 전략
1. **시작 코드**: `04_LoRa_집중대비/08_종합제어/L08_06_FullSystem_A_Gateway` / `_B_EndNode`, 명령 분기는 `L08_03_CmdRouter_*`, 재전송은 `02_양방향통신/L02_06_AckRetry_*`, 센서 응답은 `05_센서측정/L05_04_TempHumi_*`.
2. 먼저 **GET ALL 하나만** 왕복 성공시키기 (20분) → SET RGB (10분) → 터치 EVT (10분) → PWM/AUTO/STATE (15분) → 재전송·LCD (15분).
3. **[시험 수정 구간]**: 주소, 핀(D1/D2/D3/D4/D7), `REPLY_TIMEOUT`, `MAX_RETRY`, 색 표.
4. 시간이 부족하면 7번(재전송)과 6번(AUTO)을 버리고 3·4·5번 완성 → 부분 점수 확보.
5. 정답 `S12_P1_A_Gateway`, `S12_P1_B_EndNode`.

---

## 문제 2. 터치 인터럽트 + 타이머 인터럽트 RGB 순차 제어 (30점) [과제 변형]

과제 10주 원문 요구에서 "MQTT Text Log 모니터링" 을 "시리얼 모니터 출력" 으로 바꾼다.

### 부품·핀
- NodeMCU 1, 터치스위치(S=D4), RGB LED(R=D1, G=D2, B=D3)

### 요구사항 (과제 원문 기반)
1. (10점) 터치 스위치 상태는 **하강 에지(터치할 때)와 상승 에지(뗄 때)** 에서 하드웨어 인터럽트 발생 (`CHANGE`).
2. (10점) 터치가 있는 동안 **하드웨어 타이머 인터럽트**를 이용하여 1초 간격으로 RGB LED 제어 — **타이머 인터럽트는 0.2초 간격**으로 발생 (5회 = 1초). 순서: RED → GREEN → BLUE → 꺼짐 → RED … (터치 순간 RED)
3. (5점) 터치 입력이 없거나 떼면 바로 LED 꺼짐.
4. (5점) 색이 바뀔 때마다 시리얼에 출력: `터치 시작 → RED`, `1초 → GREEN`, …, 뗄 때 `터치 해제 → 꺼짐 (터치 3.4초, 색 변경 3회)`.

### 채점 체크리스트
- [ ] `attachInterrupt(..., CHANGE)`, ISR 에서 `digitalRead` 로 터치/뗌 판별
- [ ] Timer1 0.2초(`timer1_write(1000000)`, DIV16) 또는 Ticker `attach_ms(200)`
- [ ] 5회마다 색 변경, 순서 정확, 터치 순간 RED
- [ ] 떼면 즉시 꺼짐, 다시 터치하면 RED 부터
- [ ] ISR 안 Serial 출력 없음

### 풀이 전략
1. **시작 코드**: `04_LoRa_집중대비/07_인터럽트_타이머/L07_05_IntTimerRGB_*` (LoRa판 — LoRa 부분만 빼기), `05_기타_복합응용/02_인터럽트_타이머/IT05_TickerRGBSerialPeriod`, `03_실제수업_과제/T10_Touch_INT_Timer_RGB/T10_B_Serial` (과제 10 시리얼판 해답), Timer1판 `T10_X2_Serial_HWTimer1_Config`.
2. Timer1 계산: DIV16 → 5MHz → 0.2초 = 1,000,000 (23비트 최대 8,388,607 이내).
3. 예상 소요 25분. 정답 `S12_P2_TouchTimerRGB`.
