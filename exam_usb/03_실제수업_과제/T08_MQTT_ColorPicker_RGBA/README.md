# T08 — 과제 8주(2) : MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어 (Color Picker rgba 파싱)

분류: **[자체] 과제 해답(자체 작성)** — 교수님 해답 코드 없음. MQTT callback 구조는 CH07-05(MQTT PWM LED), `analogWriteRange(255)` + RGB analogWrite 는 [7주차 추가] CH07-06 을 따름.

## 1. 원본 문제 요구사항 (survey/TASKS.md 8.png 전사 인용)
> - 제목: **과제 8주(2) : MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어**
> - · MQTT 앱의 Color Picker를 이용하여 NodeMCU(클라이언트)에 연결된 RGB LED를 제어
> - 1. MQTT 앱(클라이언트) 과 NodeMCU(클라이언트) 에서 사용하는 토픽을 설정
> - 2. MQTT 앱(클라이언트) 에서 Color Picker 판넬을 이용
> - 3. Color Picker 판넬에서 RGB 포맷 선택
>   - 전송 포맷 : rgba(**rrr**, **ggg**, **bbb**, 1)
>   - 각 값은 0~255
>   - ggg와 bbb 값 앞에 공백이 하나 있음

## 2. 해석
- 수신 예: `rgba(255, 128, 0, 1)` → `(` 와 `)` 사이를 잘라 콤마로 3~4조각 → 각 조각 `trim()` 후 `toInt()` → R, G, B (0~255, `constrain`으로 보정). 마지막 알파(1)는 무시.
- **PWM 범위 결정**: ESP8266 코어 3.x 기본 analogWrite 범위는 0~255 지만 교재/강의 대부분이 1023을 쓰므로 **명시**해야 함. 기본판은 교수님 7주차 추가 자료처럼 `analogWriteRange(255)` 로 받은 값을 그대로 출력. `PWM_RANGE = 1023` 로 바꾸면 `map(v, 0, 255, 0, 1023)` 후 출력(코드에 이미 있음).
- 공통 캐소드 기준. 애노드 공통이면 `COMMON_ANODE = true` (값 반전).
- 괄호 없는 `255,128,0` 도 허용(시리얼·LoRa 입력 편의). 시리얼판은 `255 128 0`(공백 구분)도 허용.
- 형식 오류(숫자 3개 미만, 괄호 짝 안 맞음) → "형식 오류" 출력, LED 유지.

## 3. 회로 연결표
| 장치 | NodeMCU 핀 | 비고 |
|---|---|---|
| RGB R | D1 (GPIO5) | 220Ω, PWM |
| RGB G | D2 (GPIO4) | 220Ω, PWM |
| RGB B | D3 (GPIO0) | 220Ω, PWM |
| RGB 공통 | GND (캐소드) / 3V3 (애노드 → `COMMON_ANODE=true`) | |
| (LoRa판) RYLR896 TXD / RXD | D6 / D5 | LCD 없음 → RGB D1/D2/D3 유지 |

## 4. MQTT 앱(대시보드) 설정 — T08_A_MQTT_Original
| 판넬 | 토픽 | 설정 |
|---|---|---|
| Color Picker | `nodeMCU/colorPicker` (발행) | 포맷 **RGB** 선택 → `rgba(r, g, b, 1)` 전송 |
브로커 test.mosquitto.org:1883. (HEX 포맷을 선택하면 `#RRGGBB` 가 오므로 → T08_X1 파서 사용)

## 5. 입력 / 예상 출력 예시
| 입력 | 파싱 결과 | LED |
|---|---|---|
| rgba(255, 0, 0, 1) | 255 0 0 | 빨강 |
| rgba(255, 128, 0, 1) | 255 128 0 | 주황 |
| rgba(0, 0, 0, 1) | 0 0 0 | 꺼짐 |
| rgba(300, -5, 70, 1) | 255 0 70 (보정) | 분홍 계열 |
| rgba(12, 34) | 형식 오류 | 변화 없음 |
| (X1) #FF00AA | 255 0 170 | 자홍 |
| (X1) hsv(120, 100, 50) | 0 127 0 | 어두운 초록 |
| (X2) rgba(255, 0, 0, 0.3) | PWM 306 0 0 (1023 기준) | 어두운 빨강으로 서서히 |

## 6. 시험에서 바뀔 수 있는 조건 → 수정 위치
| 조건 | 수정 위치 |
|---|---|
| 0~1023 으로 출력하라 | `[시험 수정 구간]` `PWM_RANGE = 1023` |
| 애노드 공통 LED | `COMMON_ANODE = true` |
| 핀 변경 | `rLedPin/gLedPin/bLedPin` |
| 토픽 | T08_A `inTopic` |
| 형식이 `R,G,B` 나 `R G B` | `parseRGBA()` 그대로 동작 (B판은 공백 구분도) |
| HEX `#RRGGBB` / HSV / 색 이름 | **T08_X1_Serial_HexHSV** `parseAny()` |
| 알파를 밝기로 / 서서히 전환 | **T08_X2_Serial_FadeAlpha** (`FADE_MS`, `fade N` 명령) |
| MQTT 없이 | **T08_B_Serial** |
| LoRa 로 색 전송 | **T08_C_LoRa_A_Gateway + T08_C_LoRa_B_EndNode** (`processColor()`) |

## 7. 예상 응용 문제와 응용 코드
| 응용 문제 | 응용 코드 |
|---|---|
| "게이트웨이에서 rgba 문자열을 보내 엔드노드 RGB LED 색을 바꾸고 적용 값을 회신" | T08_C_LoRa_A_Gateway / T08_C_LoRa_B_EndNode |
| "#FF00AA 같은 HEX 또는 HSV 로 색 지정" | T08_X1_Serial_HexHSV |
| "알파값을 밝기로 반영 / 색이 부드럽게 바뀌게" | T08_X2_Serial_FadeAlpha |
| "시리얼 모니터에서 rgba 입력" | T08_B_Serial |

## 8. LoRa 쌍 표
| A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 (A→B / B→A) | 시리얼 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|
| T08_C_LoRa_A_Gateway | T08_C_LoRa_B_EndNode | 116 | 115 | `rgba(255, 128, 0, 1)` (그대로) → `@RGB#255,128,0!`, `@ERR#FORMAT!` | 새 줄 | A: RYLR896 / B: RYLR896 + RGB LED |
- 데이터에 **콤마·공백**이 들어감 → 공통 블록의 **길이 필드 기반 `loraReceive()`** 필수 (교수님 원본 "세 번째 콤마" 파싱이면 `rgba(255` 까지만 남음). RYLR896 은 길이로 데이터를 구분하므로 콤마 포함 송신 가능.
- A/B 대조 완료: 회신 이름 `RGB`/`ERR`, 값 형식 `r,g,b` ↔ A `processRx()` 의 콤마 2개 분리 일치. A 3초 무응답 시 1회 재전송(같은 색 재적용이라 안전).

## 9. 스케치 목록
| 폴더 | 버전 | 인터넷 필요 | 컴파일 |
|---|---|---|---|
| T08_A_MQTT_Original | 원문 그대로 MQTT판 | **필요 — 시험장 실행 불가** | 성공 (esp8266 3.1.2) |
| T08_B_Serial | 시리얼 입력판 | 불필요 | 성공 |
| T08_C_LoRa_A_Gateway | LoRa A(116) 색 문자열 전송 | 불필요 | 성공 |
| T08_C_LoRa_B_EndNode | LoRa B(115) 파싱·PWM | 불필요 | 성공 |
| T08_X1_Serial_HexHSV | 응용: HEX/HSV/색이름 | 불필요 | 성공 |
| T08_X2_Serial_FadeAlpha | 응용: 알파 밝기 + 페이드(1023) | 불필요 | 성공 |

검증 상태: 모두 컴파일 성공, **실제 하드웨어 검증 필요**.
