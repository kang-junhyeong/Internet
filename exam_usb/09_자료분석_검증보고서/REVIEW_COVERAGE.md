# REVIEW_COVERAGE.md — 커버리지·정확성 독립 검수 보고서

> 검수일: 2026-12-05 · 검수자: 독립 검수(작성자 아님)
> 기준 자료: `MATERIAL_SURVEY.md` §5(실습 109개)·§6(과제 10개), `survey/TASKS.md`, `task/10.png·13.png·14.png·15.png`(원본 사진 직접 확인), `original_code/CH01~CH15/*.txt`, `SKETCH_STANDARD.md`
> 검수 범위: `02_교재_강의_기본실습/`, `03_실제수업_과제/` (04_LoRa_집중대비는 다른 검수자 담당이라 읽기만 함)
> **하드웨어 실행은 하지 않았습니다.** 아래 "충족"은 코드를 읽고 판단한 결과이며, 모든 스케치는 여전히 "실제 하드웨어 검증 필요" 상태입니다.

## 0. 요약
| 항목 | 결과 |
|---|---|
| 1. 실습 109개 커버리지 | **누락 0.** 102개는 스케치가 있고, 7개는 README에 사유가 적혀 있음(CH07-07은 이번 검수에서 README에 명시 추가) |
| 2. [수업] 원본 충실도 | [수업] 102개(CH01–09 64개, CH10–15 38개)를 **모두** 원문 txt와 diff. 문서화되지 않은 로직 변경 0. 하드웨어에서 확실히 실패할 원문 버그 잔존 0 |
| 3. 과제 요구사항 | T04~T15 10개 과제 모두 번호별 요구사항 충족(코드 확인). 해석이 필요한 부분은 README·헤더에 기록돼 있고 상수로 바꿀 수 있음 |
| 4. [수업]/[자체] 분리 | 헤더 분류와 폴더 위치 불일치 0 (02 본 폴더는 전부 [수업], `_EXTRA_자체제작`과 03 폴더는 전부 [자체]). 단 조각을 실행 가능하게 보완한 [수업] 스케치 9개는 주의 필요(§5 참고) |
| 5. 인터넷 의존 표기 | WiFi/MQTT/NTP 스케치는 모두 "인터넷 필요 — 시험장 실행 불가"로 표기됨. 오프라인 대체 경로가 없던 헤더 18개에 대체 참조를 추가 |
| 수정·재컴파일 | .ino 22개 수정(코드 변경은 T12 3개뿐, 나머지는 헤더 주석). README 1개 수정. **22개 모두 재컴파일 성공** |

## 1. 커버리지 표 (실습 ID → 스케치 또는 사유)
경로는 모두 `02_교재_강의_기본실습/` 기준입니다. 판정 "일치"는 원문과 같다는 뜻(상수로 빼기·주석 차이만 있음), "문서화"는 원문과 다른 점이 모두 헤더 "원본 대비"에 적혀 있다는 뜻입니다.

| ID | 스케치 / 사유 | 원문 대조 |
|---|---|---|
| CH01-01 | CH01_Serial_String/CH01_01_ESP8266_LED | 문서화(화면 밖 닫는 괄호 보완) |
| CH01-02 | CH01_01…/CH01_02_Blink | 문서화 |
| CH01-03 | **스케치 없음**: 업로드 설명 화면의 웹서버 조각. 완전판은 CH02_02 (CH01 README 27행) | – |
| CH01-04 | CH01_04_SerialMonitor_LED | 문서화 |
| CH01-05 | CH01_05_ChArrayToString | 문서화 |
| CH01-06 | **스케치 없음**: C 관점의 main() 개념도라 컴파일 대상이 아님 (CH01 README 28행) | – |
| CH01-07 | CH01_07_ArrayCharArray | 문서화 |
| CH01-08 | CH01_08_StringObject | 문서화(원문 오류 수정) |
| CH01-09 | CH01_09_NumberFormat | 일치 |
| CH01-10 | CH01_10_StringArray_LedColor | 일치 |
| CH01-11 | CH01_11_StringParse | 문서화 |
| CH01-12 | CH01_12_StringToCharArray | 일치 |
| CH01-13 | CH01_13_DelayCount | 문서화 |
| CH01-14 | CH01_14_MillisCount | 문서화 |
| CH01-15 | CH01_15_SerialRead_Accumulate | 문서화 |
| CH01-16 | CH01_16_SerialReadStringUntil | 문서화 |
| CH02-01 | **스케치 없음**: 1주 코드와 완전히 같아서 CH01_01_ESP8266_LED 사용 (CH02 README 19행) | – |
| CH02-02 | CH02_WiFi/CH02_02_WebServerHello | 문서화 (SoftAP 대체는 CH02_X02) |
| CH02-03 | CH02_03_toCharArray | 일치 |
| CH02-04 | CH02_04_c_str | 일치 |
| CH02-05 | CH02_05_NTP_Time | 문서화 (인터넷 필요) |
| CH03-00 | **스케치 없음**: PubSubClient API 원형 표(참고용) (CH03 README 18행) | – |
| CH03-01 | CH03_MQTT/CH03_01_mqttText | 문서화 |
| CH03-02 | CH03_02_mqttTextWill | 문서화(교재 오타 수정) |
| CH03-03 | **스케치 없음**: IoT MQTT Panel 앱 설정 화면이고, 강의·교재 어디에도 보드 코드가 없음 (CH03 README 20행) | – |
| CH04-01 | CH04_DigitalOutput/CH04_01_DelayBlink | 문서화 |
| CH04-02 | CH04_02_MillisBlink | 일치 |
| CH04-03 | CH04_03_SerialLEDCtrl | 문서화 |
| CH04-04 | CH04_04_RGBSequence | 문서화 |
| CH04-05 | CH04_05_SerialRGBCtrl | 문서화 |
| CH04-06 | CH04_06_MQTT_LED | 문서화 |
| CH04-07 | CH04_07_MQTT_RGB | 문서화 (강의판은 ledPin이 선언되지 않아 교재판 채택) |
| CH05-00 | CH05_DigitalInput/CH05_00_PinModeDemo | 문서화 (조각 → 데모로 보완, §5 주의) |
| CH05-01 | CH05_01_MagneticSwitch_LedBlink | 문서화 (`time`→`lastTime`: 코어의 time()과 충돌) |
| CH05-02 | CH05_02_Touch_RGB | 문서화 |
| CH05-03 | CH05_03_Touch_RGB_SerialEdge | 문서화 |
| CH05-04 | CH05_04_PIR_Detect | 일치 |
| CH05-05 | CH05_05_PIR_LED | 일치 |
| CH05-06 | CH05_06_PIR_MQTT | 문서화 |
| CH05-07 | CH05_07_Touch_MQTT | 문서화 |
| CH06-01 | CH06_AnalogInput/CH06_01_TMP36 | 문서화 |
| CH06-02 | CH06_02_VarR | 문서화 |
| CH06-03 | CH06_03_DHT22 | 문서화 |
| CH06-04 | CH06_04_DHT22_SerialMonitor | 문서화 |
| CH06-05 | CH06_05_VarR_RGBLED | 문서화 |
| CH06-06 | CH06_06_MQTT_TMP36 | 문서화 |
| CH07-00 | CH07_PWM_Servo/CH07_00_MapServoSnippet | 문서화 (조각 → 데모, §5 주의) |
| CH07-01 | CH07_01_PWM_LEDFade | 일치 (`analogWriteRange(1023)` 있음) |
| CH07-02 | CH07_02_VarR_PWM_LED | 일치 (교재판) |
| CH07-03 | CH07_03_Servo_NoLib | 일치 (교재판) |
| CH07-04 | CH07_04_Servo_Lib | 문서화 (교재에서 빠진 `}` 보완) |
| CH07-05 | CH07_05_MQTT_PWM_LED | 문서화 |
| CH07-06 | CH07_06_RGB_RandomColor | 문서화 (`analogWriteRange(255)`) |
| CH07-07 | **[수업] 스케치 없음**: 과제 항목이라 원본 코드가 없음 → 자체 해답 `_EXTRA_자체제작/CH07_X05·X06`, `03_실제수업_과제/T08_*` (**검수 수정:** CH07 README에 ID를 명시) | – |
| CH08-00 | CH08_HWInterrupt/CH08_00_ISRForm | 문서화 (조각 → 데모, §5 주의) |
| CH08-01 | CH08_01_DoorPolling | 문서화 (loop 조각 → 데모, §5 주의) |
| CH08-02 | CH08_02_DoorInterrupt | 문서화 (개념도 → 데모, §5 주의) |
| CH08-03 | CH08_03_PIRPolling | 일치 |
| CH08-04 | CH08_04_PIRExtINT | 일치 (교재판 IRAM_ATTR) |
| CH08-05 | CH08_05_PIRChangeLED | 일치 (원문대로 ISR 안에서 Serial 호출, 경고 주석 있음) |
| CH08-06 | CH08_06_TouchRGB | 문서화 |
| CH08-07 | CH08_07_MQTT_PIR | 문서화 |
| CH09-01 | CH09_TimerInterrupt/CH09_01_TickerLEDBlink | 문서화 |
| CH09-02 | CH09_02_PIRTicker10s | 문서화 (원문대로 ISR 안에서 attach 호출) |
| CH09-03 | CH09_03_PIRHWTimer1 | 문서화 |
| CH09-04 | CH09_04_RGBTicker1s | 문서화 |
| CH09-05 | CH09_05_RGBTicker100ms | 문서화 |
| CH09-06 | CH09_06_StopWatchHWTimer10ms | 문서화 |
| CH09-07 | CH09_07_MQTTPIRTicker | 문서화 |
| CH09-08 | **스케치 없음**: IDE 캡처 속 조각이 8장 MQTT PIR 코드의 일부라서 CH08_07 참고 (CH09 README 24행) | – |
| CH09-09 | CH09_09_DelayVsMillis | 문서화 (개념 → 데모, §5 주의) |
| CH10-01 | CH10_I2C_LCD/CH10_01_I2CScanner | 일치 |
| CH10-02 | CH10_02_BH1750Serial | 일치 |
| CH10-03 | CH10_03_LCDCounter | 일치 |
| CH10-04 | CH10_04_BH1750LCD | 문서화 (괄호 수정, 주기는 교재값 5000) |
| CH10-05 | CH10_05_LCDCustomChar | 일치 |
| CH10-06 | CH10_06_SerialToLCD | 문서화 (`trim()`) |
| CH10-07 | CH10_07_MQTTLight | 문서화 (`toCharArray` 길이 +1) |
| CH10-08 | CH10_08_LCDHelloWorld | 일치 |
| CH10-09 | CH10_09_LCDFuncDemo | 문서화 (조각들을 이어 붙인 시연, §5 주의) |
| CH11-01 | CH11_SPI_NFC/CH11_01_TagDataRead | 일치 |
| CH11-02 | CH11_02_MyUidReg | 문서화 (`return 0`, WDT 대응 `delay(1)`) |
| CH11-03 | CH11_03_StringWriteRead | 일치 |
| CH11-04 | CH11_04_DataUpdate | 일치 |
| CH11-05 | CH11_05_MQTT_nfcMonitor | 일치 (ssid만 자리표시자) |
| CH12-01 | CH12_UART/CH12_01_SerialLED_readStringUntil | 일치 |
| CH12-02 | CH12_02_SerialLED_read | 일치 |
| CH12-03 | CH12_03_SerialLED_serialEvent | 일치 |
| CH12-04 | CH12_04_SerialRGB_singleValue | 일치 |
| CH12-05 | CH12_05_SerialFrame_LED_RGB | 문서화 (`analogWriteRange(255)`) |
| CH12-06 | CH12_06_MQTT_DashboardChat | 문서화 |
| CH13-01 | CH13_Bluetooth/CH13_01_BT_ATcommand | 일치 |
| CH13-02 | CH13_02_BT_PhonePairing | 일치 |
| CH13-03 | CH13_03_BT_SensorCtrl_Frame | 문서화 (앱 줄 끝 주의를 검수에서 추가) |
| CH13-04 | CH13_04_BT_MQTT_Monitoring | 문서화 (중복된 Serial.begin 제거) |
| CH14-01 | CH14_LoRa/CH14_01_SoftwareSerial_Basic | 문서화 (조각에 setup/loop 틀을 붙임, §5 주의) |
| CH14-02 | CH14_02_LoRa_ATcommand | 일치 (강의판) |
| CH14-03 | CH14_03_LoRa_Tx_SimpleMessage | 일치 |
| CH14-04 | CH14_04_LoRa_Rx_SimpleMessage | 일치 |
| CH14-05 | CH14_05_LoRa_BiDir_EndNode | 문서화 (`trim()`) |
| CH14-06 | CH14_06_LoRa_BiDir_Gateway | 문서화 (`trim()`, 빈 줄은 송신 안 함) |
| CH14-07 | CH14_07_LoRa_MQTT_Gateway | 문서화 (inTopic 줄 주석 처리, 브로커 변경, 버퍼 241) |
| CH15-00 | CH15_Sleep/CH15_00_SleepSnippets | 문서화 (조각에 DEMO_MODE 틀을 붙임, §5 주의) |
| CH15-01 | CH15_01_DHT22_Serial | 일치 |
| CH15-02 | CH15_02_DeepSleep_TimerWake | 문서화 (`==5`→`>=5`: DHT 읽기 실패 시 영영 잠들지 않는 문제 대응) |
| CH15-03 | CH15_03_DeepSleep_ExternalWake | 일치 |
| CH15-04 | CH15_04_MQTT_DeepSleep | 일치 |
| CH15-05 | CH15_05_ModemSleep_DHT22_NTP | 일치 |
| CH15-06 | CH15_06_MQTT_ModemSleep | 일치 |

LoRa 원문 값도 확인했습니다(CH14_02~07). 주소 115/116, `AT+PARAMETER=10,7,1,7`, `AT+BAND=920900000`, `AT+NETWORKID=6`, `SoftwareSerial Serial2(12,14)`가 모두 원문과 같습니다.

## 2. 과제 요구사항 체크리스트
README의 주장은 보지 않고 **.ino 코드만 읽고** 판정했습니다. 14·15·13·10번은 원본 사진(task/*.png)을 직접 열어 TASKS.md 전사와 대조했고, 전사와 차이는 없었습니다.

### T04 — 과제 4주(2) Up/Down RGB (`T04_B_Serial` 기준, A=MQTT판, C=LoRa판)
| 요구사항 | 충족 | 근거 코드 위치 |
|---|---|---|
| "Up" → 끄기→빨→초→파→백→끄기 순방향 | O | `stepColor(+1)`, `colorIndex=(colorIndex+dir+5)%5`, `color[]={"끄기","빨간색","초록색","파란색","백색"}` |
| "Down" → 역순 | O | `dir=-1` |
| Text Log에 색 표시 | O (시리얼 `[Text Log]` 출력으로 대체) | `stepColor()`. MQTT판은 T04_A |
| 한 번에 한 칸 vs 자동 순환(해석) | 문서화 + 바꿀 수 있음 | `AUTO_MODE`, `AUTO_INTERVAL` |
| 토픽 설정·Radio Buttons | T04_A(인터넷 필요) | – |

### T05 — 과제 5주(2) 터치 + RGB
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 115200, "새줄" | O | `Serial.begin(115200)`, `readStringUntil('\n')` + `trim()` |
| "1" → 상승 에지마다 끄기→빨→초→노→파→백 | O | `RISING_EDGE=true`, `(colorNum+1)%6`, case 3 = R+G(노랑) |
| "2" → 반대 방향 | O | `(colorNum+5)%6` |
| 색을 시리얼에 출력 | O | `Serial.println("터치 횟수…, 색: …")` |
| Progress(터치 횟수)·Text Log(색) | O (시리얼로 대체) / MQTT판 T05_A | `[Progress]`, `[Text Log]` |
| 입력 전 동작(해석) | 문서화: 기본 '1' | `char choice='1'` |

### T06 — 과제 6주 DHT22/TMP36
| 요구사항 | 충족 | 근거 |
|---|---|---|
| `dhtTemp` → 온도만 | O | `CMD_DHT_TEMP`, `wantT` |
| `dhtHumi` → 습도만 | O | `wantH` |
| `dhtTempHumi` → 둘 다 | O | – |
| `tmp36Temp` (원문 "온도와 습도" 오기 의심) | O, 해석 문서화 + 바꿀 수 있음 | `TMP36_LITERAL=false` (true면 원문 문구대로 습도도 출력). 변환식 `*3.3/1023.0*100-50`은 교수님 원문과 같음 |
| Gauge 3개 | 시리얼 `[Gauge1/2/3]`로 대체 / MQTT판 T06_A | – |

### T08 — 과제 8주(2) Color Picker
| 요구사항 | 충족 | 근거 |
|---|---|---|
| `rgba(rrr, ggg, bbb, 1)` 파싱(앞 공백 처리) | O | `parseRGBA()`: 괄호 안쪽 → 쉼표 분리 → `trim()` → `toInt()` |
| 각 값 0~255 | O | `constrain(…,0,255)` |
| PWM 출력 | O | `analogWriteRange(PWM_RANGE=255)`, `analogWrite` |
| 캐소드/애노드 공통(미지정) | 바꿀 수 있음 | `COMMON_ANODE` |

### T10 — 과제 10주 터치 HW 인터럽트 + 0.2초 타이머
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 하강(터치)·상승(뗌) 에지 둘 다 HW 인터럽트 | O | `attachInterrupt(…, touchChange, CHANGE)`, `TOUCH_ACTIVE_LOW=true` |
| 터치 중 1초 간격 색 변경, 타이머 인터럽트는 0.2초 | O | `TIMER_MS=200`, `TICKS_PER_STEP=5` |
| "하드웨어 타이머" | 기본판은 Ticker(강의 10주 예제 방식), **진짜 timer1판은 T10_X2** (`timer1_write`, TIM_DIV16) — 문서화됨 | T10_B / T10_X2 |
| RED→GREEN→BLUE→꺼짐→RED | O | `colorOrder={1,2,3,0}` |
| 떼면 바로 꺼짐 | O | ISR 안에서 즉시 LED 3개 LOW + loop에서 `detach()` |
| ISR 규칙(IRAM_ATTR, volatile, ISR 안 Serial 금지) | O | `void IRAM_ATTR touchChange()`, volatile 플래그 |
| Text Log 색 모니터링 | 시리얼로 대체 / MQTT판 T10_A | – |

### T11 — 과제 11주(1) NFC 날짜·시간 (`T11_02_Offline` 기준, NTP판 T11_01)
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 115200, "No line ending" | O | `Serial.setTimeout(200)` + `readStringUntil('\n')` (줄 끝 없음/새 줄 모두 처리) |
| 1 → 블록 **62** 상위 10바이트에 "YYYY/MM/DD" | O | `DATE_BLOCK=62`, `DATE_LEN=10`, `writeTopBytes()` |
| 1 → 블록 **61** 상위 8바이트에 "hh:mm:ss" | O | `TIME_BLOCK=61`, `TIME_LEN=8` |
| 1 → NTP("pool.ntp.org") | T11_01에서 O (인터넷 필요). 시험장용 T11_02는 컴파일 시각/시리얼로 맞춘 소프트 시계로 대체 | T11_01 `NTP_server="pool.ntp.org"`, `configTime` |
| 2 → 블록 62 상위 10바이트 지우기 | O | `eraseTopBytes(DATE_BLOCK, 10)`, `ERASE_BYTE=0x00` |
| 3 → 블록 61 상위 8바이트 지우기 | O | `eraseTopBytes(TIME_BLOCK, 8)` |
| 4 → 태그 정보 출력 | O | `PICC_DumpToSerial` |
| 인증(키 A FFFFFFFFFFFF, 섹터 15 트레일러 63) | O | `key.keyByte=0xFF`, `trailerBlock=sectorNum*4+3` |
| "상위 N바이트" 해석 | 문서화: 블록 앞쪽 0~N-1 바이트. 나머지 바이트는 보존 | 헤더 "원본 대비" |

### T12 — 과제 12주(1) I2C LCD (`T12_02_Serial` 기준, MQTT판 T12_01, LoRa판 T12_03)
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 형식 "문자열 행(1~2) 열(1~16)" → 그 위치에 표시 | O | `processLcdCommand()`, `lastIndexOf(' ')`로 분리, `setCursor(col-1,row-1)` |
| koreatech 1 2 → 1행 2열 | O | – |
| GetLight / GetTemp / GetHumi → 측정값 | O | BH1750 raw Wire `/1.2`, DHT22 D7, '°' = (char)223 |
| "GetLight 1 0"(열 0 모순) | 문서화: 0은 1열로 처리. `ZERO_BASED`로 0부터 세는 형식으로 바꿀 수 있음 | – |
| LCD 0x27, I2C D1/D2 | O | `lcdAddress 0x27` |
| (검수 수정) 첫 GetLight가 0 lx로 나올 수 있음 | **수정** | setup에서 측정을 미리 시작하고 `delay(180)` |

### T13 — 과제 13주(1) BT + 시리얼 프레임 (`T13_01_BT_Serial_Frame_LCD`)
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 프레임 `!이름@값#` | O | `START_CH='!'`, `SEP_CH='@'`, `END_CH='#'`, `feedChar()` |
| `!LED@ON#` / `!LED@OFF#` | O | `processFrame` LED 분기 |
| `!LEDPWM@0~1023#` | O | `analogWriteRange(1023)`, 범위 검사 |
| `!GET@dhtTEMP#` → `!dhtTEMP@VALUE#` | O | `getResponse()` |
| `!GET@dhtHUMI#` → `!dhtHUMI@VALUE#` | O | – |
| 시리얼 모니터와 스마트폰 양쪽에서 입력 | O | Serial/Serial3 각각 버퍼(`serBuf`/`btBuf`) |
| LCD 1행 "SENSOR: 이름", 2행 "VALUE : 값", 9열부터, "26°C" | O | `lcdShow()`: `setCursor(8,·)`, `LCD_DECIMALS=0`, (char)223 |
| 소프트시리얼 객체명 **Serial3** | O | `SoftwareSerial Serial3(12,13)` |
| BT 통신속도 **57600** | O | `BT_BAUD=57600` |
| BT 이름 khj9080 / PIN 1183 설정 | O (AT 명령 절차) | T13 README §4: `AT+NAMEkhj9080`, `AT+PIN1183`, `AT+BAUD7`. 실행 스케치는 `CH13_X01_BT_ATRelay_Baud` |
| 응답을 어디로 보낼지(미지정) | 문서화: 요청이 온 쪽으로. 바꿀 수 있음 | `REPLY_TO_BOTH` |
| 핀 충돌(DHT22) | 문서화: D7=HC-06 TX, D1/D2=LCD → DHT22를 D3로 | 헤더 핀 설명 |

### T14 — 과제 14주(1) LoRa 터치 → LCD+RGB (`T14_01_A_Gateway_Poll` + `T14_01_B_EndNode`, 인터럽트판 T14_02_A, 프레임판 T14_03, ACK 응용 T14_04)
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 엔드노드 주소 **1183** | O | B `#define MY_ADDRESS 1183`, `PEER_ADDRESS 1184` (T14 7개 파일 모두 확인) |
| 게이트웨이 주소 **1184** | O | A `MY_ADDRESS 1184`, `PEER_ADDRESS 1183` |
| **920.9 MHz** | O | `AT+BAND=920900000` (7개 모두) |
| 네트워크 ID "6,7,8" | 해석 문서화: 기본 6, `NETWORK_ID`로 바꿀 수 있음(두 보드 같은 값) | – |
| 게이트웨이: 터치 **HIGH→LOW**마다 +1 → 엔드노드 전송 | O | 폴링판 `lastTouchState==HIGH && touchState==LOW`, 인터럽트판 `TOUCH_EDGE FALLING` + IRAM_ATTR/volatile, `loraSend(1183, String(n))` |
| 엔드노드: LCD에 숫자 | O | `showCount()`: "Count : n" |
| RGB 꺼짐→R→G→B→꺼짐 | O | `n % 4` (0 꺼짐, 1 R, 2 G, 3 B) |
| 엔드노드 시리얼 "reset" → LCD 0, RGB 꺼짐 | O | `equalsIgnoreCase("reset")` → `showCount(0)` |
| reset을 게이트웨이로 보내 카운트 초기화 | O | B `loraSend(PEER,"reset")`, A `touchInputNum=0` (인터럽트판은 noInterrupts 안에서 초기화) |
| 시리얼 115200, "새줄(NL)" | O | `readStringUntil('\n')` + `trim()` |
| +RCV 파싱(데이터 끝 '\r' 제거) | O | `loraReceive()`: `trim()`, 길이 필드로 데이터 추출 |
| LCD(D1/D2)와 RGB 핀 충돌 | 해결·문서화: R=D7, G=D8, B=D3 (부팅 스트래핑 주의 기재) | B 헤더 |

### T15 — 과제 15주(1) 깊은 수면 40초 (`T15_01_TouchRGB_DeepSleep40s`, 외부 깨우기판 T15_02, 인터럽트판 T15_03)
| 요구사항 | 충족 | 근거 |
|---|---|---|
| 115200, "새줄" | O | `readStringUntil('\n')` + `trim()` |
| 기본 빨간색(키 입력 없을 때) | O | setup `RGBLED_Display(1,0,0)` |
| "1" → 하강 에지(HIGH→LOW)마다 색 변화 | O | `edgeMode==1 && falling` |
| "2" → 상승 에지(LOW→HIGH)마다 색 변화 | O | `edgeMode==2 && rising` |
| 빨→초→파→백→끄기→빨, 색을 시리얼에 출력 | O | `colorName[5]`, `(colorIndex+1)%5`, `showColor()` |
| "3" → 깊은 수면, **40초** 타이머 깨우기 → 빨간색 | O | `SLEEP_US=40000000UL`, `ESP.deepSleep(SLEEP_US)`, 다시 setup → 빨강. D0↔RST(업로드 후 연결) 헤더 명시 |
| 에지 입력 장치(미지정) | 해석 문서화: 터치스위치 D5. 핀 상수로 바꿀 수 있음 | `TOUCH_PIN D5` |

### T00 — MQTT 계산기 [선배]
사진이 없는 과제(선배 전언)입니다. README로만 안내하며, 이번 요구사항 대조 대상이 아닙니다.

### LoRa 설정 일괄 점검 (03 폴더 LoRa 스케치 25개)
모두 다음을 만족합니다: `AT+PARAMETER=10,7,1,7`, `AT+BAND=920900000`, `SoftwareSerial Serial2(RxPin=12, TxPin=14)`, `trim()` 사용, 주소 짝 일치(115↔116, 1183↔1184), NETWORKID 6. 예외는 T11_03_A 하나로, RC522(SPI D5~D8)와 겹쳐서 LoRa를 D3/D4로 옮겼고 이 사실이 헤더에 적혀 있습니다.

## 3. 발견 사항 표
| 파일 | 문제 | 심각도 | 수정 | 재컴파일 |
|---|---|---|---|---|
| 03/T12_01_MQTT_LCD_TextInput, T12_02_Serial_LCD_TextRowCol, T12_03_LoRa_LCD_B_EndNode | BH1750 측정 명령을 보낸 직후 바로 읽어서, 전원을 켠 뒤 첫 GetLight가 0 lx로 나올 수 있음 | 중 | setup에서 `wireSensorCtrl()` 1회 + `delay(180)` 추가, 헤더에 "검수 수정" 기록 | 성공 ×3 |
| 03/T04_A, T05_A, T06_A, T08_A, T10_A (_MQTT_Original) | 인터넷 필요 표기는 있으나 오프라인 대체 스케치를 가리키지 않음 | 하 | 헤더에 `Txx_B_Serial` / `Txx_C_LoRa_A+B` 참조 추가 | 성공 ×5 |
| 02/CH03_X01_MQTT_SubscribeCallback | 오프라인 대체 참조 없음 | 하 | CH04_03 / CH14_06 참조 추가 | 성공 |
| 02/CH02_05, CH03_01, CH03_02, CH08_07 | 오프라인 대체 참조가 없거나 약함 | 하 | 대체 스케치 참조 추가 (CH01–09 검수) | 성공 ×4 |
| 02/CH10_07, CH12_06, CH13_04, CH14_07, CH15_04, CH15_06 | 오프라인 대체 참조 없음 | 하 | 대체 스케치 참조 추가 (CH10–15 검수) | 성공 ×6 |
| 02/CH13_03_BT_SensorCtrl_Frame | 앱이 CR+LF로 보내면 남은 `\r\n`이 다음 프레임 앞에 붙어 `indexOf('@')` 검사에 실패할 수 있음(원문 로직) | 중 | 로직은 [수업] 원문대로 두고, 헤더에 "앱 Send Newline = None" 권장 추가 | 성공 |
| 02/CH07_PWM_Servo/README.md | 실습 CH07-07이 ID로 언급되지 않음(커버리지 추적 불가) | 하 | X05/X06/T08로 가는 안내 추가 | – |
| 02/CH05_00, CH07_00, CH08_00, CH08_01, CH08_02, CH09_09, CH10_09, CH14_01, CH15_00 | 원문이 조각·개념뿐이라 setup/loop와 데모 로직을 상당 부분 새로 썼는데 [수업] 폴더에 있음. 헤더에는 "조각→데모로 보완"이라고 적혀 있음 | 중 (USB 반입 규정이 미확정이라) | **미수정**: 폴더를 옮기면 README·다른 문서의 참조가 바뀜. 반입 규정이 엄격하면 `_EXTRA_자체제작`으로 옮기거나 원문 txt만 남길 것 | – |
| 02/CH08_05, CH09_02, CH09_03 | ISR 안에서 Serial / `Ticker.attach` 호출(원문 구조). 드물게 불안정할 수 있음 | 하 | 미수정: [수업] 원문 유지 방침. 경고 주석과 플래그 방식(CH08_07, CH09_06) 안내가 있음 | – |
| 02/CH10_02, CH10_04 | 센서가 없으면 `while(Wire.available()<2);`에서 멈춰 WDT 리셋(원문) | 하 | 미수정(원문) | – |
| 02/CH03_MQTT/_ORIG_원문/CH03-02_willMsgIncluded_ideShot_lec.txt | 교수님 IDE 캡처에서 옮긴 **실제 SSID·비밀번호**가 그대로 들어 있음 | 하 (USB 배포 시 주의) | 미수정: original_code 복사본이라 검수 범위 밖. USB에 넣기 전에 가릴지 사용자가 판단 | – |
| 03/T11_02 | 기능 번호(`choice`)가 작업 후에도 남아 있어서, 다른 태그를 대면 같은 동작(쓰기)이 또 실행됨 | 하 | 미수정: 교재 11-3과 같은 방식. 시험 중 의도하지 않은 덮어쓰기에 주의 | – |

수정한 22개 .ino는 모두 `arduino-cli --config-file _toolchain/arduino-cli.yaml compile -b esp8266:esp8266:nodemcuv2`로 컴파일에 성공했습니다(esp8266 3.1.2). 검증 상태는 계속 "실제 하드웨어 검증 필요"입니다.

## 4. [수업]/[자체] 분리 점검
- `02_*/CHxx_*/` 본 폴더 102개는 헤더가 모두 `[수업]`이고, `_EXTRA_자체제작/` 73개는 모두 `[자체]`입니다.
- `03_실제수업_과제` 전체는 `[자체] 과제 해답`입니다(`T*_A_MQTT_Original`의 "Original"은 "원래 과제 형태인 MQTT판"이라는 뜻이며, 역시 [자체]로 표기돼 있음). 05·06·07 폴더에도 `[수업]` 표기는 0건이고, 분류 줄이 없는 .ino도 0건입니다.
- 주의할 점은 위 표의 "조각 보완 [수업] 9개"입니다.

## 5. 인터넷 의존 점검
- 인터넷(WiFi 공유기+외부 서버)이 필요한 MQTT/NTP 스케치 32개 모두 "인터넷 필요 — 시험장 실행 불가"로 표기돼 있습니다.
- CH02_02(웹서버)는 공유기 AP만 있으면 되므로 "불필요"로 표기돼 있고, SoftAP 대체판 CH02_X02가 적혀 있습니다.
- 검수 후에는 32개 모두 헤더에 오프라인 대체 경로(시리얼판, LoRa판, 소프트 시계 등)가 적혀 있습니다.

## 6. 검증하지 못한 항목
- **하드웨어 동작 전부**: 보드가 연결되지 않아 실행하지 않았습니다. 특히 확인이 필요한 것:
  - T14 엔드노드의 RGB를 D8/D3에 연결했을 때의 부팅 스트래핑
  - HC-06 57600bps를 SoftwareSerial로 받을 때의 안정성
  - LoRa를 SoftwareSerial 115200으로 받을 때의 안정성
  - T11_03_A에서 LoRa를 D3/D4에 연결했을 때의 부팅
  - 터치 모듈의 극성: 5주는 터치=상승 에지, 10·14주는 터치=하강 에지로 되어 있어 실제 모듈로 확인해야 함
- 04_LoRa_집중대비 폴더는 범위 밖이라 검수하지 않았습니다(다른 검수자 담당).
- 05·06·07·08 폴더의 스케치는 분류·인터넷 표기만 확인하고 로직은 검토하지 않았습니다.
- 과제 사진 4.png, 5.png, 6.png, 8.png, 11.png, 12.png는 다시 열지 않고 TASKS.md 전사를 기준으로 판정했습니다. 10·13·14·15.png는 직접 열어 대조했습니다.
- 과제의 해석 항목은 원문만으로는 정답을 확정할 수 없어 "문서화 + 바꿀 수 있음" 여부만 판정했습니다: NETWORKID 6/7/8, 4주 Up/Down 한 칸 이동 vs 자동 순환, 11주 "상위 N바이트"의 위치, 12주 "열 0", 13주 응답을 보낼 곳.
