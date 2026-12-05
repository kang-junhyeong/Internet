# CODE_INDEX.md — 전체 스케치 목록 (자동 생성) — 총 449개, 컴파일 OK 449개

> `node tools/gen_code_index.js`로 생성 · 각 .ino 헤더의 분류/구현 기능/준비 부품/인터넷 필드 + 컴파일 결과(tools/compile_results_*.tsv)
> 분류: [수업]=강의·교재 원본 기반 · [자체]=자체 제작 · 인터넷 '필요' = 시험장 실행 불가 · 컴파일 OK = esp8266 3.1.2 nodemcuv2 (실제 하드웨어 검증은 안 됨)
> 검색: Ctrl+F로 기능 키워드(예: 계산기, LCD, RGB, DHT, 터치, 인터럽트, Ticker, NFC, 수면, ACK)

## 02_교재_강의_기본실습 (175)


**02_교재_강의_기본실습/CH01_Serial_String/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH01_01_ESP8266_LED | 수업 | 온보드 LED(D4)를 2초 간격으로 켜고 끄며 상태를 시리얼로 출력 (개발환경 설치 확인용) | NodeMCU 1 (외부 부품 없음) |  | OK |
| CH01_02_Blink | 수업 | 온보드 LED(LED_BUILTIN=D4)를 1초 간격으로 ON/OFF 반복 → 개발환경 구축 확인 | NodeMCU 1 (외부 부품 없음) |  | OK |
| CH01_04_SerialMonitor_LED | 수업 | 시리얼 모니터에서 "LED ON" / "LED OFF" 입력 → 온보드 LED 켜기/끄기 | NodeMCU 1 (외부 부품 없음) |  | OK |
| CH01_05_ChArrayToString | 수업 | 문자 배열(char*, char[])을 (String) 캐스팅으로 String으로 바꾸고 + 로 결합해 출력 | NodeMCU 1 |  | OK |
| CH01_07_ArrayCharArray | 수업 | int 배열 합계, 문자 배열 선언/크기(sizeof)/길이(strlen) 확인 결과를 시리얼에 출력 | NodeMCU 1 |  | OK |
| CH01_08_StringObject | 수업 | substring(1), toInt()+200, += 결합 결과를 시리얼에 출력 | NodeMCU 1 |  | OK |
| CH01_09_NumberFormat | 수업 | 바이트 값 158을 2진수/8진수/10진수/16진수로 시리얼 출력 | NodeMCU 1 |  | OK |
| CH01_10_StringArray_LedColor | 수업 | String 배열의 원소 4개를 loop()에서 플래그(doorStatus)로 딱 한 번만 출력 | NodeMCU 1 |  | OK |
| CH01_11_StringParse | 수업 | 프레임 "@TMP#25!" 에서 '@','#','!' 위치를 indexOf로 찾고 substring으로 "TMP", "25" 분리 | NodeMCU 1 |  | OK |
| CH01_12_StringToCharArray | 수업 | String → 문자 배열 변환 (toCharArray, 널 문자 자리 때문에 length()+1) | NodeMCU 1 |  | OK |
| CH01_13_DelayCount | 수업 | delay(5000)으로 5초마다 1~10 출력 후 정지 (delay = 차단(블로킹) 함수) | NodeMCU 1 |  | OK |
| CH01_14_MillisCount | 수업 | millis() 시간 차로 5초마다 1~10 출력 후 정지 (논블로킹 — 그 사이 다른 일 가능) | NodeMCU 1 |  | OK |
| CH01_15_SerialRead_Accumulate | 수업 | 시리얼 모니터 입력을 Serial.read()로 1바이트씩 String에 누적, '\n'을 받으면 문자열·길이 출력 | NodeMCU 1 |  | OK |
| CH01_16_SerialReadStringUntil | 수업 | Serial.readStringUntil('\n')으로 한 줄을 통째로 받아 문자열·길이 출력 (실험 1-8 간결판) | NodeMCU 1 |  | OK |

**02_교재_강의_기본실습/CH01_Serial_String/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH01_X01_SerialEcho | 자체 | 시리얼 모니터에서 한 줄 입력 → trim()으로 공백/'\r' 제거 → 그대로 되돌려 출력(에코), 길이·대문자 변환·빈 줄 여부도 함께 출력 | NodeMCU 1 |  | OK |
| CH01_X02_IntInput_Validate | 자체 | 시리얼로 정수 입력 → 숫자 형식 검사(부호 허용) → toInt() 변환 → 범위 검사 → 결과(값, 2배, 진법) 출력. "abc", "12a", "" 등은… | NodeMCU 1 |  | OK |
| CH01_X03_FloatInput | 자체 | 시리얼로 실수 입력(예: 23.5, -0.75, 10) → 형식 검사(부호, 소수점 1개) → toFloat() → 소수 자릿수 지정 출력, 섭씨→화씨 변환 예… | NodeMCU 1 |  | OK |
| CH01_X04_SplitBySpace | 자체 | "LED 1 ON" 같은 한 줄을 공백 기준으로 나눠 String 배열에 저장, 개수와 각 단어 출력 (공백이 여러 개 연속이어도 빈 단어는 건너뜀). 첫 단어… | NodeMCU 1 |  | OK |
| CH01_X05_CommaValues | 자체 | "12,34,56" → 정수 3개로 분리해 각각·합계·평균·최대 출력. 개수가 EXPECT_COUNT 와 다르거나 숫자가 아닌 항목이 있으면 오류 출력. (RG… | NodeMCU 1 |  | OK |
| CH01_X06_Calculator | 자체 | 시리얼로 "12+34", "7/2", "-5*3", "10--3", "1.5 + 2.25" 같은 식 입력 → 연산자 위치 찾기 → 좌/우 피연산자 검사 → + … | NodeMCU 1 |  | OK |
| CH01_X07_Frame_AtHashBang | 자체 | 시리얼 한 줄에서 '@'(시작) '#'(구분) '!'(종료) 프레임을 찾아 명령/값 분리 후 실행. 한 줄에 여러 프레임("@LED#ON!@TMP#25!") 도… | NodeMCU 1, (선택) LED + 220Ω 저항 |  | OK |
| CH01_X08_Frame_BangAtHash | 자체 | 시리얼 한 줄의 "!명령@값#" 프레임 처리 (13주 BT 과제와 같은 프레임 구조, 시리얼로 연습) !LED@ON# / !LED@OFF#   → 온보드 LED… | NodeMCU 1, (선택) LED + 220Ω |  | OK |
| CH01_X09_MultiFrameBuffer | 자체 | 들어오는 바이트를 rxBuffer 에 계속 쌓고, 완성된 "!명령@값#" 프레임이 생길 때마다 꺼내 처리. - 한 번에 여러 프레임: "!LED@ON#!CNT@… | NodeMCU 1 |  | OK |
| CH01_X10_CmdTable_Invalid | 자체 | "LED ON", "LED OFF", "BLINK 3", "STATUS", "HELP" 명령을 정확히 비교(==)해 실행. 대소문자 무시, 앞뒤 공백 무시. 인… | NodeMCU 1 |  | OK |
| CH01_X11_CRLF_Trim | 자체 | 받은 한 줄의 각 바이트를 10진/16진 코드로 보여 주고, trim() 전·후 길이와 "LED ON" 비교 결과(==)를 출력. 시리얼 모니터 줄바꿈 옵션별 … | NodeMCU 1 |  | OK |
| CH01_X12_DelayVsMillis_MultiTask | 자체 | 작업 3개를 동시에 돌림: ① LED 0.5초 점멸 ② 1초마다 카운터 출력 ③ 시리얼 명령 즉시 응답 "M" 입력 → millis 모드(기본): 세 작업이 서… | NodeMCU 1 |  | OK |

**02_교재_강의_기본실습/CH02_WiFi/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH02_02_WebServerHello | 수업 | NodeMCU를 STA 모드 웹서버(포트 80)로 구동 → 브라우저에 "Hello World!!" 와 10초마다 자동 새로고침되며 1씩 증가하는 숫자 표시. 요… | NodeMCU 1, WiFi 공유기(AP), PC/스마트폰 브라우저 |  | OK |
| CH02_03_toCharArray | 수업 | String.toCharArray(buf, 크기) — 크기에 널 문자 자리가 포함됨을 보여 줌 (length() 이면 "Hell", length()+1 이면 "… | NodeMCU 1 |  | OK |
| CH02_04_c_str | 수업 | String.c_str() → const char* (C 문자열) 변환 후 strlen / strcpy 사용 (MQTT client.publish(topic, … | NodeMCU 1 |  | OK |
| CH02_05_NTP_Time | 수업 | NTP 서버(pool.ntp.org)와 시간 동기화 → 1초마다 "YYYY/M/D (요일) H:MM:SS" 시리얼 출력 | NodeMCU 1, 인터넷 되는 WiFi 공유기 | 필요 | OK |

**02_교재_강의_기본실습/CH02_WiFi/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH02_X01_WiFiScan | 자체 | STA 모드로 주변 WiFi를 10초마다 검색해 번호, SSID, RSSI(dBm), 채널, 암호화 방식, BSSID(MAC), 숨김 여부를 시리얼에 표로 출력… | NodeMCU 1 |  | OK |
| CH02_X02_SoftAP_WebServer_LED | 자체 | NodeMCU가 직접 WiFi 핫스팟(SoftAP)이 됨 → 스마트폰/PC를 그 WiFi에 붙이고 브라우저로 http://192.168.4.1 접속. 페이지에 … | NodeMCU 1, 스마트폰 또는 노트북(브라우저), (선택) LED … |  | OK |
| CH02_X03_WiFiStatusCodes | 자체 | ① wl_status_t 상수의 숫자 값과 이름을 표로 출력 (빈칸 문제 대비) ② 지정한 SSID에 접속을 시도하며 0.5초마다 현재 상태를 이름으로 출력, … | NodeMCU 1 |  | OK |

**02_교재_강의_기본실습/CH03_MQTT/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH03_01_mqttText | 수업 | NodeMCU(발행자)가 2초마다 토픽 "nodeMCU/Text"에 "hello world 숫자"를 발행 → 스마트폰 MQTT Dashboard / PC MQT… | NodeMCU 1, 인터넷 되는 WiFi 공유기, (확인용) 스마트폰 … | 필요 | OK |
| CH03_02_mqttTextWill | 수업 | CH03_01 + Will 메시지. 브로커 연결(CONNECT) 때 Will 메시지를 등록해 두면 NodeMCU가 비정상 종료(USB 뽑기 등)될 때 브로커가 … | NodeMCU 1, 인터넷 되는 WiFi 공유기, (확인용) MQTT … | 필요 | OK |

**02_교재_강의_기본실습/CH03_MQTT/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH03_X01_MQTT_SubscribeCallback | 자체 | 토픽 2개 구독 → 메시지가 오면 callback()에서 payload(byte 배열)를 String으로 바꾸고 trim, 토픽별로 분기 처리: nodeMCU/… | NodeMCU 1, 인터넷 되는 WiFi 공유기, (확인용) MQTT … | 필요 | OK |
| CH03_X02_MQTT_Calc_A_Requester | 자체 | 시리얼 모니터에 식 입력(예: 12+34) → 토픽 calc/req 로 발행 → B보드(CH03_X03)가 계산해 calc/res 로 발행 → A가 구독해서 시… | NodeMCU 2 (A=이 스케치, B=CH03_X03), 인터넷 되는… | 필요 | OK |
| CH03_X03_MQTT_Calc_B_Calculator | 자체 | 토픽 calc/req 구독 → 받은 식("12+34")을 파싱·계산 → 결과("12+34=46" 또는 "ERROR: ...")를 calc/res 로 발행하고 시… | NodeMCU 2 (A=CH03_X02, B=이 스케치), 인터넷 되는… | 필요 | OK |

**02_교재_강의_기본실습/CH04_DigitalOutput/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH04_01_DelayBlink | 수업 | delay()로 온보드 LED(D4, 부논리)와 외부 LED(D5, 정논리)를 2초마다 함께 깜박임 | NodeMCU 1, LED 1, 220Ω 저항 1 |  | OK |
| CH04_02_MillisBlink | 수업 | millis()로 온보드 LED(D4)와 외부 LED(D5)를 2초마다 깜박임 (비차단 방식) | NodeMCU 1, LED 1, 220Ω 저항 1 |  | OK |
| CH04_03_SerialLEDCtrl | 수업 | 시리얼 모니터에서 "LED ON" / "LED OFF" 문자열을 받아 온보드·외부 LED 켜고 끄기 (폴링) | NodeMCU 1, LED 1, 220Ω 저항 1 |  | OK |
| CH04_04_RGBSequence | 수업 | 캐소드 공통형 RGB LED를 1초마다 끄기→빨강→초록→파랑→백색 순으로 반복 표시 | NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 저… |  | OK |
| CH04_05_SerialRGBCtrl | 수업 | 시리얼 모니터 숫자 0~4로 RGB LED 색 선택 (0:끄기 1:빨강 2:초록 3:파랑 4:백색) | NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 저… |  | OK |
| CH04_06_MQTT_LED | 수업 | MQTT 토픽 "nodeMCU/LED" 구독, 페이로드 "1"이면 온보드·외부 LED 켜기, 그 외("0")면 끄기 | NodeMCU 1, LED 1, 220Ω 1, 스마트폰 MQTT Das… | 필요 | OK |
| CH04_07_MQTT_RGB | 수업 | 토픽 4개 구독 — nodeMCU/LED(온보드+외부 LED), nodeMCU/Red·Green·Blue(RGB 각 색 ON/OFF) | NodeMCU 1, LED 1 + 220Ω 1, 캐소드 공통형 RGB … | 필요 | OK |

**02_교재_강의_기본실습/CH04_DigitalOutput/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH04_X01_OnboardVsExternalLED | 자체 | 같은 HIGH/LOW를 두 LED에 줬을 때 반대로 켜지는 것을 단계별로 보여 주고, ledOn()/ledOff() 함수로 논리를 감춰 "둘 다 켜기/끄기"를 … | NodeMCU 1, LED 1, 220Ω 1 |  | OK |
| CH04_X02_SequentialLEDs | 자체 | LED 4개를 패턴에 따라 차례로 켬. 시리얼 '1'=한 방향 이동, '2'=왕복, '3'=하나씩 누적 켜기 | NodeMCU 1, LED 4, 220Ω 4 |  | OK |
| CH04_X03_RGBSequence_Millis | 자체 | RGB LED를 1초마다 끄기→빨강→초록→파랑→백색 순으로 반복(delay 없음). 동시에 온보드 LED를 0.25초마다 깜박이고, 시리얼 'P'로 일시정지/재… | NodeMCU 1, 캐소드 공통형 RGB LED 1, 220Ω 3 |  | OK |
| CH04_X04_SerialRGBCommand | 자체 | 한 줄 명령을 받아 RGB 색 설정. R=빨강, G=초록, B=파랑, W=백색, OFF=끄기 | NodeMCU 1, 캐소드 공통형 RGB LED 1, 220Ω 3 |  | OK |
| CH04_X05_SerialUpDown_RGB | 자체 | "Up" 입력마다 끄기→빨강→초록→파랑→백색→끄기… 한 칸 앞으로, "Down" 입력마다 한 칸 뒤로(백색←끄기 로 순환). 현재 색 이름을 시리얼에 출력(Te… | NodeMCU 1, 캐소드 공통형 RGB LED 1, 220Ω 3 |  | OK |

**02_교재_강의_기본실습/CH05_DigitalInput/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH05_00_PinModeDemo | 수업 | D4(GPIO2)를 입력(INPUT 또는 INPUT_PULLUP)으로 설정하고, 값이 바뀔 때마다 시리얼에 출력 → 자석스위치(외부/내부 풀업)·터치센서 배선 … | NodeMCU 1, 자석스위치 또는 터치센서(IM120710023) 또… |  | OK |
| CH05_01_MagneticSwitch_LedBlink | 수업 | 자석스위치가 떨어지면(문 열림, HIGH) LED를 0.5초 간격 점멸(millis), 붙으면(LOW) LED 끄기 | NodeMCU 1, 자석스위치 1, LED 1, 220Ω 1 (+ 외부… |  | OK |
| CH05_02_Touch_RGB | 수업 | 터치할 때마다(HIGH→LOW, 하강 에지) RGB LED를 끄기→빨강→초록→파랑→끄기… 순으로 변경 | NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 … |  | OK |
| CH05_03_Touch_RGB_SerialEdge | 수업 | 터치 입력 시점(1=하강 에지, 2=상승 에지, 3=양쪽 에지)을 시리얼로 선택, 입력 때마다 RGB 색 변경 | NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 … |  | OK |
| CH05_04_PIR_Detect | 수업 | PIR 출력이 LOW→HIGH로 바뀌는 순간(상승 에지) "MOTION DETECTED!!!" 출력 | NodeMCU 1, PIR 센서 DFRobot SEN0171 1 |  | OK |
| CH05_05_PIR_LED | 수업 | PIR 상승 에지에서 문자 출력 + LED 켜기, 하강 에지(출력시간 종료)에서 LED 끄기 | NodeMCU 1, PIR SEN0171 1, LED 1, 220Ω 1 |  | OK |
| CH05_06_PIR_MQTT | 수업 | PIR 상승/하강 에지에서 LED ON/OFF + MQTT로 nodeMCU/pirState(문자열), nodeMCU/ledState("1"/"0") 발행 | NodeMCU 1, PIR SEN0171 1, LED 1, 220Ω 1… | 필요 | OK |
| CH05_07_Touch_MQTT | 수업 | 터치(하강 에지)마다 RGB 색 변경(끄기→빨→초→파) + MQTT로 nodeMCU/touchNum(0~3), nodeMCU/ledColor(색 이름) 발행 | NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 … | 필요 | OK |

**02_교재_강의_기본실습/CH05_DigitalInput/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH05_X01_Button_Debounce | 자체 | 버튼(또는 자석스위치)을 내부 풀업으로 읽고, 50ms 동안 값이 안정될 때만 상태 변화로 인정. 눌림(LOW)마다 외부 LED 토글. 자석스위치 모드면 열림/… | NodeMCU 1, 푸시버튼(택트스위치) 또는 자석스위치 1, LED … |  | OK |
| CH05_X02_EdgeCounter | 자체 | last/current 비교로 하강·상승 에지를 검출해 횟수를 셈. 시리얼 F=하강만, R=상승만, C=양쪽(change) 세기 선택, 0=카운트 초기화, ?=… | NodeMCU 1, 터치센서/푸시버튼/PIR 중 1 |  | OK |
| CH05_X03_Touch_RGB_SerialDirection | 자체 | 시리얼 "1" = 정방향, "2" = 역방향 선택. 터치센서 상승 에지마다 RGB LED를 끄기(0)→빨강(1)→초록(2)→노랑(3)→파랑(4)→백색(5)→끄기… | NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 … |  | OK |
| CH05_X04_PIR_AutoLight_Hold | 자체 | PIR이 HIGH(움직임)이면 LED 켜고, 움직임이 끝난 뒤에도 HOLD_TIME 동안 켜 둠. 유지 중 다시 감지되면 시간이 처음부터 다시 시작(재트리거).… | NodeMCU 1, PIR SEN0171(또는 HC-SR501) 1, … |  | OK |

**02_교재_강의_기본실습/CH06_AnalogInput/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH06_01_TMP36 | 수업 | 2초마다 TMP36 온도센서(A0) 값을 읽어 섭씨 온도로 환산해 시리얼 출력 | NodeMCU 1, TMP36 1 |  | OK |
| CH06_02_VarR | 수업 | 1초마다 가변저항(A0) 10비트 ADC 값(0~1023)과 전압(mV)을 시리얼 출력 | NodeMCU 1, 10k옴 가변저항 1 |  | OK |
| CH06_03_DHT22 | 수업 | 2초마다 DHT22 온도·습도를 읽어 시리얼 출력 (읽기 실패 시 메시지) | NodeMCU 1, DHT22(AM2302) 1  (센서 단품이면 10… |  | OK |
| CH06_04_DHT22_SerialMonitor | 수업 | 시리얼 입력 1/2/3 → DHT22 온도 / 습도 / 온도+습도 출력 | NodeMCU 1, DHT22(AM2302) 1 |  | OK |
| CH06_05_VarR_RGBLED | 수업 | 0.5초마다 가변저항 ADC 값 구간에 따라 RGB LED 색 표시 0~204 꺼짐 / 205~409 빨강 / 410~614 초록 / 615~819 파랑 / 8… | NodeMCU 1, 10k옴 가변저항 1, 캐소드 공통형 3색 RGB … |  | OK |
| CH06_06_MQTT_TMP36 | 수업 | 2초마다 TMP36 온도를 읽어 시리얼 출력 + MQTT 토픽 nodeMCU/tmp36/Temp 로 발행 | NodeMCU 1, TMP36 1, 스마트폰 MQTT Dashboard… | 필요 | OK |

**02_교재_강의_기본실습/CH06_AnalogInput/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH06_X01_MapPercent | 자체 | 0.5초마다 가변저항 ADC 값(0~1023)을 map()으로 0~100% 로 변환, 전압(mV)·막대그래프와 함께 출력 | NodeMCU 1, 10k옴 가변저항 1 |  | OK |
| CH06_X02_TempThreshold_RGB | 자체 | 2초마다 온도(TMP36 또는 DHT22 선택)를 읽어 온도 < LOW_TEMP → 파랑 / LOW_TEMP~HIGH_TEMP → 초록 / > HIGH_TEMP… | NodeMCU 1, TMP36 1 (또는 DHT22 1), 캐소드 공통… |  | OK |
| CH06_X03_DHT22_Diagnostic | 자체 | 2.5초 간격으로 아래 3가지를 번갈아 출력해 원인을 좁힌다 [A] 라이브러리 없이 센서 40비트 원시 데이터 5바이트를 직접 읽어 - 체크섬 확인, DHT22… | NodeMCU 1, DHT22(AM2302) 1 (센서 단품이면 10k… |  | OK |
| CH06_X04_SerialSensorQuery | 자체 | 시리얼 명령 문자열을 받아 요청한 센서 값만 응답 TEMP 또는 dhtTemp        → DHT22 온도 HUMI 또는 dhtHumi        → DH… | NodeMCU 1, DHT22 1, TMP36 1 |  | OK |

**02_교재_강의_기본실습/CH07_PWM_Servo/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH07_00_MapServoSnippet | 수업 | 가변저항 ADC 값을 map()으로 0~180(강의 예시)과 0~255(교재 예시)로 변환해 출력, 0~180 값으로 서보 이동 | NodeMCU 1, 10k옴 가변저항 1, SG90 서보 1 |  | OK |
| CH07_01_PWM_LEDFade | 수업 | PWM 듀티비 0→1023 증가(밝아짐), 1초 대기, 1023→0 감소(어두워짐), 1초 대기 반복 | NodeMCU 1, LED 1, 220옴 저항 1 |  | OK |
| CH07_02_VarR_PWM_LED | 수업 | 0.1초마다 가변저항 ADC 값(0~1023)을 그대로 PWM 듀티비(0~1023)로 출력 → LED 밝기 제어 | NodeMCU 1, 10k옴 가변저항 1, LED 1, 220옴 저항 1 |  | OK |
| CH07_03_Servo_NoLib | 수업 | 서보 라이브러리 없이 digitalWrite + delayMicroseconds 로 20ms 주기 펄스를 만들어 가변저항 값(0~1023)에 따라 서보 0~18… | NodeMCU 1, SG90 서보 1, 10k옴 가변저항 1 |  | OK |
| CH07_04_Servo_Lib | 수업 | Servo 라이브러리로 가변저항 값(0~1023)을 0~180도로 매핑해 서보 위치 제어 | NodeMCU 1, SG90 서보 1, 10k옴 가변저항 1 |  | OK |
| CH07_05_MQTT_PWM_LED | 수업 | MQTT 토픽 nodeMCU/pwmLED 를 구독, 수신 숫자 문자열(0~1023)을 toInt() 해서 LED PWM 밝기 제어 | NodeMCU 1, LED 1, 220옴 저항 1, 스마트폰 MQTT … | 필요 | OK |
| CH07_06_RGB_RandomColor | 수업 | 0.5초마다 random(256)으로 R,G,B 값(0~255)을 만들어 RGB LED에 PWM 출력 (8비트 범위) | NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220옴 저… |  | OK |

**02_교재_강의_기본실습/CH07_PWM_Servo/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH07_X01_Serial_LED_PWM | 자체 | 시리얼로 0~1023 숫자를 받아 LED PWM 듀티비로 출력 (범위 밖 값은 제한, 숫자 아님은 무시) 추가 명령: ON(1023) / OFF(0) / 50%… | NodeMCU 1, LED 1, 220옴 저항 1 |  | OK |
| CH07_X02_Serial_ServoAngle | 자체 | 시리얼로 0~180 숫자를 받아 서보를 해당 각도로 이동 (범위 밖은 제한, 숫자 아님은 무시) 추가 명령: L(0도) / C(90도) / R(180도) / ?… | NodeMCU 1, SG90 서보 1 |  | OK |
| CH07_X03_Pot_Servo_Lib | 자체 | 가변저항 ADC 값을 0~180도로 매핑해 서보 이동. ADC 평균(8회)으로 잡음 감소, 각도가 DEADBAND 이상 바뀔 때만 이동·출력 (서보 떨림·시리얼… | NodeMCU 1, SG90 서보 1, 10k옴 가변저항 1 |  | OK |
| CH07_X04_Serial_RGB_Mix | 자체 | "255,128,0" 형식(각 0~255, 쉼표 구분, 공백 허용)을 받아 RGB LED 에 PWM 출력 색 이름 명령: RED GREEN BLUE YELLOW… | NodeMCU 1, 캐소드 공통형 RGB LED 1, 220옴 저항 3 |  | OK |
| CH07_X05_ColorPicker_Serial | 자체 | Color Picker 전송 포맷 "rgba(rrr, ggg, bbb, 1)" 문자열을 시리얼로 받아 파싱 → RGB LED PWM 출력 - 공백 위치/개수에 … | NodeMCU 1, 캐소드 공통형 RGB LED 1, 220옴 저항 3 |  | OK |
| CH07_X06_ColorPicker_MQTT | 자체 | MQTT 앱 Color Picker 가 토픽 nodeMCU/rgba 로 보내는 "rgba(rrr, ggg, bbb, 1)" 을 구독·파싱해 RGB LED PWM… | NodeMCU 1, 캐소드 공통형 RGB LED 1, 220옴 저항 3… | 필요 | OK |

**02_교재_강의_기본실습/CH08_HWInterrupt/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH08_00_ISRForm | 수업 | attachInterrupt / detachInterrupt / interrupts / noInterrupts 사용법을 한 스케치로 확인 - D4 입력이 FAL… | NodeMCU 1, 터치스위치(IM120710023) 또는 푸시버튼 1 |  | OK |
| CH08_01_DoorPolling | 수업 | 자석스위치 상태를 loop에서 계속 읽어(폴링) 문 열림/닫힘 출력 + LED 표시(교재판) | NodeMCU 1, 자석스위치(리드스위치) 1, 220Ω 2, LED 1 |  | OK |
| CH08_02_DoorInterrupt | 수업 | 자석스위치 상태가 바뀔 때(CHANGE)만 ISR doorChange()가 실행되어 플래그를 세우고, loop는 플래그가 있을 때만 문 열림/닫힘 출력 + LE… | NodeMCU 1, 자석스위치 1, 220Ω 2, LED 1 |  | OK |
| CH08_03_PIRPolling | 수업 | PIR 출력을 폴링으로 읽어 이전 LOW → 현재 HIGH 순간(상승 에지)에 "움직임 감지!!!" 출력 | NodeMCU 1, SEN0171 PIR 동작감지 센서 1 |  | OK |
| CH08_04_PIRExtINT | 수업 | PIR 출력이 LOW→HIGH(RISING)일 때 하드웨어 인터럽트로 "움직임 감지!!!" 출력, loop는 비어 있음 | NodeMCU 1, SEN0171 PIR 동작감지 센서 1 |  | OK |
| CH08_05_PIRChangeLED | 수업 | CHANGE 인터럽트 + ISR 안에서 digitalRead로 RISING/FALLING 구분 HIGH(움직임 감지) → 문자 출력 + LED 켜기 / LOW(… | NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1 |  | OK |
| CH08_06_TouchRGB | 수업 | 터치스위치를 터치할 때마다(FALLING) 끄기→빨강→초록→파랑→끄기… 순서로 RGB LED 순차 점등 | NodeMCU 1, 터치스위치 IM120710023 1, 캐소드 공통형… |  | OK |
| CH08_07_MQTT_PIR | 수업 | PIR CHANGE 인터럽트 → ISR은 플래그만 세팅 → loop에서 시리얼 출력·LED 제어·MQTT 발행 nodeMCU/pirState : "움직임이 감지… | NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1… | 필요 | OK |

**02_교재_강의_기본실습/CH08_HWInterrupt/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH08_X01_ButtonToggleDebounce | 자체 | 버튼(또는 터치)을 누를 때마다 LED ON/OFF 토글. ISR은 플래그만 세우고, loop에서 millis()로 DEBOUNCE_MS 안의 중복 입력(채터링… | NodeMCU 1, 푸시버튼(또는 터치스위치) 1, LED 1, 220… |  | OK |
| CH08_X02_EdgeModeSelect | 자체 | 시리얼 명령으로 인터럽트 모드 변경(detachInterrupt → attachInterrupt), ISR이 볼 때마다 핀 값과 횟수를 기록 → loop에서 출… | NodeMCU 1, 터치스위치 또는 PIR 또는 푸시버튼 1 |  | OK |
| CH08_X03_InterruptCounter | 자체 | 입력 핀의 FALLING 인터럽트 횟수를 ISR에서 셈. loop는 1초마다 임계 구역 안에서 "총 횟수"와 "최근 1초 횟수"를 복사·초기화하여 출력 (PIR… | NodeMCU 1, 터치스위치/버튼/PIR 중 1 |  | OK |
| CH08_X04_ModeChange | 자체 | 터치/버튼 FALLING 인터럽트마다 mode 0→1→2→3→0 순환 (loop에서 millis 디바운스) mode 0: LED 끄기 / 1: LED 켜기 / … | NodeMCU 1, 터치스위치(IM120710023) 또는 버튼 1, … |  | OK |
| CH08_X05_DoorChangeLED | 자체 | 문이 열리면(HIGH) "Door is open !!!" + LED 켜기 + 열림 횟수 증가, 닫히면(LOW) "Door is closed !!!" + LED … | NodeMCU 1, 자석스위치(리드스위치) 1, 220Ω 2, LED 1 |  | OK |

**02_교재_강의_기본실습/CH09_TimerInterrupt/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH09_01_TickerLEDBlink | 수업 | Ticker 타이머 인터럽트로 2초마다 D5 LED 반전 (2초 켜짐 / 2초 꺼짐), loop는 비어 있음 | NodeMCU 1, LED 1, 220Ω 1 |  | OK |
| CH09_02_PIRTicker10s | 수업 | PIR RISING 하드웨어 인터럽트로 움직임 감지 → Ticker 1초 타이머 시작 → | NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1 |  | OK |
| CH09_03_PIRHWTimer1 | 수업 | PIR RISING 인터럽트 → 하드웨어 Timer1을 1초 주기로 시작(TIM_DIV16, 5,000,000틱) → | NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1 |  | OK |
| CH09_04_RGBTicker1s | 수업 | Ticker 1초(attach_ms(1000)) 인터럽트마다 colorSelect 0→1→2→3→0 순환, loop에서 끄기→빨강→초록→파랑→끄기… 표시 | NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 3 |  | OK |
| CH09_05_RGBTicker100ms | 수업 | Ticker 0.1초(attach_ms(100)) 인터럽트를 ISR 안에서 10번 세어(=1초) 색 변경 끄기→빨강→초록→파랑→끄기… (짧은 주기 타이머로 긴 … | NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 3 |  | OK |
| CH09_06_StopWatchHWTimer10ms | 수업 | 시리얼로 분 값을 입력하면 하드웨어 Timer1(10ms 주기)로 스톱워치 동작, "countMS==> 분:초.1/100초" 형식으로 출력, 입력한 분에 도달하… | NodeMCU 1 (USB만) |  | OK |
| CH09_07_MQTTPIRTicker | 수업 | PIR RISING 인터럽트 → Ticker 1초 타이머로 10초 동안 LED 켬. ISR은 플래그(motionDetection, timerProgress, t… | NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1… | 필요 | OK |
| CH09_09_DelayVsMillis | 수업 | delay() 방식과 millis() 방식 LED 깜박임 비교. 시리얼 "D" = delay 방식(차단 — 깜박이는 동안 버튼/시리얼 반응 느림), "M" = … | NodeMCU 1, LED 1, 220Ω 1, 버튼 1 (버튼 없어도 … |  | OK |

**02_교재_강의_기본실습/CH09_TimerInterrupt/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH09_X01_TickerDHT22 | 자체 | Ticker가 READ_SEC(기본 2초)마다 readFlag만 세우고, loop에서 DHT22 온도·습도를 읽어 출력. (DHT 읽기는 약 250ms 걸리고 … | NodeMCU 1, DHT22(AM2302) 1, (모듈이 아니면 10… |  | OK |
| CH09_X02_TwoTickers | 자체 | ledTicker.attach_ms(500)  → 콜백에서 LED 반전 (실험 9-1 방식) sensorTicker.attach(2)    → 플래그만 세우고 … | NodeMCU 1, LED 1, 220Ω 1, DHT22 1 |  | OK |
| CH09_X03_Timer1TickCalc | 자체 | 시리얼로 주기(ms)를 입력하면 세 분주별 ticks 값을 계산해 표로 출력하고, 가능한 분주(작은 분주 우선 = 더 정밀)로 Timer1을 시작. 직접 분주 … | NodeMCU 1, LED 1, 220Ω 1 (LED 없어도 시리얼로 … |  | OK |
| CH09_X04_TouchTimerRGB | 자체 | 터치스위치 CHANGE 인터럽트 (터치=하강에지, 뗌=상승에지) - 하강에지(터치): 0.2초 타이머 인터럽트 시작 → 5번(1초)마다 RED→GREEN→BLU… | NodeMCU 1, 터치스위치(IM120710023) 1, 캐소드 공통… |  | OK |
| CH09_X05_Countdown | 자체 | 시리얼로 초(또는 "분:초")를 입력하면 1초마다 남은 시간을 mm:ss로 출력, 0이 되면 "TIME UP!!!" + LED 0.2초 깜박임 ALARM_SEC… | NodeMCU 1, LED 1, 220Ω 1 |  | OK |

**02_교재_강의_기본실습/CH10_I2C_LCD/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH10_01_I2CScanner | 수업 | I2C 주소 1~126을 차례로 호출해 응답한 장치 주소를 시리얼에 출력 (5초마다 반복) | NodeMCU 1, BH1750FVI 조도센서 1 (I2C LCD를 같… |  | OK |
| CH10_02_BH1750Serial | 수업 | BH1750FVI 조도값을 Wire로 직접 읽어 (상위*256+하위)/1.2 lux 를 시리얼 모니터/플로터에 출력 | NodeMCU 1, BH1750FVI 1 |  | OK |
| CH10_03_LCDCounter | 수업 | I2C LCD 1행에 "Welcome I2C LCD", 2행에 0~100 을 1초마다 1씩 증가 표시(반복) | NodeMCU 1, I2C 16x2 문자 LCD 1 (주소 0x27) |  | OK |
| CH10_04_BH1750LCD | 수업 | BH1750FVI 조도값을 읽어 "lux : 500.23" 형식으로 시리얼과 I2C LCD 2행에 출력 | NodeMCU 1, BH1750FVI 1, I2C 16x2 문자 LCD… |  | OK |
| CH10_05_LCDCustomChar | 수업 | 사용자 정의문자 ↑(ID 0), ↓(ID 1) 생성. 0~100 카운트, 짝수면 ↑ 홀수면 ↓ 표시 ("5-->↓") | NodeMCU 1, I2C 16x2 문자 LCD 1 |  | OK |
| CH10_06_SerialToLCD | 수업 | 시리얼 입력 "열 행 문자열" 을 분리해 LCD 의 (열, 행) 위치에 문자열 표시 | NodeMCU 1, I2C 16x2 문자 LCD 1 |  | OK |
| CH10_07_MQTTLight | ? |  |  |  | OK |
| CH10_08_LCDHelloWorld | 수업 | I2C LCD 1행 1열에 "Hello, World!" 출력 — LCD 배선·주소 확인용 최소 코드 | NodeMCU 1, I2C 16x2 문자 LCD 1 |  | OK |
| CH10_09_LCDFuncDemo | 수업 | setCursor(4,0)+print("KOREATECH"), write(97)↔print(97) 차이, scrollDisplayRight/Left, creat… | NodeMCU 1, I2C 16x2 문자 LCD 1 |  | OK |

**02_교재_강의_기본실습/CH10_I2C_LCD/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH10_X01_I2CScanner_LCDCheck | 자체 | I2C 주소 1~126 스캔 → 0x27/0x3F 이면 "LCD 0x27 found", 0x23/0x5C 이면 "BH1750 ... found" 출력. LCD … | NodeMCU 1, I2C 16x2 LCD 1, (BH1750FVI 1… |  | OK |
| CH10_X02_DHT22_LCD | 자체 | DHT22 온도·습도를 2초마다 읽어 LCD 1행 "Temp: 24.5°C", 2행 "Humi: 40.1 %" 표시 + 시리얼 출력. 도(°) 기호는 ① 사용자… | NodeMCU 1, DHT22 1, I2C 16x2 LCD 1 |  | OK |
| CH10_X03_LuxLCD_Padding | 자체 | BH1750 조도를 2초마다 읽어 LCD 2행에 "lux : 99.17" 를 16칸 공백 패딩하여 표시 (1000.00 → 99.17 처럼 자릿수가 줄어도 뒤 … | NodeMCU 1, BH1750FVI 1, I2C 16x2 LCD 1 |  | OK |
| CH10_X04_SerialTextRowCol_LCD | 자체 | 시리얼 입력 "문자열 행(1~2) 열(1~16)" → LCD 해당 위치에 문자열 표시. 문자열이 GetLight / GetTemp / GetHumi 이면 조도(… | NodeMCU 1, I2C 16x2 LCD 1, BH1750FVI 1,… |  | OK |
| CH10_X05_LuxThreshold_LCD | 자체 | BH1750 조도를 1초마다 읽어 lux < 100 이면 LCD 2행에 "DARK", 이상이면 "BRIGHT" 표시. DARK 일 때 LED(기본: 온보드 D4… | NodeMCU 1, BH1750FVI 1, I2C 16x2 LCD 1,… |  | OK |
| CH10_X06_ShowLCD_Helper | 자체 | showLCD(String line1, String line2) — 두 줄을 16칸 공백 패딩/잘라서 한 번에 출력(clear 깜빡임 없음). showLCDAt… | NodeMCU 1, I2C 16x2 LCD 1 |  | OK |

**02_교재_강의_기본실습/CH11_SPI_NFC/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH11_01_TagDataRead | 수업 | 태그를 대면 UID, SAK, PICC 타입, 1K 데이터 블록 전체(섹터 15→0)를 시리얼 모니터에 출력 | NodeMCU 1, RFID-RC522(MFRC522) 1, MIFAR… |  | OK |
| CH11_02_MyUidReg | 수업 | 처음 댄 태그 UID 를 마스터로 등록 → 이후 등록 태그면 "Access Granted !!!!", 아니면 "Access Denied !!!!" | NodeMCU 1, RFID-RC522 1, MIFARE 태그 2개 이상 |  | OK |
| CH11_03_StringWriteRead | 수업 | 시리얼 1=블록 2에 "Welcome Arduino" 쓰기, 2=블록 2 지우기(0x00×16), 3=태그 정보 덤프. 쓰기 전/후 블록을 읽어 ASCII 로 … | NodeMCU 1, RFID-RC522 1, MIFARE Classic… |  | OK |
| CH11_04_DataUpdate | 수업 | 블록 2의 하위 4바이트(byte12~15, 빅엔디언)를 정수로 사용. 시리얼 1=태깅마다 +100, 2=0 으로 초기화, 3=덤프. | NodeMCU 1, RFID-RC522 1, MIFARE Classic… |  | OK |
| CH11_05_MQTT_nfcMonitor | 수업 | 실험 11-4(블록 2 하위 4바이트 +100/0/덤프)와 같고, 태깅한 UID 와 새 값을 MQTT 로 발행 nodeMCU/nfcId  ← "<UID> 님이 … | NodeMCU 1, RFID-RC522 1, MIFARE 태그, (스마… | 필요 | OK |

**02_교재_강의_기본실습/CH11_SPI_NFC/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH11_X01_UidHexString | 자체 | 태그 UID 를 2자리씩 0 을 채운 대문자 HEX String 으로 변환해 출력 (예: 0A 7F 03 D3 → "0A7F03D3"). uid.size(4/7… | NodeMCU 1, RFID-RC522 1, MIFARE 태그 |  | OK |
| CH11_X02_RegisteredCard_RGB | 자체 | 미리 등록한 UID 목록과 비교 → 등록 카드면 초록 LED + "Access Granted", 미등록이면 빨강 LED + "Access Denied". LED… | NodeMCU 1, RFID-RC522 1, MIFARE 태그 2개 이… |  | OK |
| CH11_X03_CardAction_LED | 자체 | 카드 A UID 를 대면 LED 켜기, 카드 B UID 를 대면 LED 끄기, 그 외 카드는 "Unknown card" 출력. UID 를 미리 모르면 LEARN… | NodeMCU 1, RFID-RC522 1, MIFARE 태그 2개, … |  | OK |
| CH11_X04_UID_LCD | 자체 | 태그를 대면 LCD 1행 "UID:97705AD3", 2행 "Tag count: 3" (+ 등록 카드면 "OK", 아니면 "NO") 표시. 3초 동안 태그가 없… | NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1… |  | OK |
| CH11_X05_DateTimeTag_Serial | 자체 | 시리얼 1 = 블록 62 상위(앞) 10바이트에 날짜 "2026/11/10", 블록 61 상위 8바이트에 시간 "hh:mm:ss" 쓰기 2 = 블록 62 상위 … | NodeMCU 1, RFID-RC522 1, MIFARE Classic… |  | OK |
| CH11_X06_DateTimeTag_NTP | 자체 | 시리얼 1 = NTP(pool.ntp.org) 시각으로 블록 62 상위 10바이트에 날짜 "2026/11/10", 블록 61 상위 8바이트에 "hh:mm:ss"… | NodeMCU 1, RFID-RC522 1, MIFARE Classic… | 필요 | OK |

**02_교재_강의_기본실습/CH12_UART/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH12_01_SerialLED_readStringUntil | 수업 | 시리얼 모니터에서 "LED ON"/"LED OFF" 입력 → 온보드 LED 켜기/끄기 (폴링 방식, Serial.readStringUntil('\n') 사용) | NodeMCU 1 |  | OK |
| CH12_02_SerialLED_read | 수업 | 시리얼 모니터에서 "LED ON"/"LED OFF" 입력 → 온보드 LED 켜기/끄기 (폴링 방식, Serial.read() 로 1바이트씩 읽어 '\n' 이면 … | NodeMCU 1 |  | OK |
| CH12_03_SerialLED_serialEvent | 수업 | 시리얼 모니터에서 "LED ON"/"LED OFF" 입력 → 온보드 LED 켜기/끄기 (시리얼 인터럽트 방식 = serialEvent() 콜백 + readStr… | NodeMCU 1 |  | OK |
| CH12_04_SerialRGB_singleValue | 수업 | 시리얼 모니터에서 숫자 1문자 입력 → LED / 3색 LED 제어 | NodeMCU 1, LED 1, 캐소드 공통 3색 RGB LED 1, … |  | OK |
| CH12_05_SerialFrame_LED_RGB | 수업 | 사용자 전송 프레임 "@센서명#값!" 으로 LED ON/OFF, RGB LED 색 제어 @LED#1! = LED 켜기, @LED#0! = 끄기, @RGB#rrr… | NodeMCU 1, LED 1, 캐소드 공통 3색 RGB LED 1, … |  | OK |
| CH12_06_MQTT_DashboardChat | ? |  |  |  | OK |

**02_교재_강의_기본실습/CH12_UART/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH12_X01_UARTChat_A | 자체 | 보드 A 와 보드 B 를 SoftwareSerial 로 교차 연결해 양방향 채팅. 각 보드의 시리얼 모니터(창 2개)에 입력한 문장이 상대 보드 시리얼 모니터에… | NodeMCU 2 (A, B), 점퍼선 3, USB 케이블 2, PC … |  | OK |
| CH12_X02_UARTChat_B | 자체 | 보드 A 와 보드 B 를 SoftwareSerial 로 교차 연결해 양방향 채팅. 각 보드의 시리얼 모니터(창 2개)에 입력한 문장이 상대 보드 시리얼 모니터에… | NodeMCU 2 (A, B), 점퍼선 3, USB 케이블 2, PC … |  | OK |
| CH12_X03_UARTReqRes_A_Requester | 자체 | A 가 "TEMP?" 요청을 보내면 B(CH12_X04)가 "TEMP=24.5" 처럼 응답. ① 주기 자동 요청(AUTO_INTERVAL, 0 이면 끔) ② 시… | NodeMCU 2, 점퍼선 3 |  | OK |
| CH12_X04_UARTReqRes_B_Responder | 자체 | A(CH12_X03)에서 온 요청 한 줄을 분석해 응답 한 줄 회신 "TEMP?"   → "TEMP=24.5" (TMP36 on A0, 교재 13-3 환산식. … | NodeMCU 2, (선택) TMP36 1, (선택) LED 1 + 1… |  | OK |
| CH12_X05_FrameParser_Assign13 | 자체 | 시리얼 모니터 한 줄 = 프레임 하나. 형식 검사 후 센서명/값 분리하여 실행 !LED@ON#  !LED@OFF#  → 외부 LED 켜기/끄기 !LEDPWM@0… | NodeMCU 1, LED 1, 1KΩ 1 |  | OK |
| CH12_X06_FrameParser_MultiFrame | 자체 | 한 글자씩 받아 '!' 에서 프레임 시작, '#' 에서 프레임 완성 → processFrame(이름, 값) - 한 줄에 여러 프레임: !LED@ON#!LEDPW… | NodeMCU 1, LED 1, 1KΩ 1 (LED 없이도 시리얼 출력… |  | OK |

**02_교재_강의_기본실습/CH13_Bluetooth/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH13_01_BT_ATcommand | 수업 | PC 시리얼 모니터 ↔ NodeMCU ↔ HC-06 중계. 시리얼 모니터에서 AT 커맨드를 입력하면 Serial3(SoftwareSerial)로 HC-06 에 … | NodeMCU 1, HC-06 1 |  | OK |
| CH13_02_BT_PhonePairing | 수업 | 스마트폰 "Serial Bluetooth Terminal" 앱 → HC-06 → NodeMCU 로 받은 문자열을 시리얼 모니터에 "input value : ..… | NodeMCU 1, HC-06 1, 스마트폰(Android, Seria… |  | OK |
| CH13_03_BT_SensorCtrl_Frame | ? |  |  |  | OK |
| CH13_04_BT_MQTT_Monitoring | ? |  |  |  | OK |

**02_교재_강의_기본실습/CH13_Bluetooth/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH13_X01_BT_ATRelay_Baud | 자체 | 시리얼 모니터 ↔ HC-06 양방향 중계 (AT 설정, 폰과 연결 후에는 채팅도 가능) + '#' 로 시작하는 줄은 HC-06 으로 보내지 않고 NodeMCU … | NodeMCU 1, HC-06 1 |  | OK |
| CH13_X02_BT_Serial_LEDPWM_DHT_Frame | 자체 | 시리얼 모니터(Serial)와 스마트폰 BT(Serial3) 양쪽에서 프레임을 받아 같은 processFrame() 으로 처리 !LED@ON# / !LED@OF… | NodeMCU 1, HC-06 1, LED 1 + 1KΩ 1, DHT2… |  | OK |

**02_교재_강의_기본실습/CH14_LoRa/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH14_01_SoftwareSerial_Basic | 수업 | SoftwareSerial Serial2(12,14) 선언 → begin(115200) → LoRa 모듈에 "AT" 한 번 송신(print) → 모듈 응답을 1… | NodeMCU 1, RYLR896 1 |  | OK |
| CH14_02_LoRa_ATcommand | 수업 | 시리얼 모니터 ↔ LoRa 모듈(RYLR896) 바이트 중계. 모니터에 AT 커맨드를 직접 입력해서 모듈 설정 변경/확인. 두 보드에 모두 올리면 손으로 AT+… | NodeMCU 1, RYLR896 1 (대화 실험은 각 2개) |  | OK |
| CH14_03_LoRa_Tx_SimpleMessage | 수업 | 엔드 노드(주소 115). setup에서 AT 명령으로 LoRa 설정 후 2초마다 게이트웨이(116)로 "Welcome to Koreatech N" 송신 (N은… | NodeMCU 1, RYLR896 1  (짝: CH14_04_LoRa_… |  | OK |
| CH14_04_LoRa_Rx_SimpleMessage | 수업 | 게이트웨이(주소 116). LoRa로 받은 줄을 출력하고 "+RCV=" 줄이면 콤마 위치(indexOf/substring)로 송신주소·길이·데이터(Payload… | NodeMCU 1, RYLR896 1  (짝: CH14_03_LoRa_… |  | OK |
| CH14_05_LoRa_BiDir_EndNode | 수업 | 엔드 노드(주소 115). 게이트웨이(116)에서 온 명령에 따라 "DHT" → DHT22 온습도를 읽어 게이트웨이로 회신 / "LED ON"·"LED OFF"… | NodeMCU 1, RYLR896 1, DHT22 1  (짝: CH14… |  | OK |
| CH14_06_LoRa_BiDir_Gateway | 수업 | 게이트웨이(주소 116). 시리얼 모니터에 입력한 한 줄을 엔드 노드(115)로 AT+SEND, 엔드 노드가 보낸 +RCV 응답(온습도 등)을 파싱해 출력 | NodeMCU 1, RYLR896 1  (짝: CH14_05_LoRa_… |  | OK |
| CH14_07_LoRa_MQTT_Gateway | ? |  |  |  | OK |

**02_교재_강의_기본실습/CH14_LoRa/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH14_X01_AT_ConfigChecker | 자체 | (1) 수정 구간의 값으로 LoRa 모듈 설정(APPLY_CONFIG = true일 때) (2) AT, AT+ADDRESS?, AT+NETWORKID?, AT+… | NodeMCU 1, RYLR896 1 |  | OK |
| CH14_X02_LoRa_SymmetricChat | 자체 | 두 보드에 "같은 코드"를 올리고 수정 구간의 MY_ADDRESS / PEER_ADDRESS 만 서로 바꿔 줌. 시리얼 모니터에 한 줄 입력 → AT+SEND=… | NodeMCU 2, RYLR896 2 (각 보드 PC USB 연결, 시… |  | OK |
| CH14_X03_RCV_ParserDemo | 자체 | "+RCV=주소,길이,데이터,RSSI,SNR" 문자열을 시리얼로 입력받아 주소 / 길이 / 데이터 / RSSI / SNR 을 분리해 출력. (A) 수업 방식(세… | NodeMCU 1 (LoRa 모듈 불필요) |  | OK |

**02_교재_강의_기본실습/CH15_Sleep/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH15_00_SleepSnippets | 수업 | 원문 조각 3종을 한 스케치에 모으고 DEMO_MODE로 골라 실행 1 = 깊은 수면 타이머 깨우기 ESP.deepSleep(stime) 60초 (D0↔RST … | NodeMCU 1 (+ 모드1: 점퍼선 D0-RST, 모드2: 터치스위… |  | OK |
| CH15_01_DHT22_Serial | 수업 | 2초마다 DHT22 온도·습도를 읽어 시리얼 모니터에 출력 (수면모드 실습의 기본 틀) | NodeMCU 1, DHT22 1 |  | OK |
| CH15_02_DeepSleep_TimerWake | 수업 | 2초마다 DHT22 온습도를 읽어 출력, 5번 읽은 뒤 30초 깊은 수면(ESP.deepSleep(30000000)). 30초 뒤 D0(GPIO16)가 LOW를… | NodeMCU 1, DHT22 1, 점퍼선 1 (D0-RST) |  | OK |
| CH15_03_DeepSleep_ExternalWake | 수업 | 깨어나면 DHT22 온습도를 한 번 읽어 출력 → 무기한 깊은 수면 ESP.deepSleep(0). RST 에 연결한 터치스위치를 터치했다 떼면(상승 에지) 재… | NodeMCU 1, DHT22 1, 터치스위치(IM120710023) 1 |  | OK |
| CH15_04_MQTT_DeepSleep | ? |  |  |  | OK |
| CH15_05_ModemSleep_DHT22_NTP | 수업 | 모뎀 수면(WiFi OFF) 상태에서 1초마다 온보드 LED 토글. 20회마다 모뎀 수면에서 깨어나 WiFi 접속 → NTP(pool.ntp.org) 날짜·시간… | NodeMCU 1, DHT22 1 (온보드 LED 사용) | 필요 | OK |
| CH15_06_MQTT_ModemSleep | ? |  |  |  | OK |

**02_교재_강의_기본실습/CH15_Sleep/_EXTRA_자체제작/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| CH15_X01_DeepSleep_ResetReason_RTC | 자체 | 깨어날 때마다 (1) 리셋(깨어난) 원인 출력: 타이머 깨우기 / 외부 리셋(RST) / 전원 인가 등 (2) RTC 사용자 메모리(ESP.rtcUserMemo… | NodeMCU 1, 점퍼선 1 (D0-RST) |  | OK |
| CH15_X02_ModemSleep_LED_Basic | 자체 | WiFi.forceSleepBegin()(모뎀 수면, WiFi OFF) ↔ WiFi.forceSleepWake()(WiFi ON)를 번갈아 실행. 모뎀 수면 중… | NodeMCU 1 (온보드 LED 사용, 배선 없음) |  | OK |
| CH15_X03_Assign15_TouchRGB_DeepSleep | 자체 | 부팅(=깨어남) 시 기본 빨간색 켜기. 시리얼 "1" → 터치스위치 하강 에지(HIGH→LOW)마다 색 변화 시리얼 "2" → 터치스위치 상승 에지(LOW→HI… | NodeMCU 1, 3색 RGB LED(캐소드 공통) 1 + 저항 22… |  | OK |

## 03_실제수업_과제 (54)


**03_실제수업_과제/T04_MQTT_RGB_UpDown/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T04_A_MQTT_Original | 자체 | MQTT 앱 Radio Buttons 에서 "Up" 을 보내면 끄기→빨간색→초록색→파란색→백색→끄기… 한 칸 앞으로, "Down" 을 보내면 한 칸 뒤로(끄기←… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, … | 필요 | OK |
| T04_B_Serial | 자체 | 시리얼 모니터에서 Up 입력 → 끄기→빨간색→초록색→파란색→백색→끄기… 한 칸 앞으로, Down 입력 → 한 칸 뒤로. 현재 색을 "[Text Log] 색" 으… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |
| T04_C_LoRa_A_Gateway | 자체 | A(주소 116) 시리얼 모니터에 Up / Down 입력 → LoRa로 B(115)에 전송 (Radio Buttons 대체). B가 회신한 @COLOR#RED!… | NodeMCU 1, RYLR896 1   (짝: T04_C_LoRa_B… |  | OK |
| T04_C_LoRa_B_EndNode | 자체 | B(주소 115)가 A(116)에서 온 Up/Down(대소문자 무시)에 따라 RGB 색 상태 0~4를 한 칸씩 이동 (끄기→빨간색→초록색→파란색→백색→끄기, D… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |
| T04_X1_Serial_PWMFade | 자체 | Up/Down 으로 끄기→빨강→초록→파랑→백색 순환은 원 과제와 같고, 색이 바뀔 때 FADE_MS 동안 FADE_STEPS 단계로 analogWrite 값을 … | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |
| T04_X2_Serial_StepNamedAuto | 자체 | 기본 Up/Down 에 더해 Up 3 / Down 2   : N칸 한꺼번에 이동 Set 2 / Set RED : 상태 번호(0~4) 또는 색 이름(OFF/RED… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |

**03_실제수업_과제/T05_MQTT_Touch_RGB/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T05_A_MQTT_Original | 자체 | 시리얼 모니터에 1 입력 → 정방향 모드: 터치 상승 에지마다 끄기(0)→빨간색(1)→초록색(2)→노란색(3) →파란색(4)→백색(5)→끄기(0)… / 2 입력… | NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + … | 필요 | OK |
| T05_B_Serial | 자체 | 시리얼 1 = 정방향, 2 = 역방향(기본 1). 터치 상승 에지마다 색 한 칸 이동 (끄기0→빨강1→초록2→노랑3→파랑4→백색5). 매번 "[Progress]… | NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + … |  | OK |
| T05_C_LoRa_A_Gateway | 자체 | B(115)가 터치마다 보내는 @TOUCH#<횟수>,<색>! 를 받아 "[Progress] 횟수"(Progress 판넬 대체), "[Text Log] 색"(Te… | NodeMCU 1, RYLR896 1   (짝: T05_C_LoRa_B… |  | OK |
| T05_C_LoRa_B_EndNode | 자체 | 터치 상승 에지마다 색 한 칸 이동 (1 정방향: 끄기→빨강→초록→노랑→파랑→백색, 2 역방향), 색을 시리얼에 출력하고 A(116)에 @TOUCH#<횟수>,<… | NodeMCU 1, RYLR896 1, 터치센서 1, RGB LED(캐… |  | OK |
| T05_X1_Serial_LCD | 자체 | 시리얼 1 정방향 / 2 역방향 / reset. 터치 상승 에지마다 6색 순환. LCD 1행 "TOUCH: <횟수>  F/R"(F 정방향, R 역방향), 2행 … | NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + … |  | OK |
| T05_X2_Serial_Interrupt | 자체 | attachInterrupt(D4, touchOccur, RISING / FALLING). ISR은 플래그만 세우고(디바운스 포함) loop에서 1/2 방향에 … | NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + … |  | OK |

**03_실제수업_과제/T06_MQTT_DHT22_Monitor/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T06_A_MQTT_Original | 자체 | 앱 Text Input 으로 nodeMCU/sensorCmd 에 명령 전송 → | NodeMCU 1, DHT22 1(+10kΩ 풀업, 모듈형은 불필요),… | 필요 | OK |
| T06_B_Serial | 자체 | 시리얼에 dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 입력 → "[Gauge1 DHT 온도] 24.50", "[Gauge2 D… | NodeMCU 1, DHT22 1, TMP36 1 |  | OK |
| T06_C_LoRa_A_Gateway | 자체 | A(116) 시리얼에 dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 입력 → B(115)로 전송. B 회신 @dhtTemp#24… | NodeMCU 1, RYLR896 1   (짝: T06_C_LoRa_B… |  | OK |
| T06_C_LoRa_B_EndNode | 자체 | A(116)에서 온 명령(대소문자 무시)에 따라 측정 후 회신 dhtTemp     → @dhtTemp#<온도>! dhtHumi     → @dhtHumi#<습… | NodeMCU 1, RYLR896 1, DHT22 1, TMP36 1 … |  | OK |
| T06_X1_Serial_ThresholdAlarm | 자체 | MEASURE_INTERVAL(2초)마다 DHT22 온도·습도, TMP36 온도 측정. DHT 온도 > tempHigh 또는 습도 > humiHigh 이면 경보… | NodeMCU 1, DHT22 1, TMP36 1, LED 1 + 22… |  | OK |
| T06_X2_Serial_LCD | 자체 | 시리얼 dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 입력 → 측정값을 LCD와 시리얼에 표시. dhtTemp     → 1행 … | NodeMCU 1, DHT22 1, TMP36 1, I2C LCD 16… |  | OK |

**03_실제수업_과제/T08_MQTT_ColorPicker_RGBA/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T08_A_MQTT_Original | 자체 | 앱 Color Picker(RGB 포맷)가 nodeMCU/colorPicker 로 보내는 "rgba(rrr, ggg, bbb, 1)" 문자열을 파싱해 R,G,B… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, … | 필요 | OK |
| T08_B_Serial | 자체 | 시리얼에 Color Picker 와 같은 문자열 "rgba(rrr, ggg, bbb, 1)" 입력 → 파싱 → RGB PWM 출력. "rgb(10, 20, 30… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |
| T08_C_LoRa_A_Gateway | 자체 | A(116) 시리얼에 "rgba(rrr, ggg, bbb, 1)" 입력 → 그대로 B(115)로 LoRa 전송. B 회신 @RGB#255,128,0! → "B … | NodeMCU 1, RYLR896 1   (짝: T08_C_LoRa_B… |  | OK |
| T08_C_LoRa_B_EndNode | 자체 | A(116)에서 온 "rgba(rrr, ggg, bbb, 1)"(또는 "r,g,b") 파싱 → RGB PWM 출력 → @RGB#r,g,b! 회신. 형식 오류 →… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |
| T08_X1_Serial_HexHSV | 자체 | 시리얼 입력 형식을 자동 판별해 RGB PWM 출력 #FF00AA 또는 FF00AA      → HEX (Color Picker HEX 포맷) hsv(300, … | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |
| T08_X2_Serial_FadeAlpha | 자체 | "rgba(rrr, ggg, bbb, a)" 입력 → a(0.0~1.0)를 밝기 배율로 적용하고 0~255 → 0~1023 으로 map 한 뒤 FADE_MS 동… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |

**03_실제수업_과제/T10_Touch_INT_Timer_RGB/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T10_A_MQTT_Original | 자체 | 터치스위치 하강 에지(터치)·상승 에지(뗌) 모두 하드웨어 인터럽트(CHANGE). 터치하면 0.2초 타이머 인터럽트(Ticker) 시작 → 5회(1초)마다 R… | NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) 1 +… | 필요 | OK |
| T10_B_Serial | 자체 | 터치 CHANGE 하드웨어 인터럽트 + 0.2초 Ticker 타이머 인터럽트. 터치 중 1초마다 RED → GREEN → BLUE → 꺼짐 → RED … (터치… | NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) 1 +… |  | OK |
| T10_C_LoRa_A_Gateway | 자체 | B(115)가 보내는 @COLOR#RED! / GREEN / BLUE / OFF / RELEASE 를 받아 "[Text Log] RED" … "[Text Log… | NodeMCU 1, RYLR896 1   (짝: T10_C_LoRa_B… |  | OK |
| T10_C_LoRa_B_EndNode | 자체 | 원 과제 동작 그대로(터치 CHANGE 인터럽트, 0.2초 Ticker, 1초마다 RED→GREEN→BLUE→꺼짐, 떼면 즉시 꺼짐). 색이 바뀔 때마다 A(1… | NodeMCU 1, RYLR896 1, 터치스위치 1, RGB LED(… |  | OK |
| T10_X1_Serial_PIR | 자체 | PIR 출력 RISING(감지 시작)·FALLING(감지 끝) 모두 CHANGE 하드웨어 인터럽트. 감지되는 동안 0.2초 Ticker 로 1초마다 RED → … | NodeMCU 1, PIR 센서(HC-SR501 등) 1, RGB LE… |  | OK |
| T10_X2_Serial_HWTimer1_Config | 자체 | 원문 "하드웨어 타이머 인터럽트"를 ESP8266 timer1 로 구현 (강의 10주 [실습 3] 방식). TIM_DIV16 → 5MHz(1틱=0.2us) 이므… | NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) 1 +… |  | OK |
| T10_X3_LoRaSplit_A_Gateway | 자체 | A(116)의 터치스위치 CHANGE 인터럽트 → 터치(하강 에지)면 "TOUCH", 뗌(상승 에지)이면 "RELEASE" 를 B(115)로 LoRa 전송. B… | NodeMCU 1, RYLR896 1, 터치스위치 1   (짝: T10… |  | OK |
| T10_X3_LoRaSplit_B_EndNode | 자체 | A(116)에서 "TOUCH" 수신 → 0.2초 Ticker 시작, 즉시 RED, 1초마다 RED→GREEN→BLUE→꺼짐 순환. "RELEASE" 수신 → 타… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |

**03_실제수업_과제/T11_NFC_DateTime_Write/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T11_01_NFC_DateTime_NTP | 자체 | 시리얼 1 = NTP 서버("pool.ntp.org") 시각으로 태그 블록 62 상위 10바이트에 날짜 "2026/11/10", 블록 61 상위 8바이트에 시간… | NodeMCU 1, RFID-RC522 1, MIFARE Classic… | 필요 | OK |
| T11_02_NFC_DateTime_Offline | 자체 | 시리얼 1 = 블록 62 상위(앞) 10바이트에 날짜 "2026/11/10", 블록 61 상위 8바이트에 시간 "hh:mm:ss" 쓰기 2 = 블록 62 상위 … | NodeMCU 1, RFID-RC522 1, MIFARE Classic… |  | OK |
| T11_03_LoRa_NFC_A_TagNode | 자체 | T11_02(오프라인 소프트 시계)와 같은 기능 1~4 + 5(섹터 15 날짜/시간 읽기)를 ① 이 보드 시리얼 또는 ② 상대 보드(B)가 LoRa 로 보낸 명… | NodeMCU 1, RFID-RC522 1, MIFARE Classic… |  | OK |
| T11_03_LoRa_NFC_B_Monitor | 자체 | 시리얼 입력 "1"~"5", "0", "2026/12/09 10:15:00"(시계 맞추기) → 태그 보드(A)로 LoRa 전송 A 가 보낸 "RES=WRITE,… | NodeMCU 1, RYLR896 1   (상대 보드: T11_03_L… |  | OK |

**03_실제수업_과제/T12_MQTT_I2C_LCD/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T12_01_MQTT_LCD_TextInput | 자체 | MQTT 앱 Text Input 에서 "문자열 행(1~2) 열(1~16)" 을 토픽 nodeMCU/lcdText 로 발행 → NodeMCU 가 구독해서 LCD … | NodeMCU 1, I2C 16x2 LCD(0x27) 1, BH1750… | 필요 | OK |
| T12_02_Serial_LCD_TextRowCol | 자체 | 시리얼 입력 "문자열 행(1~2) 열(1~16)" → LCD 해당 위치에 문자열 표시 (MQTT Text Input 대신 시리얼 모니터) 문자열이 GetLigh… | NodeMCU 1, I2C 16x2 LCD(0x27) 1, BH1750… |  | OK |
| T12_03_LoRa_LCD_A_Gateway | 자체 | 시리얼 모니터에 "문자열 행 열" (예 koreatech 1 2 / GetTemp 2 3 / clear) 입력 → 엔드노드(B)로 LoRa 전송 B 의 처리 결… | NodeMCU 1, RYLR896 1   (상대 보드: T12_03_L… |  | OK |
| T12_03_LoRa_LCD_B_EndNode | 자체 | LoRa(A 보드) 또는 B 시리얼로 받은 "문자열 행(1~2) 열(1~16)" 을 LCD 해당 위치에 표시. GetLight / GetTemp / GetHum… | NodeMCU 1, RYLR896 1, I2C 16x2 LCD 1, B… |  | OK |

**03_실제수업_과제/T13_BT_Serial_Frame_Sensor/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T13_01_BT_Serial_Frame_LCD | 자체 | 시리얼 모니터(Serial)와 스마트폰 BT(HC-06, SoftwareSerial Serial3, 57600) 양쪽에서 프레임 "!센서명@값#" 수신 !LED… | NodeMCU 1, HC-06 1, LED 1 + 220Ω~1KΩ 1,… |  | OK |
| T13_02_LoRa_Frame_A_Gateway | 자체 | 시리얼 모니터에 입력한 프레임(예 !GET@dhtTEMP#)을 그대로 엔드노드(B)로 LoRa 전송. B 의 응답 프레임 !dhtTEMP@26.3# / !dht… | NodeMCU 1, RYLR896 1   (상대 보드: T13_02_L… |  | OK |
| T13_02_LoRa_Frame_B_EndNode | 자체 | LoRa(A 보드)와 시리얼 모니터 양쪽에서 "!센서명@값#" 프레임을 받아 같은 함수로 처리 !LED@ON#/!LED@OFF# → LED, !LEDPWM@0~… | NodeMCU 1, RYLR896 1, LED 1 + 저항, DHT22… |  | OK |
| T13_X_DHT22_Diagnostic | 자체 | 2.5초마다 아래 4가지를 돌아가며 실행해 시리얼에 출력 (한 번 읽은 뒤 최소 2초 간격 유지) ① RAW 읽기(시작 신호 1.1ms = DHT22 방식) →… | NodeMCU 1, DHT22(또는 의심되는 센서) 1, 10KΩ 1(… |  | OK |

**03_실제수업_과제/T14_LoRa_Touch_LCD_RGB/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T14_01_A_Gateway_Poll | 자체 | 터치스위치 입력이 HIGH→LOW 로 바뀔 때마다(터치 순간) 숫자 1 증가 → 엔드노드(1183)로 숫자 전송 (예 "3") 엔드노드가 "reset" 을 보내… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| T14_01_B_EndNode | 자체 | 게이트웨이(1184)에서 받은 숫자를 문자 LCD 에 표시하고 RGB LED 를 숫자에 맞춰 표시 (숫자 % 4 : 0 꺼짐 → 1 R → 2 G → 3 B →… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |
| T14_02_A_Gateway_Int | 자체 | 터치스위치 HIGH→LOW(터치 순간)를 attachInterrupt(FALLING)으로 검출 → ISR 은 카운트+플래그만, loop 에서 엔드노드(1183)… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| T14_03_A_Gateway_Frame | 자체 | 터치(HIGH→LOW, 인터럽트)마다 카운트 증가 → 엔드노드로 프레임 "@CNT#3!" 전송. 엔드노드가 프레임 "@RESET#0!" 을 보내면 카운트 0. … | NodeMCU 1, RYLR896 1, 터치스위치 1   (상대 보드:… |  | OK |
| T14_03_B_EndNode_Frame | 자체 | "@CNT#3!" 수신 → LCD 에 3 표시, RGB = 3 % 4 (0 꺼짐, 1 R, 2 G, 3 B) 시리얼 "reset" → LCD 0, RGB 꺼짐,… | NodeMCU 1, RYLR896 1, I2C LCD 16x2 1, R… |  | OK |
| T14_04_A_Gateway_AckApp | 자체 | 터치(HIGH→LOW, 인터럽트)마다 카운트 증가 → 엔드노드로 숫자 전송 (기본판과 같은 "3" 형식) 엔드노드가 "ACK=3,RED" 로 회신 → 게이트웨이… | NodeMCU 1, RYLR896 1, 터치스위치 1   (상대 보드:… |  | OK |
| T14_04_B_EndNode_AckApp | 자체 | 숫자 수신 → LCD 1행 "Count : 3", 2행 "Color : BLUE", RGB = 숫자 % 4 → 게이트웨이에 "ACK=3,BLUE" 회신 시리얼 … | NodeMCU 1, RYLR896 1, I2C LCD 16x2 1, R… |  | OK |

**03_실제수업_과제/T15_Sleep_Timer_Wakeup/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| T15_01_TouchRGB_DeepSleep40s | 자체 | 부팅(= 깨어남) 시 기본 빨간색 LED 켜기 (키 입력 없을 때의 기본 상태) 시리얼 "1" → 터치스위치 하강 에지(HIGH→LOW)마다 색 변화 시리얼 "… | NodeMCU 1, 3색 RGB LED(캐소드 공통) 1 + 220Ω … |  | OK |
| T15_02_TouchRGB_ExtWake_RST | 자체 | T15_01 과 같음(기본 빨강, 1 = 하강 에지 / 2 = 상승 에지 색 변화, 빨→초→파→백→끄기) + 시리얼 "3" → 무기한 깊은 절전모드 ESP.de… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, … |  | OK |
| T15_03_IntEdge_BootReason | 자체 | 동작은 T15_01 과 같음 (기본 빨강 / 1 = 하강 에지 / 2 = 상승 에지 색 변화 / 3 = 40초 깊은 수면 → 빨강) 차이 ① 에지 검출을 att… | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, … |  | OK |

## 04_LoRa_집중대비 (128)


**04_LoRa_집중대비/01_기본송수신/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L01_00_ATConfigCheck | 자체 | (1) 설정 적용(선택) → (2) RYLR896 설정값 전부 조회해 표로 출력 (VER, ADDRESS, NETWORKID, BAND, PARAMETER, I… | NodeMCU 1, RYLR896 1 |  | OK |
| L01_01_ATTerminal | 자체 | 시리얼 모니터 ↔ LoRa 모듈 중계(터미널) - "AT"로 시작하는 줄 → 모듈로 그대로 전달 (끝에 \r\n 자동 추가) - 그 외 문자열 → 자동으로 AT… | NodeMCU 1, RYLR896 1 (대화하려면 2세트) |  | OK |
| L01_02_Chat | 자체 | 시리얼 모니터 창 2개로 두 보드가 대화하는 대칭 채팅 - 두 보드에 같은 코드, MY_ADDRESS / PEER_ADDRESS 만 맞바꿔 업로드 - 입력한 한… | NodeMCU 2, RYLR896 2, PC USB 포트 2 (또는 P… |  | OK |
| L01_03_OneWayAtoB_A_Gateway | 자체 | A(116) → B(115) 단방향 송신 (1) AUTO_SEND true면 INTERVAL(2초)마다 "Welcome to Koreatech n!" 송신 (n… | NodeMCU 1, RYLR896 1 (짝 보드 1세트 별도) |  | OK |
| L01_03_OneWayAtoB_B_EndNode | 자체 | A(116)가 보낸 메시지를 받아 시리얼 모니터에 출력 (회신 없음) - 수신 번호, 보낸 주소, RSSI, SNR, 원본 +RCV 줄, 데이터 출력 - ONL… | NodeMCU 1, RYLR896 1 |  | OK |
| L01_04_OneWayBtoA_A_Gateway | 자체 | B(115)가 보낸 카운터/버튼 상태를 받아 출력 (회신 없음) - "COUNT=n,..." 이면 n을 꺼내 앞 번호와 비교 → 빠진 개수 [누락] 표시 - "… | NodeMCU 1, RYLR896 1 |  | OK |
| L01_04_OneWayBtoA_B_EndNode | 자체 | B(115) → A(116) 단방향 송신 (센서 없이 가능) (1) AUTO_SEND true면 INTERVAL(3초)마다 "COUNT=n,BTN=0" 송신 (… | NodeMCU 1, RYLR896 1 (버튼은 보드 내장 FLASH 버… |  | OK |
| L01_05_Broadcast | 자체 | 브로드캐스트(주소 0) 송신 + 지정 주소 송신을 고를 수 있는 채팅 - 그냥 입력      → AT+SEND=0,...  (같은 NETWORKID의 모든 모듈… | NodeMCU 2개 이상, RYLR896 2개 이상 |  | OK |

**04_LoRa_집중대비/02_양방향통신/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L02_01_ReqResp_A_Gateway | 자체 | 요청/응답(Request/Response)의 A측 - 시리얼 모니터에 입력한 명령을 B(115)로 송신 - B의 응답(@ECHO#...!, @UP#...! 등)… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_01_ReqResp_B_EndNode | 자체 | 요청/응답(Request/Response)의 B측 - A(116)가 보낸 문자열을 받아 처리하고 @CMD#VAL! 형식으로 회신 UP 문장   → @UP#대문자… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_02_TypeDetect_A_Gateway | 자체 | 정수/실수/문자열 전송 테스트의 A측 - 입력한 값을 그대로 B(115)로 송신 - B가 자료형을 판별해 회신: @INT#값x2!  @FLOAT#값x2!  @T… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_02_TypeDetect_B_EndNode | 자체 | 정수/실수/문자열 전송 테스트의 B측 - 받은 문자열의 자료형 판별 (부호 +/-, 숫자, 소수점 1개) 정수   → @INT#값x2!      예) 12   … | NodeMCU 1, RYLR896 1 |  | OK |
| L02_03_MultiValue_A_Gateway | 자체 | 여러 값을 구분자로 묶어 보내기의 A측 - "12,3.5,hello" 또는 "12:3.5:hello" 처럼 입력 → 그대로 B(115)로 송신 - AUTO_DE… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_03_MultiValue_B_EndNode | 자체 | 여러 값을 구분자로 묶어 보내기의 B측 - 받은 문자열에서 구분자 자동 판별 (DELIMS 중 먼저 발견되는 것: , : ;) - indexOf/substrin… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_04_Frame_A_Gateway | 자체 | 프레임 통신 @CMD#VAL! 의 A측 - "@LED#1!" 처럼 프레임을 직접 입력하면 그대로 송신 (잘못된 프레임 시험 가능) - "LED 1" 처럼 공백으… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_04_Frame_B_EndNode | 자체 | 프레임 통신 @CMD#VAL! 의 B측 (프레임 검사기) - 받은 문자열이 @명령#값! 형식인지 검사 (시작/끝 문자, 구분자 1개, 명령·값 비어 있지 않음)… | NodeMCU 1, RYLR896 1 (LED는 보드 온보드 LED 사… |  | OK |
| L02_05_Frame2_A_Gateway | 자체 | 프레임 통신 !CMD@VAL# 의 A측 - "!LED@1#" 처럼 프레임을 직접 입력하면 그대로 송신 (잘못된 프레임 시험 가능) - "LED 1" 처럼 공백으… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_05_Frame2_B_EndNode | 자체 | 프레임 통신 !CMD@VAL# 의 B측 (프레임 검사기) - 받은 문자열이 !명령@값# 형식인지 검사 (시작/끝 문자, 구분자 1개, 명령·값 비어 있지 않음)… | NodeMCU 1, RYLR896 1 (LED는 보드 온보드 LED 사… |  | OK |
| L02_06_AckRetry_A_Gateway | 자체 | 확인 응답(ACK) + 타임아웃 + 1회 재전송의 A측 - 입력한 문장을 순번 n을 붙여 "@MSG#n:문장!" 으로 송신 - B가 "@ACK#n!" 회신 → … | NodeMCU 1, RYLR896 1 |  | OK |
| L02_06_AckRetry_B_EndNode | 자체 | 확인 응답(ACK) + 타임아웃 + 1회 재전송의 B측 - "@MSG#n:문장!" 을 받으면 문장 출력 후 "@ACK#n!" 회신 - 같은 n이 다시 오면(재전… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_07_FullDuplexChat_A_Gateway | 자체 | "언제든 양쪽에서" 보내는 채팅 (메시지 번호 + RSSI 표시)의 A측 - 입력한 문장을 "번호:문장" 으로 송신 (번호 = 내가 보낸 개수) - 받은 메시지… | NodeMCU 1, RYLR896 1 |  | OK |
| L02_07_FullDuplexChat_B_EndNode | 자체 | "언제든 양쪽에서" 보내는 채팅 (메시지 번호 + RSSI 표시)의 B측 - 입력한 문장을 "번호:문장" 으로 송신 (번호 = 내가 보낸 개수) - 받은 메시지… | NodeMCU 1, RYLR896 1 |  | OK |

**04_LoRa_집중대비/03_계산기/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L03_01_CalcAdd_A_Gateway | ? |  |  |  | OK |
| L03_01_CalcAdd_B_EndNode | ? |  |  |  | OK |
| L03_02_Calc4Op_A_Gateway | ? |  |  |  | OK |
| L03_02_Calc4Op_B_EndNode | ? |  |  |  | OK |
| L03_03_CalcCSV_A_Gateway | ? |  |  |  | OK |
| L03_03_CalcCSV_B_EndNode | ? |  |  |  | OK |
| L03_04_CalcFrameAlt_A_Gateway | ? |  |  |  | OK |
| L03_04_CalcFrameAlt_B_EndNode | ? |  |  |  | OK |
| L03_04_CalcFrame_A_Gateway | ? |  |  |  | OK |
| L03_04_CalcFrame_B_EndNode | ? |  |  |  | OK |
| L03_05_CalcHistory_A_Gateway | ? |  |  |  | OK |
| L03_05_CalcHistory_B_EndNode | ? |  |  |  | OK |
| L03_06_CalcLcdA_A_Gateway | ? |  |  |  | OK |
| L03_06_CalcLcdA_B_EndNode | ? |  |  |  | OK |
| L03_07_CalcLcdB_A_Gateway | ? |  |  |  | OK |
| L03_07_CalcLcdB_B_EndNode | ? |  |  |  | OK |
| L03_08_CalcLcdBoth_A_Gateway | ? |  |  |  | OK |
| L03_08_CalcLcdBoth_B_EndNode | ? |  |  |  | OK |
| L03_09_CalcOnA_A_Gateway | ? |  |  |  | OK |
| L03_09_CalcOnA_B_EndNode | ? |  |  |  | OK |
| L03_10_CalcChain_A_Gateway | ? |  |  |  | OK |
| L03_10_CalcChain_B_EndNode | ? |  |  |  | OK |

**04_LoRa_집중대비/04_LED_RGB_PWM/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L04_01_LEDOnOff_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 시리얼 모니터에 친 문자열을 그대로 엔드노드(115)로 전송. 엔드노드 응답(@ACK#...! / @ERR#...!)을 해석해 … | NodeMCU 1, RYLR896 1   (짝: L04_01_LEDOn… |  | OK |
| L04_01_LEDOnOff_B_EndNode | 자체 | 엔드노드(B, 주소 115). 게이트웨이(116)에서 받은 평문 명령으로 LED 켜기/끄기 후 ACK 회신. LED ON / LED OFF   → 온보드 LED… | NodeMCU 1, RYLR896 1, LED 1 + 220Ω 저항 1… |  | OK |
| L04_02_RGBColor_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 시리얼 모니터에 친 색 이름/번호를 엔드노드(115)로 전송. RED GREEN BLUE WHITE OFF  또는  0 1 2 … | NodeMCU 1, RYLR896 1   (짝: L04_02_RGBCo… |  | OK |
| L04_02_RGBColor_B_EndNode | 자체 | 엔드노드(B, 주소 115). LoRa로 받은 색 이름/번호로 RGB LED 색 표시 후 회신. OFF/0 끄기 · RED/1 빨강 · GREEN/2 초록 · … | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |
| L04_03_RGBSequence_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 시리얼 모니터 입력을 엔드노드(115)로 전송. | NodeMCU 1, RYLR896 1   (짝: L04_03_RGBSe… |  | OK |
| L04_03_RGBSequence_B_EndNode | 자체 | 엔드노드(B, 주소 115). 색 상태 0~4 (0 끄기,1 빨강,2 초록,3 파랑,4 백색)를 보관하고 UP → (상태+1)%5, DOWN → (상태+4)%5… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |
| L04_04_PWM_A_Gateway | 자체 | 게이트웨이(A, 주소 116). LED 밝기 명령 "@PWM#0~1023!" 을 엔드노드(115)로 전송. 숫자만 치면(예: 512) 자동으로 "@PWM#512… | NodeMCU 1, RYLR896 1   (짝: L04_04_PWM_B… |  | OK |
| L04_04_PWM_B_EndNode | 자체 | 엔드노드(B, 주소 115). "@PWM#0~1023!" 프레임을 받아 외부 LED(D7) 밝기를 PWM으로 설정. analogWriteRange(1023) 명… | NodeMCU 1, RYLR896 1, LED 1 + 220Ω   (짝… |  | OK |
| L04_05_RGBMix_A_Gateway | 자체 | 게이트웨이(A, 주소 116). RGB 혼합 색 명령을 엔드노드(115)로 전송. 입력 방법 3가지: ① 프레임       @RGB#255,0,128! ② Co… | NodeMCU 1, RYLR896 1   (짝: L04_05_RGBMi… |  | OK |
| L04_05_RGBMix_B_EndNode | 자체 | 엔드노드(B, 주소 115). 두 가지 형식을 받아 RGB LED를 PWM 혼합 색으로 표시. @RGB#255,0,128!          (프레임) rgba(… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |
| L04_06_Servo_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 서보 각도 명령 "@SERVO#0~180!" 을 엔드노드(115)로 전송. 숫자만 치면(예: 90) 자동으로 "@SERVO#90… | NodeMCU 1, RYLR896 1   (짝: L04_06_Servo… |  | OK |
| L04_06_Servo_B_EndNode | 자체 | 엔드노드(B, 주소 115). "@SERVO#0~180!" 을 받아 서보 각도 설정 후 회신. 강의 [실습 4]와 같이 myServo.attach(servoPi… | NodeMCU 1, RYLR896 1, SG90 서보 1   (짝: L… |  | OK |
| L04_07_MultiDevice_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 엔드노드(115)의 LED/RGB/PWM/SERVO를 프레임 하나로 선택 제어. 입력 방법: ① 프레임 직접   @PWM#512… | NodeMCU 1, RYLR896 1   (짝: L04_07_Multi… |  | OK |
| L04_07_MultiDevice_B_EndNode | 자체 | 엔드노드(B, 주소 115). 프레임 이름으로 장치를 골라 제어하고 결과 회신. @LED#ON! / @LED#OFF! (1/0 도 가능)  → 온보드 LED(D… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통)+2… |  | OK |
| L04_08_PotRemote_A_Gateway | 자체 | 게이트웨이(A, 주소 116)에 가변저항(A0). SEND_INTERVAL(500ms)마다 analogRead 하고 지난번 보낸 값과 CHANGE_THRESHO… | NodeMCU 1, RYLR896 1, 가변저항(10kΩ) 1   (짝… |  | OK |
| L04_08_PotRemote_B_EndNode | 자체 | 엔드노드(B, 주소 115). "@POT#0~1023!" 을 받으면 외부 LED(D7) 밝기 = 값 그대로 (analogWriteRange(1023)) 서보(D… | NodeMCU 1, RYLR896 1, LED+220Ω 1, SG90 … |  | OK |

**04_LoRa_집중대비/05_센서측정/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L05_01_Temp_A_Gateway | 자체 | 게이트웨이(116). 시리얼 모니터에 TEMP 입력 → "@GET#TEMP!" 를 B(115)로 송신, "@TEMP#24.5!" 응답을 받아 "온도: 24.5 … | NodeMCU 1, RYLR896 1 (짝: L05_01_Temp_B_… |  | OK |
| L05_01_Temp_B_EndNode | 자체 | 엔드노드(115). A(116)에서 "TEMP" 요청(@GET#TEMP! 또는 평문 TEMP)이 오면 DHT22 온도를 읽어 "@TEMP#24.5!" 로 회신.… | NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_0… |  | OK |
| L05_02_DHTBook_A_Gateway | 자체 | 게이트웨이(116). 모니터에 DHT / LED ON / LED OFF 입력 → 그대로 B(115)로 송신. "<Temperature: 24.70 / Humid… | NodeMCU 1, RYLR896 1 (짝: L05_02_DHTBook… |  | OK |
| L05_02_DHTBook_B_EndNode | 자체 | 엔드노드(115). A에서 평문 "DHT" 수신 → "<Temperature: 24.70 / Humidity: 31.50>" 회신(교재와 같은 문자열) "LED… | NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_0… |  | OK |
| L05_03_Humi_A_Gateway | 자체 | 게이트웨이(116). 시리얼 모니터에 HUMI 입력 → "@GET#HUMI!" 를 B(115)로 송신, "@HUMI#40.1!" 응답을 받아 "습도: 40.1 … | NodeMCU 1, RYLR896 1 (짝: L05_03_Humi_B_… |  | OK |
| L05_03_Humi_B_EndNode | 자체 | 엔드노드(115). A(116)에서 "HUMI" 요청(@GET#HUMI! 또는 평문 HUMI)이 오면 DHT22 습도를 읽어 "@HUMI#40.1!" 로 회신.… | NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_0… |  | OK |
| L05_04_TempHumi_A_Gateway | 자체 | 게이트웨이(116). TEMP / HUMI / TEMPHUMI(ALL) 입력 → "@GET#..!" 송신, 응답 "@TEMPHUMI#24.5,40.1!" 은 콤… | NodeMCU 1, RYLR896 1 (짝: L05_04_TempHum… |  | OK |
| L05_04_TempHumi_B_EndNode | 자체 | 엔드노드(115). 요청에 따라 DHT22 값 회신 TEMP → "@TEMP#24.5!"   HUMI → "@HUMI#40.1!" TEMPHUMI(또는 ALL)… | NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_0… |  | OK |
| L05_05_GetFrame13_A_Gateway | 자체 | 게이트웨이(116). 모니터 입력을 과제 13주 요청 프레임으로 B(115)에 송신하고 "!dhtTEMP@24.5#" 응답을 해석해 과제 LCD 형식("SENS… | NodeMCU 1, RYLR896 1 (짝: L05_05_GetFram… |  | OK |
| L05_05_GetFrame13_B_EndNode | 자체 | 엔드노드(115). 요청 → 응답 !GET@dhtTEMP#     → !dhtTEMP@24.5# !GET@dhtHUMI#     → !dhtHUMI@40.1# … | NodeMCU 1, RYLR896 1, DHT22 1, (선택) TMP… |  | OK |
| L05_06_TMP36_A_Gateway | 자체 | 게이트웨이(116). TMP36 / TEMP / RAW 입력 → "@GET#..!" 를 B(115)로 송신, "@TMP36#22.9!" → "TMP36 온도: … | NodeMCU 1, RYLR896 1 (짝: L05_06_TMP36_B… |  | OK |
| L05_06_TMP36_B_EndNode | 자체 | 엔드노드(115). "TMP36"(또는 "TEMP") 요청 → A0 를 SAMPLES 번 읽어 평균, V = adc*3.3/1023, T = V*100 - 50… | NodeMCU 1, RYLR896 1, TMP36 1 (짝: L05_0… |  | OK |
| L05_07_Light_A_Gateway | 자체 | 게이트웨이(116). LIGHT 입력 → "@GET#LIGHT!" 를 B(115)로 송신, "@LIGHT#123.3!" → "조도: 123.3 lx". AUTO… | NodeMCU 1, RYLR896 1 (짝: L05_07_Light_B… |  | OK |
| L05_07_Light_B_EndNode | 자체 | 엔드노드(115). "LIGHT"(또는 "LUX") 요청 → BH1750(0x23)을 Wire로 직접 읽어 lux = (첫바이트*256 + 둘째바이트)/1.2 … | NodeMCU 1, RYLR896 1, BH1750(GY-302) 1 … |  | OK |
| L05_08_PIRPush_A_Gateway | 자체 | 게이트웨이(116). B가 푸시한 "@PIR#1!" → "움직임 감지!!!" 출력 + 온보드 LED ON + 누적 횟수, "@PIR#0!" → "출력시간 종료"… | NodeMCU 1, RYLR896 1 (짝: L05_08_PIRPush… |  | OK |
| L05_08_PIRPush_B_EndNode | 자체 | 엔드노드(115). PIR(SEN0171) 출력의 에지를 검출해 변할 때마다 A(116)로 푸시 LOW→HIGH(움직임 감지) → "@PIR#1!"   HIGH… | NodeMCU 1, RYLR896 1, PIR 센서(SEN0171) 1… |  | OK |
| L05_09_TouchPush_A_Gateway | 자체 | 게이트웨이(116). B가 푸시한 "@TOUCH#0,3!" 을 해석해 상태·횟수 출력, 상태가 PRESSED_LEVEL 이면 A 온보드 LED ON. 모니터 입… | NodeMCU 1, RYLR896 1 (짝: L05_09_TouchPu… |  | OK |
| L05_09_TouchPush_B_EndNode | 자체 | 엔드노드(115). D4 터치/버튼 상태가 바뀔 때마다 "@TOUCH#상태,횟수!" 를 A(116)로 푸시 횟수는 EDGE_MODE 에 맞는 에지에서만 1 증가… | NodeMCU 1, RYLR896 1, 터치센서(또는 푸시버튼) 1 (… |  | OK |
| L05_10_Pot_A_Gateway | 자체 | 게이트웨이(116). B가 보내는 "@POT#512!" 을 받아 ADC·전압(mV)·퍼센트로 출력. 모니터 입력: POT(즉시 요청), INT 2(B 전송주기 … | NodeMCU 1, RYLR896 1 (짝: L05_10_Pot_B_E… |  | OK |
| L05_10_Pot_B_EndNode | 자체 | 엔드노드(115). A0 가변저항 ADC(0~1023)를 ① POT_INTERVAL 마다 "@POT#512!" 푸시 (0이면 끔) ② 직전 전송값과 POT_DE… | NodeMCU 1, RYLR896 1, 가변저항(10kΩ) 1 (짝: … |  | OK |
| L05_11_Telemetry_A_Gateway | 자체 | 게이트웨이(116). B의 "@TEL#millis,T,H,A0,LUX,PIR!" 을 받아 한 줄씩 표로 출력, T/H/A0/LUX 의 최소·최대값을 기록. HE… | NodeMCU 1, RYLR896 1 (짝: L05_11_Telemet… |  | OK |
| L05_11_Telemetry_B_EndNode | 자체 | 엔드노드(115). TELE_INTERVAL 마다 "@TEL#millis,온도,습도,A0,조도,PIR!"   예) "@TEL#15003,24.5,40.1,512… | NodeMCU 1, RYLR896 1, DHT22, (가변저항 또는 T… |  | OK |
| L05_12_LCDView_A_Gateway | 자체 | 게이트웨이(116). B의 "@TEMPHUMI#24.5,40.1!"(또는 @TEMP#, @HUMI#)를 받아 LCD 16x2 에 1행 "T: 24.5" + 도(… | NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27… |  | OK |
| L05_12_LCDView_B_EndNode | 자체 | 엔드노드(115). PUSH_INTERVAL 마다 DHT22 값을 "@TEMPHUMI#24.5,40.1!" 로 A(116)에 푸시 (실패 시 "@ERR#DHT!… | NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_1… |  | OK |
| L05_13_Threshold_A_Gateway | 자체 | 게이트웨이(116). 모니터 "TH 28" → "@SET#28!" 송신(B의 기준온도 변경), "TH" → 현재 기준 요청, TEMP / STATUS → 요청.… | NodeMCU 1, RYLR896 1 (짝: L05_13_Thresho… |  | OK |
| L05_13_Threshold_B_EndNode | 자체 | 엔드노드(115). CHECK_INTERVAL(2초)마다 DHT22 온도를 기준온도(threshold)와 비교 온도 > 기준 → RGB 빨강 + 온보드 LED … | NodeMCU 1, RYLR896 1, DHT22 1, RGB LED(… |  | OK |
| L05_14_ThresholdLocal_A_Gateway | 자체 | 게이트웨이(116). B가 보내는 "@TEMP#28.4!" 를 받아 기준온도(threshold)와 비교 온도 > 기준 → A의 LED ON + "[경보]" 출력… | NodeMCU 1, RYLR896 1, (선택) 외부 LED+220Ω … |  | OK |
| L05_14_ThresholdLocal_B_EndNode | 자체 | 엔드노드(115). SEND_INTERVAL(2초)마다 DHT22 온도를 "@TEMP#24.5!" 로 A(116)에 전송 (실패 시 "@ERR#DHT!"). A… | NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_1… |  | OK |
| L05_15_AllInOne_A_Gateway | 자체 | 게이트웨이(116). TEMP / HUMI / TEMPHUMI / LIGHT / POT / TMP36 / PIR / ALL / LIST 입력 → "@GET#이름… | NodeMCU 1, RYLR896 1 (짝: L05_15_AllInOn… |  | OK |
| L05_15_AllInOne_B_EndNode | 자체 | 엔드노드(115). A의 요청(@GET#이름! 또는 평문 이름)에 회신 TEMP → @TEMP#24.5!        HUMI → @HUMI#40.1!     … | NodeMCU 1, RYLR896 1 + 있는 센서만 (DHT22 / … |  | OK |

**04_LoRa_집중대비/06_LCD/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L06_01_LCDText_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 시리얼 모니터에 친 문자열을 그대로 엔드노드(115)로 전송 → B의 I2C LCD에 표시. koreatech 1 2   → 1… | NodeMCU 1, RYLR896 1   (짝: L06_01_LCDTe… |  | OK |
| L06_01_LCDText_B_EndNode | 자체 | 엔드노드(B, 주소 115). LoRa로 받은 문자열을 I2C LCD(16x2)에 표시하고 회신. "문자열 행 열" (마지막 두 단어가 숫자) → 행 1~2, … | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |
| L06_02_LCDEchoRSSI_A_Gateway | 자체 | 게이트웨이(A, 주소 116). 시리얼 모니터에 친 메시지를 엔드노드(115)로 보내면 B가 LCD에 메시지와 RSSI/SNR을 표시하고 "@ECHO#RSSI,… | NodeMCU 1, RYLR896 1   (짝: L06_02_LCDEc… |  | OK |
| L06_02_LCDEchoRSSI_B_EndNode | 자체 | 엔드노드(B, 주소 115). 받은 메시지를 LCD 1행에, 2행에 "RSSI:-45 SNR:11" 표시, 받은 횟수는 시리얼에 출력. 그리고 "@ECHO#RS… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |
| L06_03_Touch14_A_Gateway | 자체 | 게이트웨이(A, 주소 1184 = 전화번호 끝4자리+1). 터치스위치(D4)가 HIGH→LOW 될 때마다 (하드웨어 인터럽트 FALLING) 숫자를 1 증가시켜… | NodeMCU 1, RYLR896 1, 터치스위치 모듈 1   (짝: … |  | OK |
| L06_03_Touch14_B_EndNode | 자체 | 엔드노드(B, 주소 1183 = 전화번호 끝4자리). 게이트웨이(1184)가 보낸 터치 카운트 숫자를 ① 문자 LCD에 표시 (1행 "Touch Count", … | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |
| L06_04_Touch14Log_A_Gateway | 자체 | 게이트웨이(A, 주소 1184). 기본판(L06_03)과 같은 평문 숫자 전송 + 아래 기능 추가: - 터치마다 게이트웨이 시리얼에 "터치 횟수: 3 → 엔드노… | NodeMCU 1, RYLR896 1, 터치스위치 모듈 1   (짝: … |  | OK |
| L06_04_Touch14Log_B_EndNode | 자체 | 엔드노드(B, 주소 1183). 기본판(L06_03_B)과 같은 동작에 확인 응답을 더함: - 숫자 수신 → LCD 표시 + RGB(count%4) → 게이트웨… | NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27… |  | OK |
| L06_05_Touch14Frame_A_Gateway | 자체 | 게이트웨이(A, 주소 1184). 과제 14 동작을 교재 12·13장 프레임 형식으로 주고받음. 터치(HIGH→LOW)마다 카운트+1 → "@TOUCH#3!" … | NodeMCU 1, RYLR896 1, 터치스위치 모듈 1   (짝: … |  | OK |
| L06_05_Touch14Frame_B_EndNode | 자체 | 엔드노드(B, 주소 1183). "@TOUCH#3!" 수신 → LCD 1행 "COUNT : 3", 2행 "COLOR : BLUE" (과제 13 LCD 표시 스타… | NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27… |  | OK |
| L06_06_LCDStatusBoard_A_Gateway | 자체 | A 보드(주소 116). 양쪽 보드 모두 LCD를 달고, 각자 1행 "S:마지막으로 보낸 메시지", 2행 "R:마지막으로 받은 메시지" 를 표시. 시리얼 모니터… | NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27… |  | OK |
| L06_06_LCDStatusBoard_B_EndNode | 자체 | B 보드(주소 115). 양쪽 보드 모두 LCD를 달고, 각자 1행 "S:마지막으로 보낸 메시지", 2행 "R:마지막으로 받은 메시지" 를 표시. 시리얼 모니터… | NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27… |  | OK |

**04_LoRa_집중대비/07_인터럽트_타이머/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L07_01_IntSend_A_Gateway | 자체 | D4 터치/버튼/PIR 하드웨어 인터럽트 → ISR은 카운트+플래그만 → loop에서 "@INT#카운트!" 를 LoRa로 엔드노드(115)에 전송 (ISR 안에… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| L07_01_IntSend_B_EndNode | 자체 | 게이트웨이(116)가 인터럽트 발생 시 보낸 "@INT#카운트!" 수신 → 카운트·RSSI 출력, 받을 때마다 LED 토글 (카운트 0 수신 시 LED 끔) | NodeMCU 1, RYLR896 1 (LED는 온보드 LED 사용, … |  | OK |
| L07_02_TickerSend_A_Gateway | 자체 | 엔드노드(115)가 Ticker로 주기 송신하는 "@CNT#번호,값!" 수신 → 번호·센서값, 이전 수신과의 간격(초), RSSI/SNR, 누락 개수 출력 | NodeMCU 1, RYLR896 1 |  | OK |
| L07_02_TickerSend_B_EndNode | 자체 | Ticker 타이머로 SEND_SEC초마다 "@CNT#번호,가변저항값!" 을 게이트웨이(116)로 주기 송신 Ticker 콜백은 플래그만 세팅 → loop에서 … | NodeMCU 1, RYLR896 1, (선택) 가변저항 10kΩ 1 |  | OK |
| L07_03_Timer1Send_A_Gateway | 자체 | 엔드노드(115)가 하드웨어 Timer1로 주기 송신하는 "@T1#번호,경과초!" 수신 → 번호·경과초, 수신 간격(초)과 기대 주기 비교, RSSI/SNR, … | NodeMCU 1, RYLR896 1 |  | OK |
| L07_03_Timer1Send_B_EndNode | 자체 | 하드웨어 Timer1을 1초 주기로 설정 → ISR에서 초를 세다가 SEND_SEC초마다 플래그 → loop에서 "@T1#번호,경과초!" 를 게이트웨이(116)… | NodeMCU 1, RYLR896 1 |  | OK |
| L07_04_RemoteTimer_A_Gateway | 자체 | 시리얼 명령으로 엔드노드(115)의 Ticker 주기를 원격 변경/정지/재시작 PERIOD 5 → "@PERIOD#5!", STOP → "@STOP#0!", S… | NodeMCU 1, RYLR896 1 |  | OK |
| L07_04_RemoteTimer_B_EndNode | 자체 | Ticker로 PERIOD초마다 온보드 LED 토글 + "@TICK#번호,주기!" 를 게이트웨이(116)로 송신 게이트웨이 명령 처리: @PERIOD#n! → … | NodeMCU 1, RYLR896 1 |  | OK |
| L07_05_IntTimerRGB_A_Gateway | 자체 | 게이트웨이 터치스위치 CHANGE 인터럽트 → 터치(하강에지, LOW) 시 "@RGB#START!", 뗄 때(상승에지, HIGH) "@RGB#STOP!" 를 엔… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| L07_05_IntTimerRGB_B_EndNode | 자체 | 게이트웨이(116)의 "@RGB#START!" 수신 → 0.2초 Ticker 시작, 인터럽트 5회(=1초)마다 RGB 색 변경 RED → GREEN → BLUE… | NodeMCU 1, RYLR896 1, 3색 RGB LED(캐소드 공통… |  | OK |
| L07_06_IntCountLCD_A_Gateway | 자체 | D4 터치 하드웨어 인터럽트 횟수를 세어 "@INT#횟수!" 로 엔드노드(115)에 전송 → 엔드노드 LCD에 표시. 엔드노드에서 reset 하면 "@RESET… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| L07_06_IntCountLCD_B_EndNode | 자체 | 게이트웨이(116)가 보낸 인터럽트 횟수 "@INT#n!" 를 I2C LCD에 표시 (1행 "INT COUNT: n", 2행 RSSI/SNR). 시리얼에 res… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |

**04_LoRa_집중대비/08_종합제어/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| L08_01_NFCAuth_A_Gateway | 자체 | 엔드노드(115)가 보낸 "@UID#XXXXXXXX!" 를 등록 목록과 비교 → | NodeMCU 1, RYLR896 1 |  | OK |
| L08_01_NFCAuth_B_EndNode | 자체 | RC522로 카드 UID 읽기 → "@UID#XXXXXXXX!" 를 게이트웨이(116)로 송신 → "@AUTH#OK!" 받으면 LED 2초 켜기, "@AUTH#… | NodeMCU 1, RYLR896 1, RC522 모듈 1, 카드/태그… |  | OK |
| L08_02_SensorCtrl_A_Gateway | 자체 | 엔드노드(115)의 "@SENS#가변저항,온도!" 수신 → 가변저항 값(0~1023)으로 LED 밝기(analogWrite), 온도로 RGB 색 결정 (온도 <… | NodeMCU 1, RYLR896 1, LED 1 + 220Ω, 3색 … |  | OK |
| L08_02_SensorCtrl_B_EndNode | 자체 | SEND_MS마다 가변저항(A0)과 DHT22 온도를 읽어 "@SENS#가변저항,온도!" 를 게이트웨이(116)로 송신 → 게이트웨이가 그 값으로 자기 LED … | NodeMCU 1, RYLR896 1, 가변저항 10kΩ 1, DHT2… |  | OK |
| L08_03_CmdRouter_A_Gateway | 자체 | 시리얼에 "명령 값" 을 입력하면 프레임 "@명령#값!" 으로 바꿔 엔드노드(115)에 전송, 응답을 해석해 출력 (3초 응답 없으면 [타임아웃] 후 1회 재전… | NodeMCU 1, RYLR896 1 |  | OK |
| L08_03_CmdRouter_B_EndNode | 자체 | 게이트웨이(116)의 프레임 명령을 장치별로 나눠 실행(명령 라우터)하고 결과 회신 @GET#TEMP/HUMI/POT! → @TEMP#값! / @HUMI#값! … | NodeMCU 1, RYLR896 1, DHT22 1, 3색 RGB L… |  | OK |
| L08_04_DeepSleepTimer_A_Gateway | 자체 | 깊은 수면 센서노드(115)가 보내는 "@DATA#T,H,POT!" 수신 → 온도/습도/POT 출력, 수신 횟수와 "이전 수신 후 경과 시간(초)" 출력 → "… | NodeMCU 1, RYLR896 1 |  | OK |
| L08_04_DeepSleepTimer_B_EndNode | 자체 | 깨어나면(setup부터 재시작) DHT22 온습도 + 가변저항(A0) 읽기 → "@DATA#T,H,POT!" LoRa 전송 → 게이트웨이의 "@ACK#DATA!… | NodeMCU 1, RYLR896 1, DHT22 1, 가변저항 1, … |  | OK |
| L08_05_DeepSleepExtWake_A_Gateway | 자체 | 외부 깨우기 센서노드(115)의 1회 보고 "@WAKE#T,H,이유!" 수신 → 값·보고 횟수· 이전 보고 후 경과 시간 출력 → "@ACK#WAKE!" 회신 | NodeMCU 1, RYLR896 1 |  | OK |
| L08_05_DeepSleepExtWake_B_EndNode | 자체 | 터치스위치(→RST)로 깨어나면 DHT22를 1회 읽어 "@WAKE#T,H,이유!" 를 LoRa로 1회 보고 → 게이트웨이 "@ACK#WAKE!" 대기(없으면 … | NodeMCU 1, RYLR896 1, DHT22 1, 터치스위치(IM… |  | OK |
| L08_06_FullSystem_A_Gateway | 자체 | 시리얼 메뉴로 엔드노드(115)에 명령 프레임 전송, 응답·터치 이벤트를 받아 시리얼과 I2C LCD(16x2)에 상태 표시. 응답이 3초 안에 없으면 [타임아… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |
| L08_06_FullSystem_B_EndNode | 자체 | 게이트웨이(116) 명령 처리 엔드노드 @GET#DHT! → @DHT#T,H!  /  @LED#1!·@LED#0! → @ACK#LED=1! @RGB#r,g,b!… | NodeMCU 1, RYLR896 1, DHT22 1, RGB LED(… |  | OK |
| L08_07_Task14Int_A_Gateway | 자체 | 터치스위치 HIGH→LOW(터치 순간)마다 하드웨어 인터럽트로 숫자 1 증가 → loop에서 엔드노드(1183)로 숫자 문자열 전송(예 "3"). 엔드노드가 "… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| L08_07_Task14Int_B_EndNode | 자체 | 게이트웨이(1184)가 보낸 숫자를 문자 LCD에 표시하고 RGB LED를 숫자%4로 표시 (0 꺼짐 → 1 빨강 → 2 초록 → 3 파랑 → 4 꺼짐 …) 시… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |

## 05_기타_복합응용 (42)


**05_기타_복합응용/01_입출력/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| IO01_ButtonModeLED | 자체 | 터치센서(또는 푸시버튼)를 누를 때마다 LED 모드가 바뀜 | NodeMCU 1, 터치센서(IM120710023) 1 또는 푸시버튼 … |  | OK |
| IO02_TouchRGBCycle | 자체 | 터치할 때마다 RGB LED 색이 순서대로 바뀜 (8가지: OFF,RED,GREEN,BLUE,YELLOW,CYAN,MAGENTA,WHITE) 시리얼로 방향 변경… | NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1, 2… |  | OK |
| IO03_PIRAutoLight | 자체 | PIR이 움직임을 감지하면 LED(조명) ON, 마지막 감지 후 LIGHT_TIMEOUT 초 동안 움직임이 없으면 자동 OFF. 켜져 있는 동안 다시 감지되면 … | NodeMCU 1, PIR(SEN0171) 1, LED 1, 220Ω 1 |  | OK |
| IO04_TempRGBBands | 자체 | 온도에 따라 RGB LED 색 표시 온도 < LOW_TEMP → 파랑(BLUE),  LOW_TEMP ~ HIGH_TEMP → 초록(GREEN),  > HIGH_… | NodeMCU 1, DHT22 1 (또는 TMP36 1), RGB LE… |  | OK |
| IO05_PotPWMLED | 자체 | 가변저항(A0) 값을 읽어 LED(D5) 밝기를 PWM으로 조절 값이 바뀔 때만 시리얼에 ADC / PWM / 밝기(%) / 막대그래프 출력 시리얼 I = 반전… | NodeMCU 1, 가변저항(10kΩ) 1, LED 1, 220Ω 1 |  | OK |
| IO06_PotServo | 자체 | 가변저항(A0) 위치에 따라 서보(D7) 각도 제어 (ANGLE_MIN ~ ANGLE_MAX) 각도가 ANGLE_STEP 이상 바뀔 때만 서보 이동 + 시리얼 … | NodeMCU 1, 가변저항(10kΩ) 1, 서보 SG90 1 |  | OK |
| IO07_PotStagedOutput | 자체 | 가변저항 값(0~1023)을 5단계(0~4)로 나누어 3가지 출력에 동시에 표시 ① LED 막대: 단계 수만큼 LED 켜짐 (0단계 0개 … 4단계 4개) ② … | NodeMCU 1, 가변저항 1, LED 4, 220Ω 7, RGB L… |  | OK |
| IO08_LightInverseLED | 자체 | BH1750 조도(lux)를 읽어 어두울수록 LED를 밝게 (자동 야간등) lux <= LUX_DARK  → PWM 1023(최대),  lux >= LUX_BR… | NodeMCU 1, BH1750(GY-302) 1, LED 1, 220… |  | OK |
| IO09_SerialControlPanel | 자체 | 시리얼 명령 하나로 여러 장치를 제어하는 메뉴형 제어판. 모든 명령은 processCommand() 에서 처리 LED ON / LED OFF          :… | NodeMCU 1, LED 1, RGB LED(캐소드 공통) 1, 22… |  | OK |

**05_기타_복합응용/02_인터럽트_타이머/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| IT01_ButtonISRToggleLED | 자체 | 버튼(터치센서)을 누르면 하드웨어 인터럽트(ISR) 발생 → LED 토글(ON↔OFF) ISR 안에서는 시간 비교(디바운스) + 플래그만 세움, LED 변경·S… | NodeMCU 1, 터치센서 1 (또는 푸시버튼 1), LED 1, 2… |  | OK |
| IT02_ISRCountLCD | 자체 | 버튼(터치센서)을 누를 때마다 ISR 에서 카운트 증가 → I2C LCD 와 시리얼에 횟수 표시 LCD 1행 "ISR Counter", 2행 "Count: n"… | NodeMCU 1, 터치센서 1 (또는 푸시버튼), I2C LCD 16… |  | OK |
| IT03_ISRModeChangeLCD | 자체 | 버튼 인터럽트로 4가지 모드를 순환, 현재 모드를 LCD 와 시리얼에 표시 모드 0 OFF       : 모두 끔 모드 1 LED ON    : 외부 LED 켜… | NodeMCU 1, 터치센서 1, LED 1, RGB LED(캐소드 공… |  | OK |
| IT04_TickerDHT22LCD | 자체 | Ticker 타이머 인터럽트가 2초마다 플래그를 세우면 loop 에서 DHT22 온습도를 읽어 LCD(1행 온도, 2행 습도)와 시리얼에 표시. 읽기 실패 시 … | NodeMCU 1, DHT22 1, I2C LCD 16x2 1 |  | OK |
| IT05_TickerRGBSerialPeriod | 자체 | Ticker 로 RGB LED 색을 OFF→RED→GREEN→BLUE 순서로 순환 시리얼로 주기(ms) 입력하면 즉시 Ticker 재설정 (예: 200 → 0.… | NodeMCU 1, RGB LED(캐소드 공통) 1, 220Ω 3 |  | OK |
| IT06_ThreeTickers | 자체 | 서로 다른 주기의 Ticker 3개를 동시에 사용 ① ledTimer    0.5초 : LED 토글 (콜백에서 직접 digitalWrite — 짧은 작업) ② … | NodeMCU 1, LED 1, 220Ω 1, DHT22 1, 가변저항… |  | OK |
| IT07_PIRTickerCountdownLCD | 자체 | PIR 상승에지 하드웨어 인터럽트 → Ticker 1초 타이머로 10초 카운트다운 시작 카운트다운 동안 LED ON, LCD 2행에 "Remain: 7 s" 표… | NodeMCU 1, PIR(SEN0171) 1, LED 1, 220Ω … |  | OK |
| IT08_Timer1StopwatchLCD | 자체 | 하드웨어 Timer1 (10ms 주기) 스톱워치 START/STOP 버튼(인터럽트) : 시작 ↔ 정지 RESET 버튼(인터럽트)      : 00:00.00 으… | NodeMCU 1, 푸시버튼 2, I2C LCD 16x2 1 |  | OK |
| IT09_LongShortPress | 자체 | 버튼을 짧게 누름 / 길게 누름 구분 짧게(LONG_MS 미만) 눌렀다 떼면 → 외부 LED 토글 길게(LONG_MS 이상) 누르고 있으면 → 떼기 전에 바로 … | NodeMCU 1, 터치센서 1 (또는 푸시버튼), LED 1, RGB… |  | OK |

**05_기타_복합응용/03_I2C_SPI/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| C3_01_LCD_DHT22 | 자체 | 2초마다 DHT22 온도·습도를 읽어 I2C LCD 1행 "Temp: 24.5 C", 2행 "Humi: 40.1 %" 표시, 시리얼 모니터에도 같은 값 출력. … | NodeMCU 1, DHT22 1, I2C 16x2 LCD(PCF857… |  | OK |
| C3_02_LCD_Lux | 자체 | 1초마다 BH1750 조도(lux)를 읽어 LCD 1행 "Light Sensor", 2행 "lux : 123.3" 표시. 조도 막대(0~16칸, FULL_LUX… | NodeMCU 1, BH1750(GY-302) 1, I2C 16x2 L… |  | OK |
| C3_03_LCD_ThresholdMsg | 자체 | 2초마다 온도·습도·조도 측정 → 1행 "T:24.5 H:40 HOT"  (온도 >= HOT_T → HOT, <= COLD_T → COLD, 그 외 OK) 2행… | NodeMCU 1, DHT22 1, BH1750 1, I2C 16x2 … |  | OK |
| C3_04_NFC_LED_GreenRed | 자체 | 태그를 대면 UID 를 읽어 등록 목록(registeredUID[])과 비교 → 등록 카드: 초록 LED HOLD_MS 동안 ON + "Access Grante… | NodeMCU 1, RFID-RC522 1, MIFARE 카드/태그 2… |  | OK |
| C3_05_NFC_UID_LCD | 자체 | 태그를 대면 LCD 1행 "UID:97705AD3", 2행 "MIFARE 1KB  #3"(카드 종류 + 누적 태깅 횟수) 표시, 시리얼에 UID·종류·바이트 수… | NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1… |  | OK |
| C3_06_NFC_RegMode_LCD_LED | 자체 | 평소(판별 모드): 태그 → 등록 카드면 초록 LED + LCD "ACCESS GRANTED", 미등록이면 빨강 LED + "ACCESS DENIED" 시리얼 … | NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1… |  | OK |
| C3_07_NFC_CardFunctions | 자체 | 카드 A → LED 토글(ON↔OFF), LCD "CARD A" / "LED ON" 카드 B → DHT22 온도·습도를 읽어 LCD "CARD B TEMP" /… | NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1… |  | OK |
| C3_08_NFC_LCD_BlinkBeep | 자체 | 태그를 대면 LCD 1행 "ACCESS GRANTED"/"ACCESS DENIED", 2행 UID 표시 + LED 비프 패턴: 등록 카드  → 길게 1번  (삑… | NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1… |  | OK |

**05_기타_복합응용/04_UART_BT/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| C4_01_UARTChat_A | 자체 | NodeMCU 두 대를 SoftwareSerial 로 교차 연결해 양방향 채팅. A 시리얼 모니터에 친 문장 → B 시리얼 모니터에 "[B<-A] 문장" 표시 … | NodeMCU 2 (A, B), 점퍼선 3, USB 케이블 2 |  | OK |
| C4_01_UARTChat_B | 자체 | NodeMCU 두 대를 SoftwareSerial 로 교차 연결해 양방향 채팅. A 시리얼 모니터에 친 문장 → B 시리얼 모니터에 "[B<-A] 문장" 표시 … | NodeMCU 2 (A, B), 점퍼선 3, USB 케이블 2 |  | OK |
| C4_02_UARTCalc_A | 자체 | A 시리얼 모니터에 식(예 "12+34")을 입력 → UART 로 B 에 한 줄 송신 → B 가 계산해 "RES=46" 또는 "ERR=DIV0" 회신 → A 가… | NodeMCU 2 (A, B), 점퍼선 3 |  | OK |
| C4_02_UARTCalc_B | 자체 | A 가 보낸 식 한 줄(예 "12+34")을 받아 계산 → 결과를 A 로 회신 성공 "RES=46"  /  0으로 나누기 "ERR=DIV0"  /  연산자 없음… | NodeMCU 2 (A, B), 점퍼선 3 |  | OK |
| C4_03_UARTSensor_A | 자체 | A 시리얼 모니터에 TEMP / HUMI / LIGHT / ALL 입력 → B 에 요청 송신 → B 응답 "TEMP=24.5" 등을 받아 "온도 : 24.5 C… | NodeMCU 1(A) + 상대 B(센서 보드) 1, 점퍼선 3 |  | OK |
| C4_03_UARTSensor_B | 자체 | A 가 보낸 요청 한 줄에 센서값으로 응답 TEMP  → "TEMP=24.5"          HUMI → "HUMI=40.1" LIGHT → "LIGHT=12… | NodeMCU 1(B) + 상대 A 1, DHT22 1, BH1750 … |  | OK |
| C4_04_BT_LED_PWM | 자체 | 스마트폰 BT 터미널 앱(또는 시리얼 모니터)에서 프레임 "@명령#값!" 전송 → @LED#1! / @LED#0!   → LED(D5) 최대 밝기 ON / OF… | NodeMCU 1, HC-06 1, LED 1 + 220Ω, (선택) … |  | OK |
| C4_05_BT_DHT22_ReqReply | 자체 | 스마트폰 BT 앱(또는 시리얼 모니터)에서 요청 프레임 → @GET#TMP! → "@TMP#24.5!"        @GET#HUM! → "@HUM#40.1!"… | NodeMCU 1, HC-06 1, DHT22 1, 스마트폰(BT 시리… |  | OK |
| C4_06_SerialMenu_Control | 자체 | 시리얼 모니터에 번호 메뉴 표시 → 번호 입력으로 기능 선택, 값이 필요한 메뉴는 다음 줄로 값 입력 1 LED 토글         2 LED 밝기(0~100%… | NodeMCU 1, LED 1 + 220Ω, 캐소드 공통 RGB LED… |  | OK |
| C4_07_MultiChannel_Frame | 자체 | 시리얼 모니터(Serial), HC-06 블루투스(Serial3), 다른 NodeMCU 와의 UART 링크(SerialL) 세 곳에서 들어온 "@명령#값!" 프… | NodeMCU 1 (+ 링크 상대 NodeMCU 1), HC-06 1,… |  | OK |

**05_기타_복합응용/05_절전/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| C5_01_DeepSleep_BootCounter | 자체 | SLEEP_SEC 초 간격으로 깊은 수면 ↔ 깨어남 반복. 깨어날 때마다 RTC 사용자 메모리(깊은 수면 중에도 유지)에 저장한 부팅 횟수를 1 증가시켜 출력,… | NodeMCU 1, 점퍼선 1 |  | OK |
| C5_02_DeepSleep_DHT22_Timer | 자체 | 깨어남 → DHT22 측정(실패 시 2초 간격 최대 3회 재시도) → 측정 번호·온습도 출력 → RTC 메모리에 "이전 측정값, 최저/최고 온도, 측정 횟수"를… | NodeMCU 1, DHT22 1, 점퍼선 1 |  | OK |
| C5_03_ExternalWake_ResetReason | 자체 | 깨어날 때마다 ESP.getResetReason()(문자열)과 리셋 원인 번호를 출력하고 "왜 깨어났는지" 판정: 전원 인가(USB 연결) / 외부 깨우기(터치… | NodeMCU 1, 터치스위치(IM120710023) 1, DHT22 … |  | OK |
| C5_04_Measure_Threshold_Alarm_Sleep | 자체 | 깨어남 → DHT22 측정 → 온도 >= TEMP_HIGH 또는 온도 <= TEMP_LOW 또는 습도 >= HUMI_HIGH → 경보: LED(D5) + 온보드… | NodeMCU 1, DHT22 1, LED 1 + 220Ω, 점퍼선 |  | OK |
| C5_05_ModemSleep_WiFiToggle_LED | 자체 | PHASE_SEC 초마다 모뎀 수면 진입(modemSleepBegin: WiFi.disconnect → WiFi.forceSleepBegin) ↔ 탈출(mode… | NodeMCU 1, (선택) LED 1 + 220Ω |  | OK |
| C5_06_DeepSleep_LCD_LastReading | 자체 | 깨어남 → LCD 초기화 직후 RTC 메모리의 "이전 측정값"을 먼저 표시("Prev 24.5C 40%") → DHT22 측정 → LCD 1행 "T:24.5C … | NodeMCU 1, I2C 16x2 LCD 1, DHT22 1, 점퍼선 |  | OK |

## 06_기능별_교체템플릿 (12)


**06_기능별_교체템플릿/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| TPL_01_Serial_Master | 자체 | 시리얼 모니터 한 줄(@CMD#VAL! 또는 평문) → processFrame 명령 표(LED/PWM/RGB/SERVO/GET/CALC/LCD/RESET) → … | NodeMCU 1 (+ USE_ 스위치로 켠 부품만) |  | OK |
| TPL_02_UART_Master | 자체 | 보드 간 UART(SoftwareSerial)로 받은 한 줄 → processFrame 명령 표 → 같은 UART로 회신 / 시리얼 모니터 입력은 상대 보드로 … | NodeMCU 2, 점퍼선 3 (TX↔RX 교차 2 + GND 1) |  | OK |
| TPL_03_BT_Master | 자체 | 블루투스 HC-06(교재 13장 Serial3)으로 받은 명령 → processFrame 명령 표 → 폰으로 회신 / 시리얼 모니터 입력은 폰으로 전달 폰 앱이… | NodeMCU 1, HC-06 1, 스마트폰(블루투스 시리얼 터미널 앱… |  | OK |
| TPL_04_LoRa_Master_A | 자체 | [A 게이트웨이 116] 시리얼 모니터 입력 → LoRa로 B(115)에 전송 / B가 보낸 응답(@TEMP#.., @RES#.., @TOUCH#..)은 pro… | NodeMCU 1, RYLR896 1 (상대: TPL_04_LoRa_M… |  | OK |
| TPL_04_LoRa_Master_B | 자체 | [B 엔드노드 115] LoRa로 받은 명령 → processFrame 명령 표(LED/PWM/RGB/SERVO/GET/CALC/LCD/RESET) → A(11… | NodeMCU 1, RYLR896 1 (+ 켠 부품) (상대: TPL_… |  | OK |
| TPL_05_MultiChannel | 자체 | 시리얼 모니터 + 두 번째 채널(CH2_TYPE: 1 UART / 2 BT / 3 LoRa) 두 곳의 명령을 같은 processFrame으로 처리, 답은 명령이… | NodeMCU 1 + (CH2_TYPE에 따라) 상대 NodeMCU /… |  | OK |
| TPL_06_IO_Blocks_Check | 자체 | 부품 점검 + 입력·타이밍 블록 모음: 켠 부품(USE_)의 값을 주기적으로 출력하고 이벤트(터치/PIR/HW 인터럽트/Ticker/Timer1)를 표시 BLO… | NodeMCU 1 (+ 켠 부품만) |  | OK |
| TPL_D1_LoRa_DHT_to_LCD_A | 자체 | [A 게이트웨이 116] B가 보낸 @DHT#24.5,40.1!를 I2C LCD에 "Temp: 24.5°C" / "Humi: 40.1 %"로 표시 시리얼 모니터… | NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27… |  | OK |
| TPL_D1_LoRa_DHT_to_LCD_B | 자체 | [B 엔드노드 115] DHT22 온습도를 5초마다 A(116)로 @DHT#24.5,40.1! 전송 + A의 요청(GET TEMP / GET HUMI / DHT… | NodeMCU 1, RYLR896 1, DHT22 1 (상대: TPL_… |  | OK |
| TPL_D2_BT_RGB_PWM | 자체 | 폰(HC-06)에서 단색 LED ON/OFF·밝기(PWM)와 RGB 색(이름/번호/255,0,128/255000128)을 제어 — 교재 실험 13-3 회로 그대로 | NodeMCU 1, HC-06 1, LED 1 + 220Ω, 캐소드 공… |  | OK |
| TPL_D3_UART_Calc_A | 자체 | [A 입력 보드] 시리얼 모니터에 식 입력 → UART로 B에 전송 → B의 RES=46 / ERR=DIV0 응답을 "결과: 46"으로 출력 | NodeMCU 1, 점퍼선 (상대: TPL_D3_UART_Calc_B) |  | OK |
| TPL_D3_UART_Calc_B | 자체 | [B 계산 보드] UART로 받은 식(12+34, -3.5*2, 7/0, ADD 12,34)을 계산해 LCD에 식·결과 표시, A로 RES=46 / ERR=DI… | NodeMCU 1, I2C LCD 16x2 1, 점퍼선 (상대: TPL… |  | OK |

## 07_모의실기시험 (38)


**07_모의실기시험/SET01/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S01_P1_A_Gateway | 자체 | LoRa 양방향 계산기 A 보드 ① A 시리얼 모니터에 식(12+34, -3.5*2, 7/0)을 입력 → "CALC:식" 을 B로 전송 ② B가 회신한 "RES… | NodeMCU 1, RYLR896 1   (상대 보드: S01_P1_B… |  | OK |
| S01_P1_B_EndNode | 자체 | LoRa 양방향 계산기 B 보드 (I2C 문자 LCD 출력) ① A가 보낸 "CALC:식" 을 계산 → "RES:값" / "ERR:코드" 회신, LCD 1행=식… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S01_P2_PotPWMMenu | 자체 | 시리얼 메뉴로 아날로그 입력(A0) → LED 밝기(PWM) 제어 모드 선택 0 = LED 끄기(모드 정지) / 1 = 연속 모드(A0 값 그대로 PWM 0~1… | NodeMCU 1, 가변저항 10kΩ 1 (또는 TMP36 1), LE… |  | OK |

**07_모의실기시험/SET02/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S02_P1_A_Gateway | 자체 | 게이트웨이(주소 2002) — 터치스위치 HIGH→LOW(터치)마다 카운트 1 증가 → "COUNT=n" 을 엔드노드(2001)로 전송 ① 엔드노드가 "ACK=… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| S02_P1_B_EndNode | 자체 | 엔드노드(주소 2001) — 게이트웨이(2002)의 "COUNT=n" 수신 ① LCD 1행 "COUNT: n", 2행 "COLOR: 색이름" ② RGB LED … | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S02_P2_TickerDHT22LCD | 자체 | Ticker 타이머 인터럽트로 3초마다 DHT22 측정 → I2C LCD + 시리얼 출력 LCD 1행 "T:24.5C H:40.1%", 2행 "N:12 P:3s… | NodeMCU 1, DHT22(AM2302) 1, I2C 문자 LCD … |  | OK |

**07_모의실기시험/SET03/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S03_P1_A_Gateway | 자체 | LoRa 원격 센서 요청 (과제 6주 dhtTemp/dhtHumi/dhtTempHumi/tmp36Temp 의 LoRa 판) ① A 시리얼에 GET TEMP / … | NodeMCU 1, RYLR896 1   (상대 보드: S03_P1_B… |  | OK |
| S03_P1_B_EndNode | 자체 | A(300)에서 온 GET 요청에 센서값 회신 GET TEMP → "TEMP=24.5" / GET HUMI → "HUMI=40.1" / GET ALL → "AL… | NodeMCU 1, RYLR896 1, DHT22 1, TMP36 1 … |  | OK |
| S03_P2_EdgeInterruptRGB | 자체 | 하드웨어 인터럽트 에지 선택으로 RGB LED 색 순차 변경 부팅 시 빨간색 ON (모드 없음 = 인터럽트 미등록) 시리얼 1 → FALLING(터치할 때) /… | NodeMCU 1, 터치스위치(IM120710023) 1, RGB LE… |  | OK |

**07_모의실기시험/SET04/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S04_P1_A_Gateway | 자체 | A 시리얼에 !CMD@VAL# 프레임 입력 → 형식 검사 → B(402)로 LoRa 전송 → B 회신 해석 출력 | NodeMCU 1, RYLR896 1   (상대 보드: S04_P1_B… |  | OK |
| S04_P1_B_EndNode | 자체 | A(401)에서 온 !CMD@VAL# 프레임 실행 후 회신 !LED@ON# / !LED@OFF#  → LED PWM 1023 / 0          → !ACK… | NodeMCU 1, RYLR896 1, LED 1 + 220Ω, RGB… |  | OK |
| S04_P2_NFCAccessRGB | 자체 | RFID/NFC 출입 판별 ① 태그 UID 를 "UID : 97 70 5A D3" 형식(2자리 대문자 HEX, 공백 구분)으로 출력 ② 등록 UID 면 초록 L… | NodeMCU 1, RFID-RC522 1, MIFARE 카드/태그 2… |  | OK |

**07_모의실기시험/SET05/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S05_P1_A_Gateway | 자체 | B(502)가 주기적으로 보내는 텔레메트리 "SEQ=12,T=24.5,H=40.1,POT=512" 수신·해석 ① "[#12] T=24.5C H=40.1% POT… | NodeMCU 1, RYLR896 1, LED 1 + 220Ω   (상… |  | OK |
| S05_P1_B_EndNode | 자체 | 주기(기본 5초)마다 DHT22 온습도 + 가변저항(A0) 값을 "SEQ=n,T=24.5,H=40.1,POT=512" 로 A(501)에 전송 A 명령 처리: "… | NodeMCU 1, RYLR896 1, DHT22 1, 가변저항 10k… |  | OK |
| S05_P2_DeepSleepPotLog | 자체 | 깊은 수면 20초 ↔ 깨어나서 가변저항 측정 반복 (배터리형 센서 노드 흉내) ① 깨어날 때마다 "==== BOOT #n ====" + 리셋 원인 출력 (부팅 … | NodeMCU 1, 가변저항 10kΩ 1, LED 1 + 220Ω, 점… |  | OK |

**07_모의실기시험/SET06/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S06_P1_A_UARTCalc | 자체 | 유선 UART(SoftwareSerial) 계산기 — LoRa 없이 "창 2개 띄워 서로 통신" ① A 시리얼에 식 입력(12+34) → 프레임 "@CALC#1… | NodeMCU 2, 점퍼선 3   (상대 보드: S06_P1_B_UAR… |  | OK |
| S06_P1_B_UARTCalc | 자체 | 유선 UART 계산기 B — A에서 온 "@CALC#식!" 을 계산해서 "@RES#값!" / "@ERR#코드!" 회신 "@PING#0!" → "@PONG#0!"… | NodeMCU 1   (상대 보드: S06_P1_A_UARTCalc) |  | OK |
| S06_P2_BTFrameLCD | 자체 | 스마트폰(HC-06 블루투스, Serial3)과 시리얼 모니터 양쪽에서 !센서명@값# 프레임 수신 → 실행 + LCD 표시 !LED@ON# / !LED@OFF#… | NodeMCU 1, HC-06 1, LED 1 + 220Ω, DHT22… |  | OK |
| S06_P3_A_LoRaChat | 자체 | LoRa 채팅 + 메시지 카운터 + RSSI LCD 표시 (양쪽 같은 코드, 주소만 교환) ① 시리얼에 입력한 문장을 상대에게 전송 → "[TX #3] hell… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S06_P3_B_LoRaChat | 자체 | LoRa 채팅 + 메시지 카운터 + RSSI LCD 표시 (양쪽 같은 코드, 주소만 교환) ① 시리얼에 입력한 문장을 상대에게 전송 → "[TX #3] hell… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |

**07_모의실기시험/SET07/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S07_P1_A_Gateway | 자체 | 시리얼 모니터에 계산식 입력 → "@CALC#식!" 프레임으로 B(115)에 LoRa 송신 → B의 "@RES#값!" / "@ERR#코드!" 응답을 받아 시리얼… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2(0… |  | OK |
| S07_P1_B_EndNode | 자체 | A(116)에서 온 "@CALC#식!" 을 계산해 B 시리얼 모니터에 "계산: 12 + 34 = 46" 출력 후 "@RES#46!" 또는 "@ERR#코드!" 회… | NodeMCU 1, RYLR896 1   (상대 보드: S07_P1_A… |  | OK |
| S07_P2_PIR_TickerLCD | 자체 | PIR 움직임 감지(상승에지 하드웨어 인터럽트) → LED(D5) 켜고 Ticker 1초 카운트다운 10초 시작 LCD 1행 "MOTION DETECT", 2행… | NodeMCU 1, PIR 센서(SEN0171) 1, LED 1 + 2… |  | OK |

**07_모의실기시험/SET08/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S08_P1_A_Gateway | 자체 | B(115)가 보낸 "@UID#A1B2C3D4!" 를 등록 목록과 비교 → "@AUTH#OK!" / "@AUTH#NO!" 회신 시리얼 "Access Grante… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S08_P1_B_EndNode | 자체 | RC522로 카드 UID(4바이트, 8자리 대문자 16진수) 읽기 → "@UID#XXXXXXXX!" 를 A(116)로 송신 → "@AUTH#OK!" : LED(… | NodeMCU 1, RYLR896 1, RC522 1, 카드/태그, L… |  | OK |
| S08_P2_BH1750_LCD | 자체 | BH1750 조도를 1초마다 읽어 LCD 1행 "Lux: 123.3", 2행 "BRIGHT TH:100" / "DARK   TH:100" 표시 조도 < 임계값 … | NodeMCU 1, BH1750 모듈 1, I2C 문자 LCD 16x2… |  | OK |

**07_모의실기시험/SET09/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S09_P1_A_Gateway | 자체 | (A→B) 터치스위치 하강에지(터치 순간) 하드웨어 인터럽트 → 터치 횟수 n 증가 → "@TOUCH#n!" 송신 (B→A) B가 보낸 "@POT#값!"(0~1… | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| S09_P1_B_EndNode | 자체 | (A→B) "@TOUCH#n!" 수신 → RGB LED 색 = n % 5 (0 OFF, 1 RED, 2 GREEN, 3 BLUE, 4 WHITE) → "@RGB… | NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1… |  | OK |
| S09_P2_Timer1Stopwatch | 자체 | 하드웨어 Timer1 10ms 인터럽트로 시간 카운트 (countMS: 10ms 단위) 터치스위치(D4) 터치(FALLING 인터럽트)마다 시작 ↔ 정지 토글 … | NodeMCU 1, 터치스위치 1 |  | OK |

**07_모의실기시험/SET10/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S10_P1_A_Gateway | 자체 | 터치스위치 입력(HIGH→LOW)마다 숫자 1 증가 → 엔드노드(1183)로 숫자 문자열 송신 엔드노드에서 "reset" 수신 → 카운트 0 으로 초기화 | NodeMCU 1, RYLR896 1, 터치스위치(IM120710023… |  | OK |
| S10_P1_B_EndNode | 자체 | 게이트웨이(1184)가 보낸 숫자를 문자 LCD에 표시, RGB LED 를 숫자 % 4 로 표시 (0 꺼짐 → 1 R → 2 G → 3 B → 4 꺼짐 → ..… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S10_P2_LCD_TextSensor | 자체 | 시리얼 입력 "문자열 행 열" → LCD 의 (행, 열) 위치에 문자열 표시 (행 1~2, 열 1~16) 특수 문자열: GetLight → 조도(lx), Get… | NodeMCU 1, I2C 문자 LCD 16x2 1, BH1750 1,… |  | OK |

**07_모의실기시험/SET11/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S11_P1_A_Gateway | 자체 | 수면 센서 노드 B(115)가 보내는 "@DHT#t,h!" 수신 → 수신 횟수 N 증가, 마지막 값 저장 LCD 1행 "T:24.5C H:40.1%", 2행 "… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S11_P1_B_EndNode | 자체 | 깨어날 때마다(리셋으로 setup 부터 실행) LoRa 설정 → DHT22 측정(실패 시 최대 3회 재시도) → "@DHT#온도,습도!" (실패면 "@ERR#D… | NodeMCU 1, RYLR896 1, DHT22 1, 점퍼선(D0-R… |  | OK |
| S11_P2_ColorPicker | 자체 | 시리얼로 Color Picker 형식 "rgba(255, 128, 0, 1)" 입력 → R,G,B(0~255) 파싱 → RGB LED PWM 출력 추가 형식: … | NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3 |  | OK |

**07_모의실기시험/SET12/**

| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |
|---|---|---|---|---|---|
| S12_P1_A_Gateway | 자체 | 시리얼 메뉴 명령을 프레임으로 바꿔 B(115)로 송신, 응답/푸시를 시리얼 + LCD 에 표시 GET TEMP/HUMI/ALL/STATE → "@GET#TEM… | NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1… |  | OK |
| S12_P1_B_EndNode | 자체 | A(116) 요청 처리 + 이벤트 푸시 "@GET#TEMP/HUMI/ALL/STATE!" → "@TEMP#24.5!" / "@HUMI#40.1!" / "@ALL… | NodeMCU 1, RYLR896 1, DHT22 1, RGB LED(… |  | OK |
| S12_P2_TouchTimerRGB | 자체 | 터치스위치 하강에지(터치)·상승에지(뗌) 모두 하드웨어 인터럽트(CHANGE) 터치하는 동안 하드웨어 타이머(Timer1) 0.2초 인터럽트 5회 = 1초마다 … | NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) + 2… |  | OK |

