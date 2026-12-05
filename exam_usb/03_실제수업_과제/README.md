# 03_실제수업_과제 — 수업 과제 10건 해답 (자체 작성)

> 근거: `task/*.png` 전사 = `09_자료분석_검증보고서/survey/TASKS.md` [확정]. 교수님 정답 코드는 없음 → 모든 스케치는 **[자체] 과제 해답**.
> 검증: 54 스케치 전부 **컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요**. 각 과제 폴더 README에 요구사항 원문·해석·회로·입출력 예·바뀔 수 있는 조건·수정 위치·응용 문제 정리.

## 버전 규칙 (MQTT 과제는 시험장에서 실행 불가 → 같은 로직의 오프라인판 제공)
| 접미사 | 의미 | 인터넷 |
|---|---|---|
| `_A_MQTT_Original` / `_01_..._MQTT/NTP` | 과제 원래 요구대로 (MQTT/NTP) | **필요 — 시험장 실행 불가** (참고·필기용) |
| `_B_Serial` / `_02_..._Serial/Offline` | MQTT 대신 시리얼 모니터 입출력 | 불필요 ✅ |
| `_C_LoRa_A_Gateway` + `_C_LoRa_B_EndNode` | MQTT 대신 LoRa 두 보드 (A 116 ↔ B 115) | 불필요 ✅ |
| `_X1`, `_X2`, ... | 응용 변형 | 불필요 |

## 과제 목록
| 폴더 | 과제 | 핵심 요구 | 시험장에서 쓸 버전 |
|---|---|---|---|
| T00_MQTT_Calculator_선배전언 | (선배 전언, 사진 없음) 작년 기말 MQTT 계산기 + LCD | A 식 입력 → B 계산 → A 출력 + LCD | `04_LoRa_집중대비/03_계산기/L03_08_CalcLcdBoth` (LoRa), `05_기타_복합응용/04_UART_BT/C4_02` (UART) |
| T04_MQTT_RGB_UpDown | 4주(2) | Up/Down으로 끄기→빨→초→파→백 순차 | T04_B_Serial / T04_C_LoRa |
| T05_MQTT_Touch_RGB | 5주(2) | 터치 상승에지마다 색 변경, 1=정방향 2=역방향, 6색 | T05_B_Serial / T05_C_LoRa |
| T06_MQTT_DHT22_Monitor | 6주 | dhtTemp/dhtHumi/dhtTempHumi/tmp36Temp 요청 응답 | T06_B_Serial / T06_C_LoRa |
| T08_MQTT_ColorPicker_RGBA | 8주(2) | `rgba(r, g, b, 1)` 파싱 → RGB PWM | T08_B_Serial / T08_C_LoRa |
| T10_Touch_INT_Timer_RGB | 10주 | 터치 FALLING → 0.2초 타이머, 1초마다 R→G→B→OFF, RISING 즉시 OFF | T10_B_Serial / T10_X3_LoRaSplit |
| T11_NFC_DateTime_Write | 11주(1) | 블록 62 날짜(10B), 블록 61 시간(8B) 쓰기/지우기/정보 | T11_02_NFC_DateTime_Offline (시계를 시리얼로 설정) |
| T12_MQTT_I2C_LCD | 12주(1) | `문자열 행 열`, GetLight/GetTemp/GetHumi → LCD | T12_02_Serial / T12_03_LoRa |
| T13_BT_Serial_Frame_Sensor | 13주(1) | HC-06 57600, `!LED@ON#`, `!LEDPWM@n#`, `!GET@dhtTEMP#` → `!dhtTEMP@v#`, LCD SENSOR/VALUE | T13_01 (BT 그대로 가능) / T13_02 LoRa |
| **T14_LoRa_Touch_LCD_RGB** ★ | 14주(1) | 게이트웨이 1184 터치 카운트 → 엔드노드 1183 LCD + RGB(count%4), 엔드노드 "reset" | **T14_01 (B_EndNode + A_Gateway_Poll)**, 인터럽트 게이트웨이 T14_02, 프레임판 T14_03, ACK 응용 T14_04 |
| T15_Sleep_Timer_Wakeup | 15주(1) | 1=하강에지 2=상승에지 색변경, 3=깊은수면 40초 → 빨강 | T15_01 (D0↔RST 업로드 후 연결) |

## T14 짝 맞추기 (중요)
| 게이트웨이(1184) | 엔드노드(1183) | 비고 |
|---|---|---|
| T14_01_A_Gateway_Poll | T14_01_B_EndNode | 기본 (폴링) |
| T14_02_A_Gateway_Int | **T14_01_B_EndNode** (공용) | 인터럽트 FALLING + 200ms 디바운스 |
| T14_03_A_Gateway_Frame | T14_03_B_EndNode_Frame | `@CNT#n!` / `@RESET#0!` |
| T14_04_A_Gateway_AckApp | T14_04_B_EndNode_AckApp | `ACK=n,COLOR`, 3초 재전송, LCD 2행 색이름 |
- 엔드노드 핀: LCD SCL=D1 SDA=D2, RGB **R=D7 G=D8 B=D3** (LCD와 D1/D2 충돌 회피), LoRa D6/D5. 게이트웨이: 터치 D4, LoRa D6/D5.
- NETWORKID: 과제 문구 "6,7,8"은 해석 모호 → 기본 6, 두 보드 동일하게 `[시험 수정 구간]`에서.

## 해석이 갈리는 부분 (각 README에 근거와 스위치 기록)
- T04 Up/Down: 1회 1단계(기본) / `AUTO_MODE`로 자동 순환
- T05 상승에지: 터치모듈은 터치 시 LOW → 상승에지 = 손 뗄 때. `RISING_EDGE=false`로 터치 순간 동작
- T06 tmp36Temp: 슬라이드의 "온도·습도"는 복붙 오류로 보고 TMP36 온도만 (`TMP36_LITERAL=true`로 원문대로)
- T08: `analogWriteRange(255)` 기본, `PWM_RANGE=1023` 옵션
- T11 "상위 N바이트" = 0~N-1 바이트, 나머지 보존, 지우기 = 0x00
- T12 "GetLight 1 0"과 행·열 1~16 범위 모순 → 0은 첫 칸으로 처리, `ZERO_BASED` 옵션
- T13 DHT22 핀: D3 (LCD D1/D2, HC-06 D6/D7, LED D5 사용 중) — 부팅 핀 주의, 대안 D4 (D0은 DHT 불가 — GPIO16은 INPUT_PULLUP 미지원, 검수 수정)
- DHT22 140.7°C 이상값 점검: `T13_BT_Serial_Frame_Sensor/README.md`, `02_.../CH06_AnalogInput/_EXTRA_자체제작/CH06_X03_*`, `08_오류해결/README.md` §5
