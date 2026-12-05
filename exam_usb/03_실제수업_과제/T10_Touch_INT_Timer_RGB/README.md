# T10 — 과제 10주 : 터치 스위치 HW 인터럽트 + 타이머 인터럽트(0.2초) + 3색 LED 순차 제어 + MQTT 모니터링 (1)

분류: **[자체] 과제 해답(자체 작성)** — 교수님 해답 코드 없음. "ISR은 플래그만 → loop에서 발행" 구조는 CH09-07(MQTT PIR Ticker), intCount 누적 후 색 변경은 CH09-05(RGB Ticker 100ms), 터치 인터럽트는 CH08-06, timer1 은 CH09-03 을 따름.

## 1. 원본 문제 요구사항 (survey/TASKS.md 10.png 전사 인용)
> - 제목: **과제 10주 : 터치 스위치 입력 하드웨어 인터럽트, 타이머 인터럽트 처리 및 3색 LED 제어와 MQTT 통신을 통한 모니터링 (1)**
> - • 터치스위치, RGB LED 센서 이용
> - • 터치 스위치 상태는 하강에지(터치할 때)와 상승에지(터치 뗄 때)에서 하드웨어 인터럽트 발생
> - • 터치가 있는 동안 하드웨어 타이머 인터럽트를 이용하여 1초 간격으로 RGB LED 제어 (**타이머 인터럽트는 0.2초 간격으로 인터럽트 발생**)
> - • MQTT 통신을 통해 MQTT 앱(클라이언트)에 색을 모니터링
>   - MQTT 앱(클라이언트) 과 NodeMCU(클라이언트) 에서 사용하는 토픽을 설정
>   - Text Log 판넬에 RGB LED의 색이 표시 되도록 함
> - [박스]
>   - • LED 소리 순차 제어 (원문 그대로 "소리" — "색"의 오타로 추정)
>   - RED → GREEN → BLUE → 꺼짐 → RED •••
>   - • 터치입력이 없거나 떼면 바로 LED 꺼짐

## 2. 해석 (불명확한 점 해결)
- 하강·상승 에지 둘 다 → `attachInterrupt(D4, touchChange, CHANGE)`. ISR 안에서 `digitalRead` 로 터치/뗌 판별.
- **터치 = LOW**(원문 "터치할 때 하강에지", 교재 IM120710023 모듈과 동일). 반대 모듈이면 `TOUCH_ACTIVE_LOW = false`.
- 타이머 0.2초(`TIMER_MS=200`) × 5회(`TICKS_PER_STEP=5`) = 1초마다 다음 색. 순서 `colorOrder = {1,2,3,0}` = RED→GREEN→BLUE→꺼짐.
- **터치 즉시 RED** 켜짐 (1초 뒤부터 GREEN …). 1초 뒤 첫 색을 원하면 `START_IMMEDIATE = false`.
- **다시 터치하면 RED 부터** 새로 시작.
- 떼면 **ISR 안에서 즉시** LED 3개 LOW(“바로 꺼짐” 보장, digitalWrite 는 IRAM 함수라 ISR 사용 가능) → loop 에서 타이머 정지(`timer2.detach()`) + "꺼짐(터치 해제)" 발행.
- MQTT 발행·Serial 출력은 ISR 에서 금지 → `volatile` 플래그로 loop 에서 처리. 뗀 직후 늦게 온 색 변경 플래그는 `touchActive` 검사로 무시.
- "하드웨어 타이머": 강의 10주 MQTT 예제가 **Ticker** 를 쓰므로 기본판은 Ticker. 진짜 하드웨어 timer1 이 필요하면 **T10_X2** (`timer1_write(ms×5000)`, TIM_DIV16).
- "LED 소리 순차 제어" = "색" 오타로 해석(부저 없음).

## 3. 회로 연결표
| 장치 | NodeMCU 핀 | 비고 |
|---|---|---|
| 터치스위치 S | D4 (GPIO2) | V-3V3, G-GND. 리셋/부팅 중 터치 금지 |
| RGB R / G / B | D1 (GPIO5) / D2 (GPIO4) / D3 (GPIO0) | 각 220Ω, 공통 캐소드 GND |
| (X1) PIR OUT | D4 (GPIO2) | VCC 5V(Vin) |
| (LoRa판) RYLR896 TXD / RXD | D6 / D5 | VDD 3V3 |

## 4. MQTT 앱(대시보드) 설정 — T10_A_MQTT_Original
| 판넬 | 토픽 | 설정 |
|---|---|---|
| Text Log | `nodeMCU/ledColor` (구독) | 표시 값: RED / GREEN / BLUE / 꺼짐 / 꺼짐(터치 해제) |
브로커 test.mosquitto.org:1883.

## 5. 입력 / 예상 출력 예시 (터치 3.5초 유지 후 뗌)
| 시각 | 이벤트 | LED | Text Log |
|---|---|---|---|
| 0.0 s | 터치(하강 에지) → 타이머 시작 | RED | RED |
| 1.0 s | 타이머 5회 | GREEN | GREEN |
| 2.0 s | 타이머 10회 | BLUE | BLUE |
| 3.0 s | 타이머 15회 | 꺼짐 | 꺼짐 |
| 3.5 s | 뗌(상승 에지) → 즉시 꺼짐, 타이머 정지 | 꺼짐 | 꺼짐(터치 해제) |
| 다시 터치 | | RED | RED |

## 6. 시험에서 바뀔 수 있는 조건 → 수정 위치
| 조건 | 수정 위치 |
|---|---|
| 타이머 주기 (예 0.1초) | `[시험 수정 구간]` `TIMER_MS` (X2: `period` 명령/`timerMs`) |
| 색 변경 간격 (예 2초) | `TICKS_PER_STEP` (= 간격 ÷ TIMER_MS) |
| 색 순서 (예 BLUE→GREEN→RED→꺼짐, 백색 추가) | `colorOrder[]`, `ORDER_LEN` (번호: 0꺼짐 1R 2G 3B 4W) / X2 `order 3210` |
| 터치 즉시 vs 1초 뒤 첫 색 | `START_IMMEDIATE` |
| 터치 극성 반대 | `TOUCH_ACTIVE_LOW = false` |
| 떼도 계속 / 다시 터치하면 정지(토글) | `touchChange()` 의 뗌 분기 제거 + 터치 분기에서 `touchActive = !touchActive` |
| 진짜 하드웨어 타이머 | **T10_X2_Serial_HWTimer1_Config** |
| PIR 로 교체 | **T10_X1_Serial_PIR** (`PIR_ACTIVE_HIGH`) |
| MQTT 없이 | **T10_B_Serial** (`SHOW_TICK=true` 로 0.2초 틱 확인) |
| LoRa 로 색 모니터링 | **T10_C_LoRa_A_Gateway + T10_C_LoRa_B_EndNode** |
| 터치는 A 보드, LED 는 B 보드 | **T10_X3_LoRaSplit_A_Gateway + T10_X3_LoRaSplit_B_EndNode** |
| 토픽 | T10_A `outTopicLedColor` |

## 7. 예상 응용 문제와 응용 코드
| 응용 문제 | 응용 코드 |
|---|---|
| "색 변화를 LoRa 로 게이트웨이에 보내 표시" | T10_C_LoRa_A_Gateway / T10_C_LoRa_B_EndNode |
| "게이트웨이의 터치로 엔드노드 RGB 를 인터럽트·타이머 제어" (과제 14주 결합형) | T10_X3_LoRaSplit_A_Gateway / T10_X3_LoRaSplit_B_EndNode |
| "PIR 감지 중에만 색 순환" | T10_X1_Serial_PIR |
| "timer1 하드웨어 타이머로 / 주기·순서를 바꿔서" | T10_X2_Serial_HWTimer1_Config |
| "MQTT 없이 시리얼 모니터에 색 출력" | T10_B_Serial |

## 8. LoRa 쌍 표
| A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 (A→B / B→A) | 시리얼 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|
| T10_C_LoRa_A_Gateway | T10_C_LoRa_B_EndNode | 116 | 115 | `STATUS` / `@COLOR#RED!`·`GREEN`·`BLUE`·`OFF`·`RELEASE`, `@ERR#UNKNOWN!` | 새 줄 | A: RYLR896 / B: RYLR896 + 터치 + RGB |
| T10_X3_LoRaSplit_A_Gateway | T10_X3_LoRaSplit_B_EndNode | 116 | 115 | `TOUCH` / `RELEASE` (→ REPORT=true 일 때 `@COLOR#..!`) | 새 줄 | A: RYLR896 + 터치 / B: RYLR896 + RGB |
- A/B 대조 완료: 색 코드 OFF/RED/GREEN/BLUE/WHITE/RELEASE ↔ A `logName()` 일치, X3 메시지 상수 `MSG_TOUCH`/`MSG_RELEASE` 양쪽 동일("TOUCH"/"RELEASE", B는 대소문자 무시).
- C판 B: LoRa 송신 300ms 대기 중에도 LED 끄기는 ISR 에서 즉시 처리. X3: "떼면 바로 꺼짐"이 LoRa 전송 시간(수백 ms)만큼 늦어짐 → 답안에 명시.

## 9. 스케치 목록
| 폴더 | 버전 | 인터넷 필요 | 컴파일 |
|---|---|---|---|
| T10_A_MQTT_Original | 원문 그대로 MQTT판 (Ticker) | **필요 — 시험장 실행 불가** | 성공 (esp8266 3.1.2) |
| T10_B_Serial | 시리얼 출력판 | 불필요 | 성공 |
| T10_C_LoRa_A_Gateway | LoRa A(116) 색 모니터 | 불필요 | 성공 |
| T10_C_LoRa_B_EndNode | LoRa B(115) 터치+RGB+타이머 | 불필요 | 성공 |
| T10_X1_Serial_PIR | 응용: PIR 감지 중 순환 | 불필요 | 성공 |
| T10_X2_Serial_HWTimer1_Config | 응용: timer1 + 주기/순서 변경 | 불필요 | 성공 |
| T10_X3_LoRaSplit_A_Gateway | 응용: A 터치 → LoRa | 불필요 | 성공 |
| T10_X3_LoRaSplit_B_EndNode | 응용: B RGB+Ticker | 불필요 | 성공 |

검증 상태: 모두 컴파일 성공, **실제 하드웨어 검증 필요**.
