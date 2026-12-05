# T05 — 과제 5주(2) : MQTT 통신을 활용한 터치 센서 제어 (방향 선택 + 6색 순환 + 횟수·색 모니터링)

분류: **[자체] 과제 해답(자체 작성)** — 교수님 해답 코드 없음. 토픽(`nodeMCU/touchNum`, `nodeMCU/ledColor`)·publishMessage·에지 검출 구조는 교수님 원본(CH05-07 MQTT 터치, CH05-03 시리얼 에지 선택)을 따름.

## 1. 원본 문제 요구사항 (survey/TASKS.md 5.png 전사 인용)
> - 제목: **과제 5주(2) : MQTT 통신을 활용한 터치 센서 제어**
> - · 시리얼 모니터에서 줄바꿈 옵션을 **"새줄"**로 통신속도를 115200으로 설정
> - · 시리얼 모니터 텍스트 입력 상자에 1을 입력하고 NodeMCU 보드로 전송하면 터치 센서 상승 에지 시 3색 RGB LED를 끄기(0)→ **빨간색(1)** → **초록색(2)** → 노란색(3) → **파란색(4)** → 백색(5) → 끄기(0) → **빨간색(1)** → **초록색(2)** → ..순으로 순차적으로 표시하고 색을 시리얼 모니터에 출력
> - · 시리얼 모니터 텍스트 입력 상자에 2을 입력하면 <u>반대 방향으로 순차적으로 표시하고 색을 시리얼 모니터에 출력</u>
> - · MQTT 통신을 통해 MQTT 앱(클라이언트)에 터치횟수와 색을 모니터링
> - 1. MQTT 앱(클라이언트) 과 NodeMCU(클라이언트) 에서 사용하는 토픽을 설정
> - 2. MQTT 앱(클라이언트) 에서 Progress 와 Text Log 판넬을 이용
> - 3. Progress 판넬에 터치 횟수를 표시
> - 4. Text Log 판넬에 RGB LED의 색이 표시 되도록 함

## 2. 해석 (불명확한 점 해결)
- 시리얼 115200, 새 줄 → `readStringUntil('\n')` + `trim()`. "1" = 정방향, "2" = 역방향.
- **입력 전 기본 모드 = 1(정방향)** (교재 실험 5-3 `char choice='1'` 방식).
- 색 6개: 0 끄기, 1 빨강, 2 초록, 3 노랑(R+G), 4 파랑, 5 백색(R+G+B). 정방향 `(n+1)%6`, 역방향 `(n+5)%6` (0에서 역방향 → 5 백색).
- **터치 횟수 = 누적 증가**(방향과 무관). Progress 판넬 최대값은 앱에서 충분히 크게(예 100) 설정.
- **상승 에지** = LOW→HIGH 로 구현(원문). ⚠ 교재 터치모듈(IM120710023)은 "터치=LOW"(교재 8-4 회로 주석) → 이 경우 상승 에지는 **손을 뗄 때**. 시험 감독이 "터치하는 순간"을 원하면 `RISING_EDGE = false` 로 바꿈.
- 바뀐 색은 시리얼에 출력 + MQTT 2개 토픽 발행.

## 3. 회로 연결표
| 장치 | NodeMCU 핀 | 비고 |
|---|---|---|
| 터치센서 S(OUT) | D4 (GPIO2) | V-3V3, G-GND. 부팅 중 터치 금지(D4 부팅 시 HIGH 필요) |
| RGB R / G / B | D1 (GPIO5) / D2 (GPIO4) / D3 (GPIO0) | 각 220Ω, 공통 캐소드 GND |
| (X1 LCD판) LCD SCL / SDA | D1 / D2 | 이때 RGB 는 **D5/D6/D7** 로 이동 |
| (LoRa판) RYLR896 TXD / RXD | D6 / D5 | VDD 3V3 |

## 4. MQTT 앱(대시보드) 설정 — T05_A_MQTT_Original
| 판넬 | 토픽 | 설정 |
|---|---|---|
| Progress | `nodeMCU/touchNum` | 최소 0, 최대 100(임의), 구독 |
| Text Log | `nodeMCU/ledColor` | 구독 |
브로커 test.mosquitto.org:1883. 모드(1/2)는 원문대로 **시리얼 모니터**에서 입력(앱 입력 아님).

## 5. 입력 / 예상 출력 예시
| 입력/동작 | LED | 시리얼 | Progress | Text Log |
|---|---|---|---|---|
| (기본 1) 터치 | 빨강 | 터치 횟수: 1, 색: 빨간색 | 1 | 빨간색 |
| 터치 ×2 | 노랑 | 터치 횟수: 3, 색: 노란색 | 3 | 노란색 |
| `2` 입력 | – | 역방향 모드 | – | – |
| 터치 | 초록 | 터치 횟수: 4, 색: 초록색 | 4 | 초록색 |
| 터치 ×3 | 백색 | 터치 횟수: 7, 색: 백색 | 7 | 백색 |

## 6. 시험에서 바뀔 수 있는 조건 → 수정 위치
| 조건 | 수정 위치 |
|---|---|
| 하강 에지(터치 순간)로 | 모든 판 `[시험 수정 구간]` `RISING_EDGE = false` (X2는 `edgeMode = FALLING` 또는 시리얼 3) |
| 모드 키 변경 (예: F/R) | `loop()`/`processCmd()` 의 `in == "1"`, `"2"` 비교 ([시험 수정 구간: 명령 처리]) |
| 색 순서·개수 | `color[]`, `RGBLED_Display()` case, `% 6` / `+5` 숫자 |
| 횟수 상한에서 0으로 (예: 10회마다 초기화) | 에지 처리부 `touchInputNum++` 뒤에 `if (touchInputNum > 10) touchInputNum = 0;` |
| 토픽 이름 | T05_A `outTopicTouchNum`, `outTopicLedColor` |
| MQTT 없이 | **T05_B_Serial** (`[Progress]`, `[Text Log]` 줄로 출력, reset 지원) |
| LoRa로 모니터링 | **T05_C_LoRa_A_Gateway + T05_C_LoRa_B_EndNode** |
| LCD 에 횟수·색 | **T05_X1_Serial_LCD** (`lcdShow()`) |
| 인터럽트로 처리 | **T05_X2_Serial_Interrupt** (`touchOccur()`, `DEBOUNCE_MS`) |

## 7. 예상 응용 문제와 응용 코드
| 응용 문제 | 응용 코드 |
|---|---|
| "터치 횟수와 색을 LoRa로 게이트웨이에 보내 표시하라 (게이트웨이에서 방향 변경/초기화)" | T05_C_LoRa_A_Gateway / T05_C_LoRa_B_EndNode |
| "터치 횟수와 색을 문자 LCD에 표시하라" | T05_X1_Serial_LCD |
| "폴링 대신 하드웨어 인터럽트로 터치를 처리하라 / 에지를 시리얼로 선택" | T05_X2_Serial_Interrupt |
| "MQTT 없이 시리얼만으로" | T05_B_Serial |

## 8. LoRa 쌍 표
| A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 (A→B / B→A) | 시리얼 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|
| T05_C_LoRa_A_Gateway | T05_C_LoRa_B_EndNode | 116 | 115 | `1` / `2` / `reset` → `@MODE#1!`, `@MODE#2!`, `@TOUCH#<횟수>,<색코드>!`, `@ERR#UNKNOWN!` | 새 줄 | A: RYLR896 / B: RYLR896 + 터치 + RGB |
- 색 코드(ASCII): OFF, RED, GREEN, YELLOW, BLUE, WHITE — A `korName()` ↔ B `colorCode[]` 일치 확인.
- B 시리얼에서도 원문처럼 1/2/reset 입력 가능. 데이터에 콤마 있음 → 길이 기반 `loraReceive()` 사용(공통 블록).
- B 의 `loraSend()` 300ms 동안 연속 터치 2회 이상은 놓칠 수 있음(헤더 주의 참고).

## 9. 스케치 목록
| 폴더 | 버전 | 인터넷 필요 | 컴파일 |
|---|---|---|---|
| T05_A_MQTT_Original | 원문 그대로 MQTT판 | **필요 — 시험장 실행 불가** | 성공 (esp8266 3.1.2) |
| T05_B_Serial | 시리얼 출력판 | 불필요 | 성공 |
| T05_C_LoRa_A_Gateway | LoRa A(116) 모니터·모드 전송 | 불필요 | 성공 |
| T05_C_LoRa_B_EndNode | LoRa B(115) 터치+RGB | 불필요 | 성공 |
| T05_X1_Serial_LCD | 응용: LCD 표시 | 불필요 | 성공 |
| T05_X2_Serial_Interrupt | 응용: 인터럽트 에지 | 불필요 | 성공 |

검증 상태: 모두 컴파일 성공, **실제 하드웨어 검증 필요**.
