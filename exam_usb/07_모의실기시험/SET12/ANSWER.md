# SET12 정답 해설 — [자체] 모의시험 정답(자체 작성)

| 문제 | 스케치 폴더 | 보드 | 주소 | 컴파일 |
|---|---|---|---|---|
| 1 | `S12_P1_A_Gateway` | A (관제 메뉴 + LCD) | 116 | 컴파일 성공 (esp8266 3.1.2) |
| 1 | `S12_P1_B_EndNode` | B (DHT22 + RGB + 터치) | 115 | 컴파일 성공 |
| 2 | `S12_P2_TouchTimerRGB` | 단독 | – | 컴파일 성공 |

검증 상태: 모두 **실제 하드웨어 검증 필요**.

## 1. 배선

### 문제1 보드 A (116)
| 부품 | 연결 |
|---|---|
| RYLR896 | VDD-3V3, GND-GND, TXD-D6, RXD-D5 |
| I2C LCD | SCL-D1, SDA-D2, VCC-VIN, GND-GND |

### 문제1 보드 B (115)
| 부품 | 연결 |
|---|---|
| RYLR896 | VDD-3V3, GND-GND, TXD-D6, RXD-D5 |
| RGB LED | R-220Ω-D1, G-220Ω-D2, B-220Ω-D3, 공통-GND |
| 터치스위치 | S-D4, V-3V3, G-GND |
| DHT22 | DATA-D7, VCC-3V3, GND-GND |

### 문제2
| 부품 | 연결 |
|---|---|
| 터치스위치 | S-D4, V-3V3, G-GND |
| RGB LED | R-220Ω-D1, G-220Ω-D2, B-220Ω-D3, 공통-GND |

## 2. 예상 화면 (문제1)
```
[A 모니터 116]                                              [B 모니터 115]
LoRa Ready !!                                                LoRa Ready !!
===== 명령 메뉴 ===== ...                                    B 노드 준비: A 명령 대기 / 터치 → 색 순환 + 이벤트 푸시
> GET ALL
[송신] @GET#ALL!                                             [수신] @GET#ALL! (RSSI -40) → 온도 24.5 C, 습도 40.1 %
[수신] @ALL#24.5,40.1! (RSSI -41) → 온도 24.5 C, 습도 40.1 %  [송신] @ALL#24.5,40.1!
> SET RGB RED            (소문자 set rgb red 로 입력해도 대문자로 변환되어 출력)
[송신] @RGB#RED!                                             [수신] @RGB#RED! (RSSI -40) → RGB RED
[수신] @ACK#RGB=RED! (RSSI -41) → B 적용 완료: RGB=RED        [송신] @ACK#RGB=RED!
> SET PWM 300,0,0
[송신] @PWM#300,0,0!                                         [수신] @PWM#300,0,0! (RSSI -40) → 값 오류
[수신] @ERR#VAL! (RSSI -41) → B 오류: VAL (값 범위/형식 확인)  [송신] @ERR#VAL!
                                                             터치 #1 → RGB GREEN        (RED 다음)
[수신] @EVT#1,GREEN! (RSSI -41) → [이벤트] B 터치 #1 → B RGB GREEN   [송신] @EVT#1,GREEN!
> SET AUTO 10
[송신] @AUTO#10!                                             [수신] @AUTO#10! (RSSI -40) → 자동 보고 10초
[수신] @ACK#AUTO=10! (RSSI -41) → B 적용 완료: AUTO=10        [송신] @ACK#AUTO=10!
[수신] @PUSH#24.6,40.0! (RSSI -41) → [자동 보고] 온도 24.6 C, 습도 40.0 %   [송신] @PUSH#24.6,40.0!   (10초마다)
> GET STATE
[송신] @GET#STATE!                                           [수신] @GET#STATE! (RSSI -40) → 상태 RGB=GREEN,AUTO=10,TOUCH=1
[수신] @STATE#RGB=GREEN,AUTO=10,TOUCH=1! → B 상태: RGB=GREEN,AUTO=10,TOUCH=1   [송신] @STATE#...
(B 전원 끔) > GET TEMP
[송신] @GET#TEMP!
[재전송 1] @GET#TEMP!
[송신] @GET#TEMP!
[타임아웃] B 응답 없음 → ...
```
A LCD 변화: `T:24.5C H:40.1%` / `ALL OK` → `ACK RGB=RED` → `ERR VAL` → `EVT#1 GREEN` → `ACK AUTO=10` → 1행 `T:24.6C H:40.0%` → `RGB=GREEN,AUTO=1`(16자 잘림) → `No reply`

## 3. 예상 화면 (문제2)
```
터치하는 동안 1초마다 RED → GREEN → BLUE → 꺼짐, 떼면 꺼짐
터치 시작 → RED
1초 → GREEN
2초 → BLUE
3초 → 꺼짐
터치 해제 → 꺼짐 (터치 3.4초, 색 변경 3회)
터치 시작 → RED
1초 → GREEN
터치 해제 → 꺼짐 (터치 1.6초, 색 변경 1회)
```

## 4. 핵심 포인트
- **응답 vs 푸시 구분**: 응답(TEMP/HUMI/ALL/STATE/ACK/ERR)만 `waiting=false`. 푸시(EVT/PUSH)는 대기 상태를 건드리지 않음 → 자동 보고가 GET 응답으로 오인되지 않음.
- B 는 이름 색도 `analogWrite(0/1023)` 로 출력 — 같은 핀에 `digitalWrite` 와 `analogWrite` 를 섞으면 PWM 이 꺼지는 등 혼동.
- A 는 `SET PWM 255, 0, 128` 의 공백을 제거해 보냄. 값 검사는 B 가 담당(값 오류 = `@ERR#VAL!`).
- 콤마가 들어가는 데이터(ALL, PUSH, PWM, STATE, EVT) → 길이 필드 기반 `loraReceive()` 필수.
- 재전송: `lastFrame` 저장 → 3초 후 같은 프레임 1회 재송신 → 다시 3초.
- 문제2: ISR(CHANGE)에서 `digitalRead()` 로 현재 레벨 저장, Timer1 ISR 은 터치 중일 때만 카운트. 색 변경·Serial 은 loop.

## 5. 자주 하는 실수
1. 푸시 메시지를 응답으로 처리해서 GET 응답 대기가 엉뚱하게 끝남.
2. DHT22 를 2초 안에 여러 번 읽어 NaN → Adafruit 라이브러리는 2초 이내 재호출 시 이전 값을 돌려주므로 GET 연타는 OK, 배선 불량이면 `@ERR#DHT!`.
3. B 의 RGB(D1/D2) 와 LCD 를 같은 보드에 넣으려다 충돌 → 이 문제는 LCD 가 A 에만 있음.
4. 터치 인터럽트 ISR 에서 `loraSend()` 호출 → 리셋. 플래그로.
5. 대소문자: A 에서 `toUpperCase()` 후 프레임 생성 → B 비교 문자열도 대문자.
6. 문제2 Timer1 값을 `timer1_write(200)` 등 ms 로 착각 — DIV16 기준 tick 수(1,000,000)를 넣어야 함.
7. 문제2 를 `delay(1000)` 루프로 구현 → 떼어도 즉시 꺼지지 않음(감점).
