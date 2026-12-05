# 04_LoRa_집중대비 — LoRa(RYLR896) 문제 대비 전체 색인 ★

> [확정] LoRa 출제 확정 · "창 2개 띄워 서로 통신" 언급. 모든 코드는 [자체] 제작(교재 원본 LoRa 코드는 `02_교재_강의_기본실습/CH14_LoRa/`).
> **먼저 읽기:** `LORA_PROTOCOL.md` (공통 코드블록·주소·메시지 형식·결합 핀배치)
> 검증 상태: 128 스케치 전부 **컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요**

## 0. 공통 규칙 요약
- A = 게이트웨이(명령 입력, 주소 **116**) · B = 엔드노드(실행·응답, 주소 **115**) · NETWORKID **6** · BAND 920900000 · PARAMETER 10,7,1,7
- 배선: 모듈 TXD→**D6**, RXD→**D5**, VDD→**3V3**, GND (NFC 결합 시에만 D3/D4)
- 시리얼 모니터: 115200, **새 줄** (AT 직접 입력 시 Both NL & CR)
- 주소·NETWORKID를 바꾸라는 문제 → 각 스케치 `[시험 수정 구간]`의 `MY_ADDRESS`, `PEER_ADDRESS`, `NETWORK_ID`만 수정 (A·B 서로 맞춰서)
- 모든 쌍: A 폴더 `..._A_Gateway`, B 폴더 `..._B_EndNode` — **같은 번호끼리만** 짝 (프로토콜 대조 완료)

## 1. 시험장 순서
1. 두 보드에 `01_기본송수신/L01_00_ATConfigCheck` 업로드 → 둘 다 `+OK`, 설정 일치 확인 (주소만 다르게)
2. `01_기본송수신/L01_02_Chat` 양쪽 업로드 → 창 2개에서 글자 왕복 확인 (배선 OK 확인)
3. 아래 표에서 문제 유형에 맞는 쌍 선택 → `[시험 수정 구간]` 수정 → A·B 각각 업로드
4. 안 되면 `08_오류해결/README.md` §3 LoRa

## 2. 문제 문구 → 쌍 선택표
| 문제에 이런 말이 있으면 | 폴더 / 쌍 |
|---|---|
| "AT 명령으로 설정", "설정값 확인" | 01 / L01_00_ATConfigCheck, L01_01_ATTerminal |
| "두 보드 채팅", "창 2개 서로 메시지" | 01 / L01_02_Chat · 02 / L02_07_FullDuplexChat (RSSI·카운터) |
| "A에서 B로 주기적 전송" / "B에서 A로" | 01 / L01_03_OneWayAtoB / L01_04_OneWayBtoA |
| "모든 노드에 전송(브로드캐스트)" | 01 / L01_05_Broadcast |
| "요청하면 응답" | 02 / L02_01_ReqResp |
| "정수/실수/문자열 구분" | 02 / L02_02_TypeDetect |
| "여러 값을 구분자로" | 02 / L02_03_MultiValue |
| "프레임 @CMD#VAL!" / "!CMD@VAL#" | 02 / L02_04_Frame / L02_05_Frame2 |
| "응답 없으면 재전송", "ACK", "타임아웃" | 02 / L02_06_AckRetry |
| **"계산기"** (작년 기출 유형, MQTT→LoRa) | 03 / 아래 3절 |
| "LED 원격 ON/OFF" | 04 / L04_01_LEDOnOff |
| "RGB 색 지정" / "Up·Down 순차" / "PWM 밝기" / "rgba 색 혼합" / "서보 각도" | 04 / L04_02 / L04_03 / L04_04 / L04_05 / L04_06 |
| "여러 출력장치 선택 제어" | 04 / L04_07_MultiDevice |
| "가변저항으로 원격 밝기/서보" | 04 / L04_08_PotRemote |
| "온도/습도 요청" (교재 14-3 그대로: "DHT", "LED ON") | 05 / L05_01·03·04 · **L05_02_DHTBook** |
| "!GET@dhtTEMP#" (과제 13 형식) | 05 / L05_05_GetFrame13 |
| "TMP36" / "조도" / "PIR 감지 알림" / "터치 횟수 알림" / "가변저항 값" | 05 / L05_06 / L05_07 / L05_08 / L05_09 / L05_10 |
| "N초마다 센서값 전송", "최소/최대" | 05 / L05_11_Telemetry |
| "임계값 넘으면 LED/경보" | 05 / L05_13_Threshold, L05_14_ThresholdLocal |
| "센서 여러 개 선택 요청" | 05 / L05_15_AllInOne |
| "받은 문자열을 LCD에" / "RSSI LCD" | 06 / L06_01_LCDText / L06_02_LCDEchoRSSI |
| **과제 14주 (터치 카운트 → LCD + RGB, reset)** | 06 / **L06_03_Touch14** (기본) · L06_04_Touch14Log · L06_05_Touch14Frame · 08 / L08_07_Task14Int (인터럽트판) · `03_실제수업_과제/T14_*` |
| "양쪽 LCD에 송신/수신 내용" | 06 / L06_06_LCDStatusBoard |
| "버튼/터치 인터럽트 발생 시 전송" | 07 / L07_01_IntSend |
| "타이머(Ticker/Timer1) 주기 전송" / "주기 원격 변경" | 07 / L07_02 · L07_03 / L07_04_RemoteTimer |
| "과제 10(터치+타이머 RGB)을 두 보드로" | 07 / L07_05_IntTimerRGB |
| "인터럽트 횟수를 상대 LCD에" | 07 / L07_06_IntCountLCD |
| "NFC 카드 UID 전송/인증" | 08 / L08_01_NFCAuth (LoRa D3/D4) |
| "B 센서값으로 A 장치 제어" | 08 / L08_02_SensorCtrl |
| "명령 라우터, 종합 제어, STATUS" | 08 / L08_03_CmdRouter · L08_06_FullSystem |
| "Deep Sleep 후 깨어나 전송" / "외부 깨우기" | 08 / L08_04_DeepSleepTimer / L08_05_DeepSleepExtWake |

## 3. 계산기 쌍 (03_계산기, 상세 `03_계산기/README.md`, 파싱 테스트 `CALC_PARSE_TEST.md` 78/78)
| 쌍 | 입력 형식 | 특징 |
|---|---|---|
| L03_01_CalcAdd | `12 34` / `12+34` | 최소 버전 ("다 안 되면 이것") |
| **L03_02_Calc4Op** | `12+34`, `-3*-2`, `7/0` | 사칙·음수·실수·0나누기·오류 → **기본 추천** |
| L03_03_CalcCSV | `ADD,12,34` | 쉼표형 |
| L03_04_CalcFrame / FrameAlt | `@CALC#12+34!` / `!CALC@12+34#` | 프레임형 |
| L03_05_CalcHistory | + 계산 횟수 | |
| L03_06 / 07 / 08 | LCD: A측 / B측 / 양쪽 | **작년 기출 재현 = L03_08** |
| L03_09_CalcOnA | A가 계산, B는 표시 | 역할 반대 |
| L03_10_CalcChain | `1+2*3` | 연산자 우선순위 |

## 4. 폴더별 README
`01_기본송수신/README.md` · `02_양방향통신/README.md` · `03_계산기/README.md` · `04_LED_RGB_PWM/README.md` · `05_센서측정/README.md` · `06_LCD/README.md` · `07_인터럽트_타이머/README.md` · `08_종합제어/README.md` — 각 쌍의 주소·메시지 형식·핀·줄끝 설정 표 포함

## 5. 주의 (에이전트 작성 중 확인된 사항)
- LoRa는 반이중 → 양쪽이 동시에 보내면 충돌 가능. 중요한 명령은 ACK/재전송 쌍 사용.
- 요청→응답 왕복 약 1초 (delay(300) 2회 포함). A는 3초 타임아웃.
- D3·D4·D8에 장치가 연결된 보드는 리셋 중 그 핀 레벨을 바꾸지 말 것 (부팅 실패). 부팅 안 되면 해당 선을 뽑고 리셋.
- 터치 모듈이 터치 시 HIGH인 종류(TTP223)면 `TOUCH_EDGE`를 `RISING`으로.
- Timer1을 쓰는 보드(L07_03)는 analogWrite/서보와 충돌 → Ticker 사용.
- 서보는 Vin 전원 권장.
