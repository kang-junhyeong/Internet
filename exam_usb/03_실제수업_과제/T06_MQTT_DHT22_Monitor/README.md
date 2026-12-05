# T06 — 과제 6주 : MQTT 통신을 활용한 DHT22 온습도센서 모니터링 (명령 4종 → Gauge 3개)

분류: **[자체] 과제 해답(자체 작성)** — 교수님 해답 코드 없음. TMP36 변환식·토픽 이름(`nodeMCU/tmp36/Temp`)은 교수님 CH06-06, DHT 읽기·NaN 처리는 교재 실험 6-3(CH06-04), callback 문자열화는 CH07-05 를 따름.

## 1. 원본 문제 요구사항 (survey/TASKS.md 6.png 전사 인용)
> - 제목: **과제 6주 : MQTT 통신을 활용한 DHT22 온습도센서 모니터링**
> - · MQTT 앱(클라이언트)에서 "dhtTemp" 를 보내면 NodeMCU(클라이언트)에서는 온도 값만 MQTT 통신을 통해 MQTT 앱으로 전송
> - · MQTT 앱(클라이언트)에서 "dhtHumi" 를 보내면 NodeMCU(클라이언트)에서는 습도 값만 MQTT 통신을 통해 MQTT 앱으로 전송
> - · MQTT 앱(클라이언트)에서 "dhtTempHumi" 를 보내면 NodeMCU(클라이언트)에서는 온도 값과 습도 값을 MQTT 통신을 통해 MQTT 앱으로 전송
> - · MQTT 앱(클라이언트)에서 "tmp36Temp" 를 보내면 NodeMCU(클라이언트)에서는 온도 값과 습도 값을 MQTT 통신을 통해 MQTT 앱으로 전송 (원문 그대로)
> - 1. MQTT 앱(클라이언트) 과 NodeMCU(클라이언트) 에서 사용하는 토픽을 설정
> - 2. MQTT 앱(클라이언트) 에서 Text Input 과 Gauge 판넬 3개를 이용
> - 3. Gauge 판넬에 온도 값과 습도 값을 표시

## 2. 해석 (불명확한 점 해결)
- 요청-응답형: 명령을 받을 때만 측정해서 발행.
- Gauge 3개 = **DHT22 온도 / DHT22 습도 / TMP36 온도** 로 배치.
- `dhtTempHumi` → 한 메시지로 묶지 않고 **온도 토픽·습도 토픽에 각각 발행**(Gauge 는 숫자 하나만 받으므로).
- ⚠ **원문 복사·붙여넣기 오류 추정**: "tmp36Temp" 설명이 "온도 값과 습도 값"으로 되어 있으나 TMP36 은 **온도 전용 아날로그 센서**(습도 측정 불가). 윗줄(dhtTempHumi) 문구를 복사한 것으로 보고 **TMP36 온도만** 발행하는 것을 기본으로 함.
  - 원문 글자 그대로 채점될 가능성에 대비해 `TMP36_LITERAL = true` 로 바꾸면 tmp36Temp 때 **TMP36 온도 + DHT22 습도**를 함께 보냄 (A, B, C_B 모두 지원).
- 명령은 원문 대소문자 그대로(`dhtTemp` 등). 시리얼판·LoRa판은 대소문자 무시.
- DHT 읽기 실패(NaN) → 발행하지 않고 "DHT 센서 읽기 실패 !" 출력 (LoRa판은 `@ERR#DHT!` 회신).

## 3. 회로 연결표
| 장치 | NodeMCU 핀 | 비고 |
|---|---|---|
| DHT22 DATA | D7 (GPIO13) | VCC 3V3, GND. 단품 센서면 DATA-VCC 사이 10kΩ |
| TMP36 Vout(2번) | A0 | 1번 3V3, 3번 GND (평평한 면 보고 왼쪽부터 1-2-3) |
| (X1) 경보 LED | D5 (GPIO14) | 220Ω |
| (X2) LCD SCL / SDA | D1 / D2 | 0x27 |
| (LoRa판) RYLR896 TXD / RXD | D6 / D5 | LCD 없음 → DHT22 D7 유지 (LORA_PROTOCOL §5) |

TMP36 변환(교수님): `voltage = AD × 3.3 / 1023.0`, `tempC = voltage × 100 − 50`.

## 4. MQTT 앱(대시보드) 설정 — T06_A_MQTT_Original
| 판넬 | 토픽 | 설정 |
|---|---|---|
| Text Input | `nodeMCU/sensorCmd` (발행) | dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 입력 |
| Gauge 1 | `nodeMCU/dht22/Temp` | DHT 온도, 범위 −10~50 ℃ |
| Gauge 2 | `nodeMCU/dht22/Humi` | DHT 습도, 0~100 % |
| Gauge 3 | `nodeMCU/tmp36/Temp` | TMP36 온도, −10~50 ℃ (교수님 CH06-06 토픽 그대로) |
브로커 test.mosquitto.org:1883.

## 5. 입력 / 예상 출력 예시
| 입력 | 발행 토픽 → 값 (MQTT판) | 시리얼판 출력 |
|---|---|---|
| dhtTemp | nodeMCU/dht22/Temp → 24.50 | [Gauge1 DHT 온도] 24.50 *C |
| dhtHumi | nodeMCU/dht22/Humi → 40.10 | [Gauge2 DHT 습도] 40.10 % |
| dhtTempHumi | …/Temp → 24.50, …/Humi → 40.10 | Gauge1, Gauge2 두 줄 |
| tmp36Temp | nodeMCU/tmp36/Temp → 23.80 (LITERAL이면 + …/Humi → 40.10) | [Gauge3 TMP36 온도] 23.80 *C |
| abc | (발행 없음) | 명령 안내 출력 |

## 6. 시험에서 바뀔 수 있는 조건 → 수정 위치
| 조건 | 수정 위치 |
|---|---|
| 명령 문자열 변경 (예: "T", "H", "TH") | `[시험 수정 구간]` `CMD_DHT_TEMP` 등 4개 상수 (A, B, C_B) |
| tmp36Temp 원문 그대로 (습도도) | `TMP36_LITERAL = true` |
| DHT11 사용 | `#define DHTType DHT11` |
| DHT 핀 변경 | `DHTPin` (LoRa+LCD+RGB 결합 시 §5 대로 **D4**, 터치는 D0 폴링 — DHT22를 D0에 두면 동작 안 함, 검수 수정) |
| TMP36 기준전압·보정 | `VREF`, `readTmp36()` |
| 토픽 이름 | T06_A `inTopic`, `outTopicDhtTemp/Humi`, `outTopicTmp36Temp` |
| 한 메시지 "24.5,40.1"로 보내라 | T06_A `processCommand()` 의 dhtTempHumi 부분을 `publishMessage(outTopicDhtTemp, String(t)+","+String(h))` 로 |
| 주기적 자동 전송 | T06_X1 의 `MEASURE_INTERVAL` + `auto on` 구조 참고 (CH06-06 `millis()-lastTime>2000` 패턴) |
| MQTT 없이 | **T06_B_Serial** (숫자 단축키 1~4 도 가능) |
| LoRa 요청-응답 | **T06_C_LoRa_A_Gateway + T06_C_LoRa_B_EndNode** |
| 임계값 경보 | **T06_X1_Serial_ThresholdAlarm** (`tempHigh`, `humiHigh`, `HYST`) |
| LCD 표시 | **T06_X2_Serial_LCD** (`lcdShow()`, '°' = `(char)223`) |

## 7. 예상 응용 문제와 응용 코드
| 응용 문제 | 응용 코드 |
|---|---|
| "게이트웨이에서 dhtTemp 등을 보내면 엔드노드가 측정값을 LoRa로 회신" (교재 14-3 DHT 회신의 확장) | T06_C_LoRa_A_Gateway / T06_C_LoRa_B_EndNode |
| "온도가 기준을 넘으면 LED 경보, 기준값을 시리얼로 변경" | T06_X1_Serial_ThresholdAlarm |
| "측정값을 LCD에 SENSOR/VALUE 형식으로 표시" (과제 13주 LCD 형식) | T06_X2_Serial_LCD |
| "MQTT 대신 시리얼로 명령" | T06_B_Serial |

## 8. LoRa 쌍 표
| A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 (A→B / B→A) | 시리얼 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|
| T06_C_LoRa_A_Gateway | T06_C_LoRa_B_EndNode | 116 | 115 | `dhtTemp`/`dhtHumi`/`dhtTempHumi`/`tmp36Temp` → `@dhtTemp#24.50!`, `@dhtHumi#40.10!`, `@dhtTempHumi#24.50,40.10!`, `@tmp36Temp#23.80!`, `@ERR#DHT!`, `@ERR#UNKNOWN!` | 새 줄 | A: RYLR896 / B: RYLR896 + DHT22 + TMP36 |
- A/B 대조 완료: B 회신 이름(`CMD_*` 상수 = 원문 대소문자) ↔ A `processRx()` 비교 문자열 일치. A 는 3초 무응답 시 1회 재전송(측정 요청이라 안전).
- B 의 명령 상수를 바꾸면 A `processRx()` 의 이름 비교도 같이 바꿀 것.

## 9. 스케치 목록
| 폴더 | 버전 | 인터넷 필요 | 컴파일 |
|---|---|---|---|
| T06_A_MQTT_Original | 원문 그대로 MQTT판 | **필요 — 시험장 실행 불가** | 성공 (esp8266 3.1.2) |
| T06_B_Serial | 시리얼 입출력판 | 불필요 | 성공 |
| T06_C_LoRa_A_Gateway | LoRa A(116) 명령·Gauge 표시 | 불필요 | 성공 |
| T06_C_LoRa_B_EndNode | LoRa B(115) DHT22·TMP36 측정 | 불필요 | 성공 |
| T06_X1_Serial_ThresholdAlarm | 응용: 임계값 경보 LED | 불필요 | 성공 |
| T06_X2_Serial_LCD | 응용: LCD 표시 | 불필요 | 성공 |

검증 상태: 모두 컴파일 성공, **실제 하드웨어 검증 필요**.
