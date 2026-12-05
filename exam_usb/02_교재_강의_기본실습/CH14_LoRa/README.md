# CH14 LoRa (RYLR896) — 기본 실습 스케치

교재 14장 / 강의 13주. 컴파일: esp8266 코어 3.1.2, 보드 NodeMCU 1.0 (ESP-12E). **보드 연결 없이 컴파일만 확인했음 → 모두 "실제 하드웨어 검증 필요".**

## 공통 배선 (모든 스케치)
| RYLR896 | NodeMCU | 비고 |
|---|---|---|
| VDD | **3V3** | 5V(VIN) 연결 금지, 최대 3.6V |
| GND | GND | |
| TXD | **D6 (GPIO12) = RxPin** | 교차 연결 |
| RXD | **D5 (GPIO14) = TxPin** | 교차 연결 |
| NRST, NC | 연결 안 함 | |

`SoftwareSerial Serial2(RxPin, TxPin)`, PC 시리얼·LoRa 모두 **115200**. 두 모듈은 **PARAMETER=10,7,1,7 / BAND=920900000 / NETWORKID=6** 이 같아야 하고 **ADDRESS는 달라야** 함(115/116). AT+SEND 첫 인자는 **상대방 주소**.

## 스케치 목록
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH14_01_SoftwareSerial_Basic | [수업] | Serial2 선언·begin, AT 1회 송신, 응답 출력 | 강의 p.25 / 교재 p.418 | RYLR896 | 불필요 | 성공 | 교재 `#define TxPin14` 오타 수정, 부분 코드에 setup/loop 틀 보충 |
| CH14_02_LoRa_ATcommand | [수업] | 시리얼 모니터↔LoRa 중계, AT 직접 입력 | 강의 p.28~32 / 실험 14-1 | RYLR896 | 불필요 | 성공 | 강의판 그대로. 교재 `voidsetup()` 등 조판 오타는 반영 안 함 |
| CH14_03_LoRa_Tx_SimpleMessage | [수업] | 엔드 노드 115, 2초마다 "Welcome to Koreatech N" → 116 | 강의 p.33~35 / 실험 14-2 | RYLR896 | 불필요 | 성공 | 수정 없음. 교재판은 Koreatech 뒤 공백 없음 |
| CH14_04_LoRa_Rx_SimpleMessage | [수업] | 게이트웨이 116, +RCV 파싱(주소/길이/데이터) | 강의 p.36~39 / 실험 14-2 | RYLR896 | 불필요 | 성공 | 수정 없음 |
| CH14_05_LoRa_BiDir_EndNode | [수업] | 엔드 노드 115, "DHT"→온습도 회신, "LED ON/OFF"→온보드 LED | 교재 실험 14-3 | RYLR896, DHT22 D7, 온보드 LED D4 | 불필요 | 성공 | `rxData.trim()` 추가 |
| CH14_06_LoRa_BiDir_Gateway | [수업] | 게이트웨이 116, 모니터 입력 → AT+SEND=115, 응답 파싱 | 교재 실험 14-3 | RYLR896 | 불필요 | 성공 | `command.trim()` + 빈 줄 무시 추가 |
| CH14_07_LoRa_MQTT_Gateway | [수업] | 게이트웨이 116, +RCV 데이터 → MQTT nodeMCU/LoRa/Text 발행 | 강의 p.40~50 / 실험 14-4 | RYLR896, 스마트폰 앱 | **필요(WiFi+MQTT) — 시험장 실행 불가** | 성공 | 강의판 `inTopic` 미선언 줄 주석 처리, 브로커 test.mosquitto.org 로, payload 버퍼 50→241 |
| _EXTRA_자체제작/CH14_X01_AT_ConfigChecker | [자체] | 수정 구간 값으로 설정 후 AT/ADDRESS?/NETWORKID?/BAND?/PARAMETER?/IPR?/VER? 조회·비교, 이후 AT 직접 입력 | 자체 | RYLR896 | 불필요 | 성공 | "check" 입력 시 재점검 |
| _EXTRA_자체제작/CH14_X02_LoRa_SymmetricChat | [자체] | 같은 코드 두 보드, 한 줄 입력 → 상대에 "[수신] 문장 (RSSI, SNR)" | 자체(14-3 게이트웨이 응용) | RYLR896 ×2 | 불필요 | 성공 | MY/PEER_ADDRESS만 바꿈. 콤마 포함 문장도 길이 필드로 정확히 파싱 |
| _EXTRA_자체제작/CH14_X03_RCV_ParserDemo | [자체] | +RCV 문자열 파싱 연습(모듈 불필요), 수업 방식 vs 길이 방식 비교 | 자체 | NodeMCU만 | 불필요 | 성공 | 부팅 시 예제 4개 자동 실행 |

## A/B 보드 짝 맞추기 (시리얼 모니터 2개)
| 실습 | 보드 A (스케치 / 주소) | 보드 B (스케치 / 주소) | 모니터 줄 끝 설정 | 입력 |
|---|---|---|---|---|
| 실습 1 수동 대화 | CH14_02 / 손으로 `AT+ADDRESS=115` | CH14_02 / 손으로 `AT+ADDRESS=116` | 둘 다 **Both NL & CR** (필수) | 양쪽 `AT+PARAMETER=10,7,1,7`, `AT+BAND=920900000`, `AT+NETWORKID=6` 후 A에서 `AT+SEND=116,5,HELLO` |
| 실습 2 단방향 | CH14_03 엔드 노드 / 115 (→116 송신) | CH14_04 게이트웨이 / 116 | 아무거나 (입력 없음, 강의 화면은 A "새 줄", B "Both NL & CR") | 없음 |
| 실험 14-3 양방향 | CH14_05 엔드 노드 / 115 (→116 회신), DHT22 D7 | CH14_06 게이트웨이 / 116 (→115 송신) | B: **새 줄**(교재). trim() 추가로 Both NL & CR도 됨 | B 모니터에 `DHT` / `LED ON` / `LED OFF` |
| MQTT 실습 | CH14_03 엔드 노드 / 115 | CH14_07 MQTT 게이트웨이 / 116 | 아무거나 | 없음 (WiFi 필요) |
| 자체 채팅 | CH14_X02 / MY=115, PEER=116 | CH14_X02 / MY=116, PEER=115 | 새 줄 또는 Both NL & CR | 아무 문장 |

## 줄 끝 설정 원리
- 손으로 AT 명령 입력(CH14_02): 모듈은 `\r\n`으로 끝나야 명령을 받음 → **Both NL & CR** (아니면 `+ERR=1`).
- 코드가 `\r\n`을 붙이고 `readStringUntil('\n')`으로 읽는 경우(CH14_06 원본): "Both NL & CR"이면 문장 끝에 `\r`이 남아 `rxData == "LED ON"` 비교가 실패 → 원본은 **새 줄** 필수. 이 폴더 판은 `trim()`을 넣어 둘 다 됨.
- 모듈이 보내는 `+RCV=...` 줄도 `\r\n`으로 끝남 → `readStringUntil('\n')` 결과 길이가 보이는 글자 수 +1.

## _ORIG_원문
`original_code/CH14/` 의 원문 13개를 수정 없이 복사(컴파일 대상 아님). 교재판의 `#define TxPin14`, `voidsetup()`, `StringsendData(`, 강의판 `client.subscribe(inTopic)` 등 원문 오류가 그대로 들어 있음.
