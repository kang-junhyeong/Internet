# SET09 정답 해설 — [자체] 모의시험 정답(자체 작성)

| 문제 | 스케치 폴더 | 보드 | 주소 | 컴파일 |
|---|---|---|---|---|
| 1 | `S09_P1_A_Gateway` | A (터치 인터럽트 + PWM LED) | 116 | 컴파일 성공 (esp8266 3.1.2) |
| 1 | `S09_P1_B_EndNode` | B (RGB + 가변저항) | 115 | 컴파일 성공 |
| 2 | `S09_P2_Timer1Stopwatch` | 단독 | – | 컴파일 성공 |

검증 상태: 모두 **실제 하드웨어 검증 필요**.

## 1. 배선

### 문제1 보드 A (116)
| 부품 | 연결 |
|---|---|
| RYLR896 | VDD-3V3, GND-GND, TXD-D6, RXD-D5 |
| 터치스위치 | S-D4, V-3V3, G-GND |
| LED | (+)-220Ω-**D7**, (-)-GND |

### 문제1 보드 B (115)
| 부품 | 연결 |
|---|---|
| RYLR896 | VDD-3V3, GND-GND, TXD-D6, RXD-D5 |
| RGB LED | R-220Ω-D1, G-220Ω-D2, B-220Ω-D3, 공통(긴 다리)-GND |
| 가변저항 | 가운데-A0, 양끝-3V3 / GND |

### 문제2
| 터치스위치 | S-D4, V-3V3, G-GND |
|---|---|

## 2. 예상 화면 (문제1)
```
[A 모니터 116]                                [B 모니터 115]
LoRa Ready !!                                  LoRa Ready !!
A 준비: ...                                    B 준비: ...
                                               POT 340 (변화 감지)          ← 부팅 직후 1회
[수신] @POT#340! (RSSI -40) → LED PWM 340 (33%)  [송신] @POT#340!
터치 #1
[송신] @TOUCH#1!                               [수신] @TOUCH#1! (RSSI -41) → RGB RED
[수신] @RGB#RED! (RSSI -40) → B 색 = RED       [송신] @RGB#RED!
터치 #2
[송신] @TOUCH#2!                               [수신] @TOUCH#2! (RSSI -41) → RGB GREEN
[수신] @RGB#GREEN! (RSSI -40) → B 색 = GREEN   [송신] @RGB#GREEN!
                                               POT 1023 (변화 감지)
[수신] @POT#1023! (RSSI -40) → LED PWM 1023 (100%) [송신] @POT#1023!
> RESET → 터치 횟수 0
[송신] @TOUCH#0!                               [수신] @TOUCH#0! (RSSI -41) → RGB OFF
[수신] @RGB#OFF! (RSSI -40) → B 색 = OFF       [송신] @RGB#OFF!
```

## 3. 예상 화면 (문제2)
```
스톱워치 준비. 터치 = 시작/정지, 시리얼 LAP / RESET
▶ 시작 (00:00.00부터)
경과 00:01
경과 00:02
> LAP → LAP 1 : 00:02.47
경과 00:03
경과 00:04
■ 정지 00:04.12
> RESET → 00:00.00 초기화
```

## 4. 핵심 포인트
- ISR 에서는 `touchFlag = true` 만. LoRa 송신(`Serial2.print` + `delay(300)`)은 loop 에서.
- 디바운스: ISR 안 `millis()` 비교 (200ms) — `delay()` 금지.
- 양방향 동시: 두 보드 모두 loop 에서 `loraReceive()` 를 계속 돌리고, 자기 이벤트가 있을 때만 `loraSend()`.
  LoRa 는 반이중이라 **정확히 같은 순간** 두 쪽이 보내면 둘 다 못 받을 수 있음 → 값이 절대값(n, POT)이라 다음 메시지로 자동 복구.
- 가변저항 송신 조건: `abs(v - lastPotSent) >= 30` **그리고** 0.5초 경과 → 노이즈로 계속 보내는 것 방지.
- 문제2: Timer1 정지 `timer1_disable()`, 재시작 `timer1_enable(...)` + `timer1_write(50000)`. countMS 는 유지 → 이어서 측정.
- `countMS` 초기화는 `noInterrupts()/interrupts()` 사이에서.

## 5. 자주 하는 실수
1. A 의 LED 를 D5 에 연결 (LoRa TX 와 충돌).
2. `analogWriteRange(1023)` 누락 → 코어 3.x 에서 512 이상이 모두 최대 밝기.
3. ISR 에 `IRAM_ATTR` 누락 → 부팅 직후 리셋 반복.
4. B 가 가변저항 값을 100ms 마다 무조건 송신 → LoRa 가 바빠 TOUCH 를 못 받음.
5. 터치스위치 극성: 터치 = LOW → FALLING. 반대로 하면 손을 뗄 때 동작.
6. Timer1 tick 계산 실수 (DIV16 → 5MHz; 10ms = 50000). DIV256 이면 312.5kHz.
7. `sprintf("%02lu")` 에 int 를 넘기면 쓰레기 값 — unsigned long 으로 통일.
