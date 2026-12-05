# SET07 정답 해설 — [자체] 모의시험 정답(자체 작성)

| 문제 | 스케치 폴더 | 보드 | 주소 | 컴파일 |
|---|---|---|---|---|
| 1 | `S07_P1_A_Gateway` | A (식 입력·LCD) | 116 | 컴파일 성공 (esp8266 3.1.2) |
| 1 | `S07_P1_B_EndNode` | B (계산) | 115 | 컴파일 성공 |
| 2 | `S07_P2_PIR_TickerLCD` | 단독 | – | 컴파일 성공 |

검증 상태: 모두 **실제 하드웨어 검증 필요** (보드 미연결 상태에서 컴파일만 확인).

## 1. 배선

### 문제1 보드 A (116)
| 부품 | 부품 핀 | NodeMCU |
|---|---|---|
| RYLR896 | VDD / GND | 3V3 / GND (5V 금지) |
| RYLR896 | TXD / RXD | **D6**(GPIO12) / **D5**(GPIO14) |
| I2C LCD | VCC / GND | VIN(5V) / GND |
| I2C LCD | SCL / SDA | D1 / D2 |

### 문제1 보드 B (115)
| RYLR896 | VDD-3V3, GND-GND, TXD-D6, RXD-D5 |
|---|---|

### 문제2 (단독)
| 부품 | 연결 |
|---|---|
| PIR SEN0171 | OUT-D4, VCC-VIN(5V), GND-GND |
| LED | (+)-220Ω-D5, (-)-GND |
| I2C LCD | SCL-D1, SDA-D2, VCC-VIN, GND-GND |

## 2. 예상 화면 (문제1, 창 2개)
```
[A 모니터 116]                              [B 모니터 115]
+OK ... LoRa Ready !!                        +OK ... LoRa Ready !!
계산식(예: 12+34, -3*2, 7/2) 또는 HIST ...    계산 노드(B) 대기 중. (B 모니터 CLR = 누적 횟수 0)
> 12+34
[송신] @CALC#12+34!                          [수신] @CALC#12+34! (RSSI -40)
                                             계산: 12 + 34 = 46   (누적 1회)
[수신] @RES#46! (RSSI -41)                   [송신] @RES#46!
결과: 12+34 = 46
> 7/2
[송신] @CALC#7/2!                            [수신] @CALC#7/2! (RSSI -40)
                                             계산: 7 / 2 = 3.50   (누적 2회)
[수신] @RES#3.50! (RSSI -41)                 [송신] @RES#3.50!
결과: 7/2 = 3.50
> 7/0
[송신] @CALC#7/0!                            [수신] @CALC#7/0! (RSSI -40)
                                             오류: DIV0 (7/0)
[수신] @ERR#DIV0! (RSSI -41)                 [송신] @ERR#DIV0!
오류: 0으로 나눌 수 없음 (DIV0)
> HIST
[송신] @HIST#?!                              [수신] @HIST#?! (RSSI -40)
                                             누적 계산 횟수 요청 → 2
[수신] @CNT#2! (RSSI -41)                    [송신] @CNT#2!
누적 계산 횟수: 2
```
A LCD: `12+34` / `= 46` → `7/2` / `= 3.50` → `7/0` / `ERR: DIV0` → `HIST` / `Count: 2`

## 3. 예상 화면 (문제2)
```
PIR + Ticker 준비 (유지 10초). 시리얼 "T n" 으로 유지 시간 변경     LCD: PIR Ready / LED OFF
움직임 감지!!! (1회) → LED ON, 10초                                LCD: MOTION #1 / LED ON  10s
남은 시간 : 9  ...  남은 시간 : 1                                   LCD: LED ON   9s ...
남은 시간 : 0
→ LED OFF                                                          LCD: MOTION #1 / LED OFF
> T 5   (입력)  → 유지 시간 5초로 변경
```

## 4. 핵심 코드 포인트
- B `findOperator()` 는 i=1부터, **앞 글자가 숫자일 때만** 연산자로 인정 → `-3*-2`, `5--2` 처리.
- 계산 횟수는 B가 관리 (A가 세면 B의 오류 판정과 어긋남). `HIST` 의 값 `?` 는 의미 없는 자리채움.
- A 프레임 해석은 `parseFrame()` → `frameCmd`(RES/ERR/CNT) 로 분기.
- 문제2: ISR → `motionFlag`, Ticker → `tickFlag`, **LCD/Serial 은 loop 에서만**.

## 5. 자주 하는 실수
1. LoRa TXD↔RXD 를 교차하지 않음 (모듈 **TXD → D6**, RXD → D5).
2. 두 보드 NETWORKID/BAND/PARAMETER 불일치 → 수신 안 됨.
3. `readStringUntil('\n')` 후 `trim()` 누락 → `"12+34\r"` 로 FORMAT 오류.
4. 교수님 원본처럼 콤마 3개로 +RCV 파싱 → 데이터에 콤마 들어가면 잘림 (이 문제는 콤마 없음이라 무관하지만 습관화).
5. 정수 나눗셈 `7/2 = 3` 으로 출력 → `toDouble()` 사용.
6. 문제2에서 ISR 안 `Serial.println()`/`lcd.print()` → WDT 리셋/멈춤.
7. 문제2 업로드 후 부팅이 안 되면 PIR OUT(D4) 을 잠시 빼고 RST.
8. LCD 가 안 나오면 0x3F 로 변경, 백라이트 가변저항(파란 나사) 조정.
