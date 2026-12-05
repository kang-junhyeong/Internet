# SET06 정답 해설

> [자체] 모의시험 정답(자체 작성). 모든 스케치: 컴파일 성공(esp8266 3.1.2) / **실제 하드웨어 검증 필요**.

| 문제 | 스케치 폴더 | 보드 |
|---|---|---|
| 1 | `S06_P1_A_UARTCalc` | A (요청) |
| 1 | `S06_P1_B_UARTCalc` | B (계산) |
| 2 | `S06_P2_BTFrameLCD` | 보드 1개 + 스마트폰 |
| 3 | `S06_P3_A_LoRaChat` | A 601 |
| 3 | `S06_P3_B_LoRaChat` | B 602 (주소만 다른 같은 코드) |

## 1. 배선표

### 문제 1 (보드 간 유선)
| A 보드 | 연결 | B 보드 |
|---|---|---|
| D7 (GPIO13, TX) | → | D6 (GPIO12, RX) |
| D6 (GPIO12, RX) | ← | D7 (GPIO13, TX) |
| GND | ─ | GND |
| (온보드 LED D4) | | (온보드 LED D4 — 계산 성공 표시) |

### 문제 2
| 부품 핀 | NodeMCU |
|---|---|
| HC-06 VCC / GND | VIN(5V) / GND |
| HC-06 TXD / RXD | D6 / D7 |
| LED (+) → 220Ω / (−) | D5 / GND |
| DHT22 VCC / DATA / GND | 3V3 / D3 / GND |
| LCD SCL / SDA / VCC / GND | D1 / D2 / VIN / GND |

### 문제 3 (A·B 동일)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| LCD SCL / SDA / VCC / GND | D1 / D2 / VIN / GND |

## 2. 예상 모니터 화면

### 문제 1
```
[A 모니터]                                [B 모니터]
[A] 계산식 입력 ... / ping                [B] 계산 노드 대기 중
> 12+34
[송신] @CALC#12+34!                       [수신] @CALC#12+34!
                                          계산: 12 + 34 = 46
[수신] @RES#46!                           [송신] @RES#46!
결과: 12+34 = 46
> -2.5*4
[송신] @CALC#-2.5*4!                      [수신] @CALC#-2.5*4!
                                          계산: -2.5 * 4 = -10.00
[수신] @RES#-10.00!                       [송신] @RES#-10.00!
결과: -2.5*4 = -10.00
> 7/0
[송신] @CALC#7/0!                         [수신] @CALC#7/0!
                                          계산 오류: DIV0
[수신] @ERR#DIV0!                         [송신] @ERR#DIV0!
오류: DIV0
> ping
[송신] @PING#0!                           [수신] @PING#0!
[수신] @PONG#0!                           [송신] @PONG#0!
링크 정상
(선 뽑음) > 1+1
[송신] @CALC#1+1!
응답 없음
```

### 문제 2
```
프레임 입력 (예: ...)
!LED@ON#
[SERIAL] !LED@ON#                          LCD: "SENSOR: LED"     / "VALUE : ON"
!LEDPWM@300#
[SERIAL] !LEDPWM@300#                      LCD: "SENSOR: LEDPWM"  / "VALUE : 300"
[BT] !GET@dhtTEMP#                         (폰에서 보냄)
[응답→BT] !dhtTEMP@24.5#                   LCD: "SENSOR: dhtTEMP" / "VALUE : 24.5°C"
!GET@ALL#
[SERIAL] !GET@ALL#
!ALL@24.5,40.1#
[응답→SERIAL] !ALL@24.5,40.1#
!LCD@HELLO#
[SERIAL] !LCD@HELLO#                       LCD: "SENSOR: LCD"     / "HELLO"
LED@ON
!ERR@FRAME#
[응답→SERIAL] !ERR@FRAME#
```
(폰 앱 화면: `!dhtTEMP@24.5#`)

### 문제 3
```
[A 모니터]                                         [B 모니터]
LoRa Ready !!                                      LoRa Ready !!
문장을 입력하세요 (/clear, /stat)                  문장을 입력하세요 (/clear, /stat)
hello
[TX #1] hello                                      [RX #1] hello (RSSI -45, SNR 9)
                                                   (B LCD: "TX:0 RX:1 -45" / "hello")
                                                   ping
[RX #1] ping (RSSI -44, SNR 10)                    [TX #1] ping
[TX #2] pong (자동 응답)                           [RX #2] pong (RSSI -46, SNR 9)
/stat
TX=2 RX=1 마지막 RSSI=-44
/clear
카운터 초기화                                      (A LCD: "TX:0 RX:0" / 빈 줄)
```

## 3. 자주 하는 실수
1. 문제 1: TX→TX, RX→RX로 연결(교차 안 함) 또는 **GND 공통 누락** → 아무것도 안 옴/깨진 글자.
2. 문제 1: 두 보드의 링크 속도 불일치(9600 vs 115200) → 깨진 글자.
3. 문제 1: 프레임을 `readStringUntil('\n')` 로만 받으면 송신 측이 줄바꿈 없이 보낼 때 1초 대기 → `@`~`!` 문자 단위 수집.
4. 문제 1: SoftwareSerial 객체를 `Serial1`/`Serial2`처럼 하드웨어 이름과 혼동 — ESP8266 `Serial1`은 TX 전용(GPIO2). 문제 지정 이름 `Serial3` 사용.
5. 문제 2: HC-06 속도가 아직 9600인데 코드가 57600 → 폰에서 보낸 글자가 깨짐. `CH13_X01`로 `AT+BAUD7` 먼저.
6. 문제 2: DHT22를 교재대로 D7에 연결 → HC-06 TX와 충돌. D3(또는 D4)로. D0(GPIO16)은 INPUT_PULLUP 미지원이라 DHT 불가 (검수 수정).
7. 문제 2: `°` 를 문자열에 직접 넣으면 LCD에 이상한 글자 → `lcd.print((char)223)`.
8. 문제 2: 폰 앱이 줄바꿈을 붙여 보내도 `!`~`#` 수집 방식이면 무관.
9. 문제 3: A·B 주소를 바꾸지 않고 같은 코드를 둘 다 업로드 → 자기 자신에게 보냄(수신 없음). B는 `MY_ADDRESS 602 / PEER_ADDRESS 601`.
10. 문제 3: ping 자동응답 조건을 `indexOf("ping")` 으로 하면 상대도 자동응답 코드일 때 "pong"에는 안 걸리지만 "ping pong" 같은 문장에 걸림 → 정확히 일치(`==`)로 비교.
11. 문제 3: 수신 문장 끝 `\r` 미제거 → LCD에 이상한 문자 1개. `trim()`.
