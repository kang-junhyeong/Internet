# T04 — 과제 4주(2) : MQTT 통신을 활용한 RGB LED 제어 (Up/Down 순차 표시)

분류: **[자체] 과제 해답(자체 작성)** — 교수님 해답 코드 없음. 구조(setup_wifi/reconnect/callback/publishMessage/RGBLED_Display)는 교수님 원본(CH04-07, CH05-07)을 따름.

## 1. 원본 문제 요구사항 (survey/TASKS.md 4.png 전사 인용)
> - 제목: **과제 4주(2) : MQTT 통신을 활용한 RGB LED 제어**
> - · MQTT 앱(클라이언트)에서 "Up" 을 보내면 NodeMCU(클라이언트)에서는 끄기→ **빨간색** → **초록색** → **파란색** → 백색 → 끄기 → **빨간색** → **초록색** → .. 순으로 순차적으로 표시
> - · MQTT 앱(클라이언트)에서 "Down" 을 보내면 NodeMCU(클라이언트)에서는 끄기← **빨간색** ← **초록색** ← **파란색** ← 백색 ← 끄기 ← **빨간색** ← **초록색** ← ..순으로 순차적으로 표시
> - 1. MQTT 앱(클라이언트) 과 NodeMCU(클라이언트) 에서 사용하는 토픽을 설정
> - 2. MQTT 앱(클라이언트) 에서 Radio Buttons 와 Text Log 판넬을 이용
> - 3. Text Log 판넬에 RGB LED의 색이 표시 되도록 함

## 2. 해석
- 상태 5개: 0 끄기 → 1 빨강 → 2 초록 → 3 파랑 → 4 백색 → 0 … (모듈러 순환)
- "Up" = `(상태+1)%5`, "Down" = `(상태+4)%5` (0에서 Down → 4 백색)
- **불명확한 점 해결**: "한 번 받을 때 한 칸"을 기본으로 함. 슬라이드의 "순차적으로 표시"를 "방향을 정하면 자동 순환"으로 읽는 해석도 있으므로 모든 기본판에 `AUTO_MODE`(true=Up/Down이 방향 선택, 1초마다 자동 이동) 스위치를 둠.
  - 참고: IoT MQTT Panel 의 Radio Buttons 는 **이미 선택된 버튼을 다시 눌러도 재전송하지 않는** 경우가 있어 Up→Up 연속 이동이 안 될 수 있음 → 그럴 땐 앱에서 Button 판넬 2개(Up/Down)로 바꾸거나 AUTO_MODE=true 해석 사용.
- 대소문자 무시 비교(`equalsIgnoreCase`) — "Up", "up", "UP" 모두 허용. 수신 문자열 `trim()`.
- Text Log 에는 한글 색 이름(끄기/빨간색/초록색/파란색/백색) 발행.

## 3. 회로 연결표
| 장치 | NodeMCU 핀 | 비고 |
|---|---|---|
| RGB LED R | D1 (GPIO5) | 220Ω |
| RGB LED G | D2 (GPIO4) | 220Ω |
| RGB LED B | D3 (GPIO0) | 220Ω, 부팅 시 HIGH 필요 핀(LED는 문제 없음) |
| RGB 공통(캐소드) | GND | 애노드 공통이면 HIGH/LOW 반대 |
| (LoRa판만) RYLR896 TXD / RXD | D6 (GPIO12) / D5 (GPIO14) | VDD 3V3 |

## 4. MQTT 앱(대시보드) 설정 — T04_A_MQTT_Original
| 항목 | 값 |
|---|---|
| 브로커 | test.mosquitto.org : 1883 |
| Radio Buttons 판넬 | 토픽 `nodeMCU/rgbUpDown`, 항목 2개: 라벨 Up / 값 `Up`, 라벨 Down / 값 `Down`, QoS 0 |
| Text Log 판넬 | 토픽 `nodeMCU/ledColor` (구독) |

## 5. 입력 / 예상 출력 예시
| 입력 | LED | Text Log(또는 시리얼) |
|---|---|---|
| (시작) | 끄기 | 끄기 (MQTT판은 접속 시 현재 색 발행) |
| Up | 빨강 | 빨간색 |
| Up | 초록 | 초록색 |
| Down | 빨강 | 빨간색 |
| Down | 끄기 | 끄기 |
| Down | 백색 | 백색 |
| Up | 끄기 | 끄기 |

## 6. 시험에서 바뀔 수 있는 조건 → 수정 위치
| 바뀔 수 있는 조건 | 수정할 스케치 / 위치 |
|---|---|
| 명령 문자열 (예: "U"/"D", "next"/"prev") | 모든 판 `[시험 수정 구간]` 의 `CMD_UP`, `CMD_DOWN` |
| 색 순서·개수 (노랑 추가 등) | `color[]` 배열 + `RGBLED_Display()` case 추가 + `% 5` 를 새 개수로 (A/B/C_B) — X2는 `NUM_COLORS` |
| 자동 순환 해석 / 주기 | `AUTO_MODE`, `AUTO_INTERVAL` (A, B, C_B) |
| 핀 변경 | `rLedPin/gLedPin/bLedPin` (`[시험 수정 구간]`) |
| 토픽 이름 | T04_A `inTopic`, `outTopicLedColor` |
| MQTT 대신 시리얼 | **T04_B_Serial** 사용 |
| MQTT 대신 LoRa (두 보드) | **T04_C_LoRa_A_Gateway + T04_C_LoRa_B_EndNode**, 주소는 `MY_ADDRESS/PEER_ADDRESS/NETWORK_ID` |
| LoRa 회신 형식 | C_B `replyColor()` (`@COLOR#RED!`), C_A `processRx()` |
| PWM으로 부드럽게 | **T04_X1_Serial_PWMFade** (`FADE_MS`, `FADE_STEPS`, `colorTable`) |
| N칸 이동·색 직접 지정 | **T04_X2_Serial_StepNamedAuto** (`processCmd()`) |

## 7. 예상 응용 문제와 응용 코드
| 응용 문제 | 응용 코드 |
|---|---|
| "Up/Down 을 시리얼 모니터로 입력하라" | T04_B_Serial |
| "게이트웨이에서 Up/Down 을 보내 엔드노드 RGB 를 바꾸고 현재 색을 회신하라" | T04_C_LoRa_A_Gateway / T04_C_LoRa_B_EndNode |
| "색이 바뀔 때 PWM으로 서서히 바뀌게 하라" | T04_X1_Serial_PWMFade |
| "Up 3 처럼 여러 칸 이동 / 색 이름으로 지정 / 자동 순환·정지" | T04_X2_Serial_StepNamedAuto |
| "Up 한 번이면 자동으로 계속 순환" | 각 판 `AUTO_MODE = true` |

## 8. LoRa 쌍 표
| A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 (A→B / B→A) | 시리얼 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|
| T04_C_LoRa_A_Gateway | T04_C_LoRa_B_EndNode | 116 | 115 | `Up`/`Down`/`Status` / `@COLOR#<OFF·RED·GREEN·BLUE·WHITE>!`, `@ERR#UNKNOWN!` | 새 줄 | A: RYLR896 / B: RYLR896 + RGB LED |
- A/B 대조 완료: 명령(Up/Down/Status, B는 대소문자 무시), 회신 이름 `COLOR`/`ERR`, 색 코드 5개 A `korName()` 와 B `colorCode[]` 일치, 주소 116↔115, NETWORKID 6.
- A는 Up/Down 을 **자동 재전송하지 않음**(재전송 시 두 칸 이동 위험) — 타임아웃 메시지만 출력.

## 9. 스케치 목록
| 폴더 | 버전 | 인터넷 필요 | 컴파일 |
|---|---|---|---|
| T04_A_MQTT_Original | 원문 그대로 MQTT판 | **필요 — 시험장 실행 불가** | 성공 (esp8266 3.1.2) |
| T04_B_Serial | 시리얼 입출력판 | 불필요 | 성공 |
| T04_C_LoRa_A_Gateway | LoRa A(116) 명령·Text Log | 불필요 | 성공 |
| T04_C_LoRa_B_EndNode | LoRa B(115) RGB 실행 | 불필요 | 성공 |
| T04_X1_Serial_PWMFade | 응용: PWM 페이드 전환 | 불필요 | 성공 |
| T04_X2_Serial_StepNamedAuto | 응용: N칸/색지정/자동 | 불필요 | 성공 |

검증 상태: 모두 컴파일 성공, **실제 하드웨어 검증 필요**(보드 미연결).
