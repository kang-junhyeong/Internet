# 07_인터럽트_타이머 — LoRa + 하드웨어 인터럽트 / Ticker / Timer1

> 분류: 모두 **[자체]** (교재 8장 인터럽트·9장 타이머·14장 LoRa를 이 USB용으로 결합한 코드, 교재 원본 아님)
> 공통 규격: `../LORA_PROTOCOL.md` (주소 A=116 / B=115, NETWORK_ID 6, 공통 코드 블록, 프레임 `@CMD#VAL!`)
> 컴파일: 12개 모두 **컴파일 성공** (esp8266 3.1.2, nodemcuv2) / 실제 하드웨어 검증 필요

## 쌍 표

| # | A 스케치 (게이트웨이 116) | B 스케치 (엔드노드 115) | 메시지 형식 (A→B / B→A) | 줄끝 | 필요 부품 |
|---|---|---|---|---|---|
| 1 | `L07_01_IntSend_A_Gateway` | `L07_01_IntSend_B_EndNode` | `@INT#n!` / (없음) | 새 줄 | A: 터치/버튼/PIR(D4) · B: 온보드 LED |
| 2 | `L07_02_TickerSend_A_Gateway` | `L07_02_TickerSend_B_EndNode` | (없음) / `@CNT#n,가변저항!` | 새 줄 | B: (선택) 가변저항 A0 |
| 3 | `L07_03_Timer1Send_A_Gateway` | `L07_03_Timer1Send_B_EndNode` | (없음) / `@T1#n,경과초!` | 새 줄 | 없음 (B 온보드 LED 1초 깜빡임) |
| 4 | `L07_04_RemoteTimer_A_Gateway` | `L07_04_RemoteTimer_B_EndNode` | `@PERIOD#5!` `@STOP#0!` `@START#0!` / `@TICK#n,주기!` `@ACK#PERIOD=5!` `@ACK#STOP!` `@ACK#START!` `@ERR#PERIOD!` `@ERR#CMD!` | 새 줄 | 없음 (B 온보드 LED) |
| 5 | `L07_05_IntTimerRGB_A_Gateway` | `L07_05_IntTimerRGB_B_EndNode` | `@RGB#START!` `@RGB#STOP!` / `@ACK#START!` `@ACK#STOP!` `@COLOR#RED/GREEN/BLUE/OFF!` | 새 줄 | A: 터치(D4) · B: RGB(D1/D2/D3) |
| 6 | `L07_06_IntCountLCD_A_Gateway` | `L07_06_IntCountLCD_B_EndNode` | `@INT#n!` `@ACK#RESET!` / `@RESET#0!` | 새 줄 | A: 터치(D4) · B: I2C LCD(D1/D2, 0x27) |

LoRa 배선(모든 보드 공통): RYLR896 VDD-3V3, GND-GND, **TXD-D6(GPIO12), RXD-D5(GPIO14)**.

## 어떤 문제에 쓰나

| # | 이런 문제가 나오면 | 핵심 |
|---|---|---|
| 1 | "터치(또는 PIR/버튼)할 때마다 상대 보드로 전송", "인터럽트 모드를 RISING/FALLING/CHANGE로" | `INT_MODE` 한 줄 수정. ISR은 카운트+플래그, LoRa 송신은 loop |
| 2 | "N초마다 센서값/카운터를 LoRa로 보내라", "수신 간격·RSSI 표시" | `timer2.attach(SEND_SEC, sendTick)` + 플래그. 수신측이 간격·누락 계산 |
| 3 | "하드웨어 타이머(Timer1)로 주기 전송", "timer1_write 값 계산" | `TIM_DIV16` + `5000000` = 1초 (주석에 DIV1/16/256 계산표). **Timer1 쓰면 analogWrite/Servo 금지** |
| 4 | "게이트웨이에서 엔드노드 타이머 주기를 바꿔라/멈춰라" | `detach()` → `attach(새 주기)`, ACK + 3초 타임아웃 1회 재전송 |
| 5 | **과제 10주를 LoRa로**: "터치하는 동안 원격 RGB가 1초마다 색 변경(0.2초 타이머), 떼면 꺼짐" | A: CHANGE 인터럽트 → loop에서 `digitalRead`로 하강/상승 판정 · B: `attach_ms(200)` 5회=1초, `RGBLED_Display()` |
| 6 | "인터럽트 횟수를 상대 보드 LCD에 표시", "엔드노드에서 reset" | 과제 14주와 같은 구조를 프레임 형식으로 (평문 과제판은 `08_종합제어/L08_07`) |

## 인터럽트·타이머 규칙 (모든 스케치 공통)
- ISR/Ticker 콜백: `void IRAM_ATTR 함수()` (강의판 `ICACHE_RAM_ATTR`는 같은 의미의 옛 이름), 공유 변수는 `volatile`.
- **ISR 안에서 Serial 출력, LoRa 송신(`loraSend`), `delay` 금지** → 플래그만 세우고 loop에서 처리. (교재 실험 8-2·9-2·9-3은 ISR에서 Serial 출력 — 시험 코드에서는 따라 하지 말 것)
- ISR과 같이 쓰는 카운트를 loop에서 0으로 만들 때는 `noInterrupts(); ... interrupts();`.
- 디바운스: ISR에서 `millis()` 비교(200ms). 터치센서는 채터링이 거의 없지만 버튼이면 필요.
- LoRa는 **반이중** — 한쪽이 송신 중일 때 온 프레임은 잃을 수 있음. 그래서 4·5번은 ACK/재전송 사용, 주기는 2초 이상 권장.
- 터치센서(IM120710023): 터치 없으면 HIGH, 터치하면 LOW → 터치 순간 = **FALLING**, 뗄 때 = **RISING**. PIR은 감지 시 HIGH → RISING.
- D4(GPIO2)는 온보드 LED와 같은 핀 → 터치하면 온보드 LED도 켜짐(정상). 리셋 순간 D4를 LOW로 누르고 있으면 부팅 실패할 수 있음.

## 확인 필요 / 미검증
- 모두 실제 보드 미검증 (보드 미연결). SoftwareSerial 115200 + 인터럽트 동시 사용은 일반적으로 동작하지만 수신 글자 깨짐이 있으면 `loraSend` 간격을 늘릴 것.
- 5번에서 "터치 시작 시 바로 RED인지 1초 뒤인지"는 과제에 없음 → 바로 RED(`START_COLOR 1`). 1초 뒤로 하려면 `START_COLOR 0`.
