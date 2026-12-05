# SET02 정답 해설

> [자체] 모의시험 정답(자체 작성). 모든 스케치: 컴파일 성공(esp8266 3.1.2) / **실제 하드웨어 검증 필요**.

| 문제 | 스케치 폴더 | 보드 |
|---|---|---|
| 1 | `S02_P1_A_Gateway` | 게이트웨이 2002 (터치) |
| 1 | `S02_P1_B_EndNode` | 엔드노드 2001 (LCD + RGB) |
| 2 | `S02_P2_TickerDHT22LCD` | 보드 1개 |

## 1. 배선표

### 게이트웨이 (2002)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| 터치스위치 S / V / G | D4 / 3V3 / GND |

### 엔드노드 (2001)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| LCD SCL / SDA / VCC / GND | D1 / D2 / VIN / GND |
| RGB R / G / B (각 220Ω) | D7 / D8 / D3 |
| RGB 공통(긴 다리) | GND (캐소드 공통) |

### 문제 2
| 부품 핀 | NodeMCU |
|---|---|
| DHT22 VCC / DATA / GND | 3V3 / D7 / GND |
| LCD SCL / SDA / VCC / GND | D1 / D2 / VIN / GND |

## 2. 예상 모니터 화면

### 문제 1
```
[게이트웨이 모니터]                         [엔드노드 모니터]
LoRa Ready !!                               LoRa Ready !!
[GW] 터치하면 COUNT 전송, ...               COUNT=0 COLOR=OFF
                                            [EN] 대기 중. reset 입력 시 초기화
(터치)
[TOUCH] COUNT=1
[송신] COUNT=1                              [수신] COUNT=1 (RSSI -38)
                                            COUNT=1 COLOR=RED        (LCD "COUNT: 1"/"COLOR: RED")
[수신] ACK=1 (RSSI -39)                     [송신] ACK=1
[ACK] 1
(터치 3번 더)  ... COUNT=4 → EN: COUNT=4 COLOR=WHITE
                                            reset
                                            [RESET] by EndNode
                                            COUNT=0 COLOR=OFF
[수신] RESET (RSSI -40)                     [송신] RESET
[RESET] by EndNode (COUNT=0)
reset
[RESET] by Gateway (COUNT=0)
[송신] RESET                                [수신] RESET (RSSI -39)
                                            [RESET] by Gateway
                                            COUNT=0 COLOR=OFF
(엔드노드 전원 끔, 터치)
[TOUCH] COUNT=1
[송신] COUNT=1
NO ACK
```

### 문제 2
```
명령: stop / start / P n (n=1~60초)
[1] T=24.5C H=40.1%
[2] T=24.6C H=40.0%          ← 3초 간격
P 5
주기 변경: 5초
stop
측정 정지
start
측정 시작 (주기 5초)
P 0
범위 오류: 1~60
[7] DHT22 읽기 실패           (DATA 선 뽑았을 때)
```
LCD: 1행 `T:24.5C H:40.1%` / 2행 `N:2 P:3s` (정지 시 `STOP N:6`)

## 3. 자주 하는 실수
1. 엔드노드 RGB를 교재 핀(D1/D2/D3)에 그대로 연결 → LCD(I2C)와 충돌. **R=D7, G=D8, B=D3**.
2. 터치 에지 검출 없이 `digitalRead()==LOW` 만 검사 → 누르고 있는 동안 카운트가 계속 증가.
3. `reset` 비교 시 `trim()` 누락 → `"reset\r"` 이라 일치 안 함 ("Both NL & CR" 사용 시).
4. 엔드노드가 GW의 `RESET`에 다시 `RESET`으로 회신 → 무한 핑퐁.
5. 카운트 문자열 파싱: `rx.substring(6).toInt()` — 접두어 길이(`COUNT=` 6글자) 틀리면 0.
6. ACK를 받기 전에 다음 터치를 해도 송신은 해야 함 (대기 플래그로 막지 말 것).
7. 문제 2: Ticker 콜백 안에서 `dht.read...()`/`Serial.print`/`lcd.print` 호출 → WDT 리셋 가능. 플래그만 세운다.
8. 문제 2: `P 5` 후 detach 없이 attach만 해도 동작은 하지만, 정지 상태에서 attach 하면 `stop`이 무시됨 → `running` 플래그 확인.
9. DHT22는 2초 이상 간격 필요 — 주기 1초로 바꾸면 NaN이 섞일 수 있음(정상).
