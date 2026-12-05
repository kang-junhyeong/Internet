# SET03 정답 해설

> [자체] 모의시험 정답(자체 작성). 모든 스케치: 컴파일 성공(esp8266 3.1.2) / **실제 하드웨어 검증 필요**.

| 문제 | 스케치 폴더 | 보드 |
|---|---|---|
| 1 | `S03_P1_A_Gateway` | A 300 (요청) |
| 1 | `S03_P1_B_EndNode` | B 301 (DHT22 + TMP36) |
| 2 | `S03_P2_EdgeInterruptRGB` | 보드 1개 |

## 1. 배선표

### A (300)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |

### B (301)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| DHT22 VCC / DATA / GND | 3V3 / D7 / GND |
| TMP36 왼쪽 / 가운데 / 오른쪽 (평평한 면 보고) | 3V3 / A0 / GND |
| 온보드 LED | D4 (내장, 배선 없음) |

### 문제 2
| 부품 핀 | NodeMCU |
|---|---|
| 터치스위치 S / V / G | D4 / 3V3 / GND |
| RGB R / G / B (각 220Ω) | D1 / D2 / D3 |
| RGB 공통 | GND |

## 2. 예상 모니터 화면

### 문제 1
```
[A 모니터]                                   [B 모니터]
LoRa Ready !!                                LoRa Ready !!
> GET TEMP
[송신] GET TEMP                              [수신] GET TEMP (RSSI -42)
                                             [요청] GET TEMP → TEMP=24.5
[수신] TEMP=24.5 (RSSI -41)                  [송신] TEMP=24.5
온도: 24.5 C (왕복 830 ms)
> get all
[송신] GET ALL                               [수신] GET ALL (RSSI -42)
                                             [요청] GET ALL → ALL=24.5,40.1
[수신] ALL=24.5,40.1 (RSSI -41)              [송신] ALL=24.5,40.1
온도: 24.5 C / 습도: 40.1 % (왕복 870 ms)
> GET TMP36
...                                          [요청] GET TMP36 → TMP36=23.8
TMP36 온도: 23.8 C (왕복 800 ms)
> GET LIGHT
...                                          [요청] GET LIGHT → ERR=CMD
오류: 모르는 항목 (CMD)
> hello
형식 오류: GET TEMP|HUMI|ALL|TMP36
(B 전원 끔)
> GET TEMP
[송신] GET TEMP
[재전송] GET TEMP                            ← 3초 후
[송신] GET TEMP
[실패] 응답 없음                             ← 다시 3초 후
```

### 문제 2
```
COLOR: RED (기본)
입력: 1=FALLING 2=RISING 3=CHANGE 0=해제
1
MODE: FALLING
COLOR: GREEN (INT 1)     ← 터치할 때
COLOR: BLUE (INT 2)
2
MODE: RISING
COLOR: WHITE (INT 3)     ← 뗄 때
3
MODE: CHANGE
COLOR: OFF (INT 4)       ← 터치
COLOR: RED (INT 5)       ← 뗌
0
MODE: NONE (인터럽트 해제)
```

## 3. 자주 하는 실수
1. 교수님 원본 파싱(세 번째 콤마 기준)으로 `ALL=24.5,40.1` 을 받으면 `ALL=24.5` 만 남음 → **길이 필드 기반** 파싱.
2. 재전송 후 첫 응답이 늦게 와서 응답이 2번 출력 → `waiting` 플래그로 두 번째 무시.
3. 타임아웃을 `delay(3000)`으로 기다림 → 그동안 다른 입력/수신 처리 불가. `millis()` 비교로.
4. `GET TEMP` 비교를 대소문자 구분 → `get temp` 실패. `toUpperCase()`.
5. DHT22 NaN을 그대로 `String(nan)` 전송 → A에 `TEMP=nan`. 반드시 `isnan()` 검사.
6. 문제 2: `attachInterrupt(D4, ...)` 처럼 핀 번호를 그대로 넣지 말고 `digitalPinToInterrupt(D4)`.
7. 문제 2: 모드 변경 시 이전 attach를 `detachInterrupt` 하지 않아도 덮어쓰지만, 0(해제)에서는 반드시 detach.
8. 문제 2: ISR에 `IRAM_ATTR` 누락 → 실행 중 크래시 가능. ISR 공유 변수는 `volatile`.
9. 터치스위치는 **터치=LOW** (FALLING=터치). 과제 5주(상승 에지) 설명과 혼동 주의.
