# SET04 정답 해설

> [자체] 모의시험 정답(자체 작성). 모든 스케치: 컴파일 성공(esp8266 3.1.2) / **실제 하드웨어 검증 필요**.

| 문제 | 스케치 폴더 | 보드 |
|---|---|---|
| 1 | `S04_P1_A_Gateway` | A 401 (명령) |
| 1 | `S04_P1_B_EndNode` | B 402 (LED + RGB + 서보) |
| 2 | `S04_P2_NFCAccessRGB` | 보드 1개 |

## 1. 배선표

### A (401)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |

### B (402)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| LED (+) → 220Ω | D8 (GPIO15) |
| LED (−) | GND |
| RGB R / G / B (각 220Ω), 공통 | D1 / D2 / D3, GND |
| 서보 신호(주황) / 빨강 / 갈색 | D7 / VIN / GND |

※ D8은 부팅 시 LOW여야 함 — LED+저항을 GND로 연결하는 것은 문제없음. D3는 부팅 시 HIGH 필요 — 리셋 순간 RGB 파랑이 부팅을 방해하면 B를 D0로 옮기고(디지털만) 코드 `BLUE_PIN` 수정.

### 문제 2
| 부품 핀 | NodeMCU |
|---|---|
| RC522 SDA(SS) / SCK / MOSI / MISO / RST | D8 / D5 / D7 / D6 / D0 |
| RC522 3.3V / GND | 3V3 / GND (5V 금지) |
| RGB R / G / B, 공통 | D1 / D2 / D3, GND |

## 2. 예상 모니터 화면

### 문제 1
```
[A 모니터]                                    [B 모니터]
LoRa Ready !!                                 LoRa Ready !!
[A] 프레임 입력 예: ...                       [B] 프레임 대기 중
> !LED@ON#
[송신] !LED@ON#                               [수신] !LED@ON# (RSSI -40)
                                              [실행] LED ON (PWM 1023)
[수신] !ACK@LED# (RSSI -41)                   [송신] !ACK@LED#
[ACK] LED 실행 완료
> !RGB@GREEN#
...                                           [실행] RGB GREEN
[ACK] RGB 실행 완료
> !SERVO@45#
...                                           [실행] SERVO 45도
[ACK] SERVO 실행 완료
> !LEDPWM@2000#
[송신] !LEDPWM@2000#                          [수신] !LEDPWM@2000# (RSSI -40)
[수신] !ERR@RANGE# (RSSI -41)                 [송신] !ERR@RANGE#
[ERR] RANGE (범위 초과)
> !GET@STATE#
[수신] !STATE@LED=1023,RGB=GREEN,SERVO=45# (RSSI -41)
[STATE] LED=1023 RGB=GREEN SERVO=45
> LED ON
[형식 오류] !CMD@VAL# 형식으로 입력 (전송 안 함)
(B 끔) > !LED@OFF#
[송신] !LED@OFF#
[타임아웃] ACK 없음
```

### 문제 2
```
카드를 대세요 (명령: add / del / list)
UID : 97 70 5A D3
ACCESS GRANTED
UID : 0A 7F 03 D3
ACCESS DENIED (1/3)
UID : 0A 7F 03 D3
ACCESS DENIED (2/3)
UID : 0A 7F 03 D3
ACCESS DENIED (3/3)
ALARM!
add
[등록 대기] 등록할 카드를 대세요
UID : 0A 7F 03 D3
[등록 완료] 0A7F03D3 (총 3개)
list
[목록] 1) 97705AD3 2) 76F6E01F 3) 0A7F03D3 (총 3개)
```

## 3. 자주 하는 실수
1. 외부 LED를 교재대로 D5에 연결 → LoRa TX와 충돌. LED는 D8(또는 D7, 서보 없을 때).
2. `digitalWrite` 와 `analogWrite` 를 섞어 쓰면 PWM 정지/잔상 혼동 → ON/OFF도 `analogWrite(1023/0)`.
3. `analogWriteRange(1023)` 누락 → 코어 3.x 에서 `!LEDPWM@512#` 가 최대 밝기.
4. 프레임 파싱: `indexOf('@')` 결과 검사 없이 substring → `!LED#` 같은 입력에서 엉뚱한 명령 실행.
5. 숫자 값 검사 없이 `toInt()` → `!SERVO@abc#` 가 0도로 실행됨. 숫자인지 먼저 검사.
6. 서보 `attach(13)` 만 쓰면 펄스 폭 기본값(544~2400) → 강의는 `attach(13,500,2400)`.
7. 문제 2: UID를 `String(b, HEX)` 로만 만들면 0x0A → "A" (0 채움 누락) → 등록 비교 실패.
8. 문제 2: `PICC_HaltA()` 누락 → 같은 카드가 계속 인식될 수 있음.
9. 문제 2: 등록 목록은 RAM에만 저장 → 리셋하면 코드에 적은 목록으로 돌아감(정상).
