// 사물인터넷 및 실습 | 10_주차별_참조 전용 코드 선택 지도
// 기준: Internet main eb54373 (2026-12-07), 분리 패턴 72개 / CH01~CH15
// 용도: 읽기 전용 색인. 이 스케치를 보드에 업로드하지 말 것.
// 시험 참고자료 허용 범위를 확인한 뒤 허용된 경우에만 사용.
//
// 열기: Arduino IDE > 파일 > 열기 > 00_CODE_INDEX/00_CODE_INDEX.ino
// 검색: Ctrl+F (Mac Cmd+F) → 문제 키워드 또는 아래의 [섹션] 검색.
// 코드: 경로는 모두 10_주차별_참조 기준. 패턴 폴더째 열기(.h 포함).
// 순서: 통신 방식 → 입력 → 처리 → 출력 → 코드 선택 → [수정]/[배선] 검색.
// 기존 스케치의 실행 코드와 하단 복사용 전체 코드 중 하나만 사용.
// 공통 헤더를 복사할 경우 같은 스케치 폴더에 두고 중복 선언 금지.
//
// 빠른 이동 (Ctrl+F로 대괄호까지 검색)
//   [Q]   문제 상황별 즉시 선택 (LoRa/UART/복합)
//   [L]   LoRa 주소/프레임/역할 주의
//   [C01]~[C15]  장별 전체 패턴 / 실제 경로 / 수정 검색어
//   [M]   조립할 기능 선택 (계산, LCD, 센서 등)
//   [P]   핀 충돌 및 오류 해결
//   [R]   통합 참고본 / 검증 상태
//   [PAST] 작년 통합 실기 문제 → 코드 선택 / 조합 (신규)
//
// ============================================================================
// [PAST] 작년 기말 통합 실기평가 1번 — 사물.pdf 1페이지 분석
// ============================================================================
// 원문: LoRa 10점 + Bluetooth/RoboRemo 10점, 명령과 기능을 결합하는 형태.
// 2026 시험은 동일 출제 보장 없음. 기존 코드만 반입 허용인지 반드시 확인.
// 작년 원문 Mega UART와 올해 ESP8266 핀은 다르므로 그대로 연결하지 않는다.
//
// 문제를 분해하는 순서: 통신 → 입력 명령 → 파싱 → 처리 → 응답/출력.
// 1. LoRa 기본 요청/응답 : CH14 E(게이트웨이) + CH14 D(엔드노드)
//    파일: CH14_LoRa/CH14_LoRa_E/CH14_LoRa_E.ino
//          CH14_LoRa/CH14_LoRa_D/CH14_LoRa_D.ino
//    검색: loraSend, loraReceive, rx == "DHT", MY_ADDRESS, PEER_ADDRESS
//    Get TEMP → TEMP <온도> 응답으로 D의 명령/응답 분기 수정.
//    작년 가속도센서 온도(모델 불명)는 DHT22와 다름. CH06 A는 대체 센서일 때만.
// 2. Touch INC → 꺼짐/Up/Left/Down/Right 순환
//    CH04 A의 RGBLED_Display/switch 또는 CH14 H의 showCount 구조 참조.
//    원문은 시리얼 명령이므로 물리 터치센서/인터럽트 불필요.
//    count=(count+1)%5, 방향 LED 4개는 RGB 3채널과 별도 기능으로 구분.
//    실제 LED 모듈과 핀 수 확인. ESP8266에서 모든 기능 동시 연결은 핀 부족 가능.
// 3. Red/Green/Blue 슬라이더 → 각 PWM값 독립 유지
//    CH07_PWM_Servo/CH07_PWM_Servo_D/CH07_PWM_Servo_D.ino
//    검색: analogWriteRange, analogWrite, indexOf, substring, constrain
//    원문 입력은 Red 0~555(오기로 추정)/Green,Blue 0~255.
//    PWM 기본 0~255로 처리, 문제에서 실제 지정한 범위 우선.
//    CH07 D의 콤마 파싱 그대로가 아니라 'Red 128' 등 공백 분리로 수정.
// 4. BT 추가 → 게이트웨이에서만 USB와 BT 입력 공통 처리
//    CH13_Bluetooth/CH13_Bluetooth_C/CH13_Bluetooth_C.ino : AT 설정
//    CH13_Bluetooth/CH13_Bluetooth_A/CH13_Bluetooth_A.ino : BT 읽기/응답 구조
//    CH01_Serial/CH01_Serial_B/CH01_Serial_B.ino : indexOf/substring/trim
//    pressed x y: y<240 Get TEMP, y>=240 Touch INC(경계 하단 가정).
//    LoRa D5/D6, BT 기존 D6/D7 중복. A의 BT를 다른 핀으로 이동해야 함.
//    올해 휴대폰 금지라면 BT 실제 연결 요구를 임의로 가정하지 말 것.
// 5. 출력 추가 → CH10 A LCD, CH10 E 좌표/센서, CH09 A/B 주기, CH08 A/C ISR.
//    통신 기본 코드는 유지하고 필요한 영역(INCLUDE/GLOBAL/FUNCTION/SETUP/LOOP)만 합친다.
// 6. 답안 확인: PAST_EXAM_01/PAST_EXAM_01.ino (새로 만든 학습용 복원 답안).
//    ROLE_GATEWAY=1/0으로 두 보드 각각 업로드. 원문 Mega 및 ESP8266 적응 분기.
//    공식 답안 아님. 가속도센서/방향 LED 모델 및 실기 동작 미확정.
// ============================================================================
//
// ============================================================================
// [Q] 문제 상황별 즉시 선택
// ============================================================================
// ▶ LoRa AT 응답 확인
//   선택: CH14_LoRa_A
//   역할: 두 보드 각각
//   수정: AT 직접 입력, Both NL & CR
//
// ▶ 주기 송신 → 수신 표시
//   선택: CH14_LoRa_B ↔ CH14_LoRa_C
//   역할: B=송신 115, C=수신 116
//   수정: interval, 메시지; 콤마 포함은 공통 수신 함수
//
// ▶ 시리얼 명령 → DHT/LED → 응답
//   선택: CH14_LoRa_E ↔ CH14_LoRa_D
//   역할: E=요청 116, D=처리 115
//   수정: DHT, LED ON/OFF; D4 중복 주의
//
// ▶ 사칙연산 → 결과를 게이트웨이 시리얼 출력
//   선택: CH14_LoRa_F ↔ CH14_LoRa_G
//   역할: F=요청 116, G=계산+회신 115
//   수정: calculate, RES=/ERR=; G 성공 분기 안에 LCD 추가 가능
//
// ▶ 사칙연산 → 결과를 엔드노드 LCD 출력 [기출 추가]
//   선택: CH14_LoRa_N_A ↔ CH14_LoRa_N_B
//   역할: N_A=수식 전송 116, N_B=계산+LCD 115
//   수정: LCD_ADDRESS(0x27/0x3F), showResult 출력 형식(행·열·"= "접두어)
//   옵션: N_B의 ENABLE_REPLY=1 → 게이트웨이에도 결과 회신 (양쪽 출력)
//
// ▶ 터치 횟수 → LCD + RGB
//   선택: CH14_LoRa_I ↔ CH14_LoRa_H
//   역할: I=송신 1184, H=표시 1183
//   수정: 누름/뗌·reset 방향 수정; showCount
//
// ▶ 프레임 명령 → 처리/응답
//   선택: CH14_LoRa_J ↔ CH14_LoRa_K
//   역할: J=요청 116, K=처리 115
//   수정: J/K FRAME_START/SEP/END 반드시 동일
//
// ▶ 인터럽트 카운트 전송
//   선택: CH14_LoRa_L + CH14_LoRa_C 또는 CH14_LoRa_H
//   역할: L=송신 116, 상대 주소 변경
//   수정: C는 주소 116→115; H는 1183→115 및 상대 116
//
// ▶ ACK·재전송
//   선택: CH14_LoRa_M
//   역할: 송신측만 있음
//   수정: 응답측 별도 구성 필요; ACK 번호 일치
//
// ▶ 유선 UART 송수신
//   선택: CH12_UART_B_A ↔ CH12_UART_B_B
//   역할: A 입력/B 수신
//   수정: TX/RX 교차, 공통 GND, baud 동일
//
// ▶ 유선 UART 계산기
//   선택: CH12_UART_C_A ↔ CH12_UART_C_B
//   역할: A 요청/B 계산
//   수정: RES/ERR 일치; UART2_BAUD
//
// ▶ 단일 보드 계산기
//   선택: CH01_Serial_A
//   역할: USB만
//   수정: calculate
//
// ▶ 센서 → LCD
//   선택: CH10_I2C_LCD_B / CH10_I2C_LCD_C
//   역할: DHT22 / BH1750
//   수정: 주기, 좌표, LCD 주소
//
// ▶ 터치 → RGB / 인터럽트
//   선택: CH05_DigitalInput_A / CH08_HWInterrupt_A
//   역할: 폴링 / ISR
//   수정: 에지·색 규칙
//
// ▶ PWM / 가변저항 / 서보
//   선택: CH07_PWM_Servo_C / CH07_PWM_Servo_A / CH07_PWM_Servo_D
//   역할: 밝기 / 서보 / RGB PWM
//   수정: 핀과 PWM 범위
//
// ▶ 시간 수면 / 외부 버튼 깨움
//   선택: CH15_Sleep_B / CH15_Sleep_C
//   역할: D0→RST / RST-GND
//   수정: 시간 단위, 깨우기 방식
//
//
// ============================================================================
// [L] LoRa 공통 설정 및 문제 유형별 조합 주의
// ============================================================================
//   모듈 TXD → D6(GPIO12), RXD ← D5(GPIO14), VDD → 3V3, GND → GND.
//   AT 수동 입력: Both NL & CR. 일반 시리얼 입력: 새 줄(Newline).
//   주소는 실제 문제에 맞춤. 두 보드 MY_ADDRESS / PEER_ADDRESS를 서로 반대로.
//   NETWORK_ID / BAND / PARAMETER는 양쪽 동일. 기본 주소가 패턴마다 다름.
//   AT / AT+RESET / AT+PARAMETER=10,7,1,7 / AT+BAND=920900000
//   AT+ADDRESS=내주소 / AT+NETWORKID=6 (시험 요구값 우선)
//   loraSetup() → loraSend(PEER_ADDRESS, msg) / loraReceive()
//   +RCV=송신주소,길이,payload,RSSI,SNR; 콤마 포함 payload는 길이 기반 파싱.
//   CH14_LoRa_Common/LoRa_Common.h는 공통 참고 구현, 단독 업로드 대상 아님.
//
//   B(115 송신) + C(116 수신): 단방향. C는 콤마 payload 시 loraReceive 사용.
//   E(116 요청) + D(115 처리): DHT/LED 명령. DHT DATA와 LED_BUILTIN 핀 충돌 점검.
//   F(116 요청) + G(115 계산): RES=/ERR= 형식 유지. LCD 필요 시 CH10 A 추가.
//   I(1184 터치) + H(1183 표시): 실제 코드는 LOW를 터치로 해석; 기본은 뗄 때 증가.
//     누를 때 증가: nowTouch && !lastTouch. 실제 모듈의 HIGH/LOW 실측.
//     현재 I는 자기 시리얼 reset 입력 후 H에 전송; H는 reset 수신 시 초기화 및 reset_ok.
//     H 시리얼에서 reset 후 I까지 초기화하는 문제라면 양쪽 처리 추가 필요.
//   J(116 요청) + K(115 처리): J=@CMD#VAL!, K=!CMD@VAL# → 반드시 3문자 통일.
//   L(116 ISR 송신) + C 또는 H: 상대 주소를 115, 상대의 PEER_ADDRESS를 116으로.
//   M(116 송신): @MSG#번호:값! → @ACK#번호! 필요. 전용 수신 상대 없음.
//     ACK 응답 처리와 필요 시 중복 메시지 방지는 별도 구현/검증해야 함.
//
// ============================================================================
// [C01] CH01 — Serial / String
// ============================================================================
// [01-A] 시리얼 사칙연산 계산기
//   키워드: 12+34, 계산식, 덧셈, 나눗셈
//   파일  : CH01_Serial/CH01_Serial_A/CH01_Serial_A.ino
//   동작  : 입력 → calculate → 결과/오류
//   검색  : calculate, findOperator, calcError
//   배선  : USB만
//   수정  : 복잡한 입력은 검증 추가; LoRa 계산은 14 F/G
//
// [01-B] 문자열 자르기 및 변환
//   키워드: indexOf, substring, trim, toInt, toFloat, concat, replace
//   파일  : CH01_Serial/CH01_Serial_B/CH01_Serial_B.ino
//   동작  : 문자열 생성 → 위치 찾기 → 추출
//   검색  : indexOf, substring, trim
//   배선  : USB만
//   수정  : setup 예제; 반복 입력은 loop로 이동
//
// [01-C] 문자 배열·숫자 포맷
//   키워드: char 배열, c_str, sprintf, toCharArray
//   파일  : CH01_Serial/CH01_Serial_C/CH01_Serial_C.ino
//   동작  : String과 char 배열 변환
//   검색  : c_str, sprintf, toCharArray
//   배선  : USB만
//   수정  : 버퍼 크기와 널 종료 확인
//
//
// ============================================================================
// [C02] CH02 — WiFi
// ============================================================================
// [02-A] STA 웹서버
//   키워드: WiFi, STA, HTTP, AP 접속, 웹서버
//   파일  : CH02_WiFi/CH02_WiFi_A/CH02_WiFi_A.ino
//   동작  : AP 연결 → 웹 요청 처리
//   검색  : WiFi.begin, server
//   배선  : AP/클라이언트 필요
//   수정  : 실기 인터넷 금지; 환경 허용 여부 확인
//
// [02-B] SoftAP 웹 LED
//   키워드: SoftAP, 오프라인 웹, LED 제어
//   파일  : CH02_WiFi/CH02_WiFi_B/CH02_WiFi_B.ino
//   동작  : AP 생성 → 웹 요청 → LED
//   검색  : softAP, LED
//   배선  : 접속 가능한 클라이언트 필요
//   수정  : 외부 인터넷 없이도 가능하나 시험 환경 확인
//
// [02-C] WiFi 연결 공통 초기화
//   키워드: setup_wifi, WiFi.status, 연결
//   파일  : CH02_WiFi/CH02_WiFi_C/CH02_WiFi_C.ino
//   동작  : 접속 초기화
//   검색  : setup_wifi, WiFi.begin
//   배선  : AP 필요
//   수정  : 통신 초기화 참고용
//
// [02-D] NTP 시간
//   키워드: NTP, 날짜, 현재 시각
//   파일  : CH02_WiFi/CH02_WiFi_D/CH02_WiFi_D.ino
//   동작  : WiFi → NTP 시간 조회
//   검색  : NTPClient, update
//   배선  : NTP 서버 필요
//   수정  : 인터넷 금지 환경에서 외부 NTP 사용 불가
//
//
// ============================================================================
// [C03] CH03 — MQTT
// ============================================================================
// [03-A] 주기 MQTT 발행
//   키워드: publish, 주기, topic
//   파일  : CH03_MQTT/CH03_MQTT_A/CH03_MQTT_A.ino
//   동작  : 연결 → 주기 발행
//   검색  : publish, loop
//   배선  : 브로커 필요
//   수정  : 실기 오프라인; LoRa 주기 송신 14 B/C 참고
//
// [03-B] MQTT 구독 LED/RGB
//   키워드: subscribe, callback, topic, 색
//   파일  : CH03_MQTT/CH03_MQTT_B/CH03_MQTT_B.ino
//   동작  : 수신 → callback → 출력
//   검색  : subscribe, callback
//   배선  : 브로커 필요
//   수정  : 오프라인 변형: 14 D/E 또는 J/K + 04 A
//
// [03-C_A] MQTT 계산기 요청측
//   키워드: 계산기, 수식 송신, 요청
//   파일  : CH03_MQTT/CH03_MQTT_C_A/CH03_MQTT_C_A.ino
//   동작  : A 식 송신 → 응답
//   검색  : publish, callback
//   배선  : 브로커 필요
//   수정  : 상대 C_B; LoRa는 14 F/G
//
// [03-C_B] MQTT 계산기 처리측
//   키워드: 계산기, 계산 회신
//   파일  : CH03_MQTT/CH03_MQTT_C_B/CH03_MQTT_C_B.ino
//   동작  : B 수신 → 계산 → 응답
//   검색  : calculate, publish
//   배선  : 브로커 필요
//   수정  : 상대 C_A; LoRa는 14 F/G
//
// [03-D] MQTT Last Will
//   키워드: Will, 비정상 종료, LWT
//   파일  : CH03_MQTT/CH03_MQTT_D/CH03_MQTT_D.ino
//   동작  : 연결 시 Will 등록
//   검색  : connect, will
//   배선  : 브로커 필요
//   수정  : 외부 브로커 실행 불가
//
//
// ============================================================================
// [C04] CH04 — Digital Output / RGB
// ============================================================================
// [04-A] 숫자 입력 RGB 색 선택
//   키워드: RGB, 0~4, 색 순환, 색 지정
//   파일  : CH04_LED_RGB/CH04_LED_RGB_A/CH04_LED_RGB_A.ino
//   동작  : toInt → RGBLED_Display
//   검색  : RGBLED_Display, switch
//   배선  : R D7 G D8 B D0
//   수정  : 공통음극 기준; 색 매핑 변경
//
// [04-B] 시리얼 LED ON/OFF
//   키워드: 단색 LED, ON, OFF, 디지털 출력
//   파일  : CH04_LED_RGB/CH04_LED_RGB_B/CH04_LED_RGB_B.ino
//   동작  : 문자열 명령 → LED
//   검색  : digitalWrite, pinMode
//   배선  : 스케치 [배선] 확인
//   수정  : 온보드 LED와 외부 LED 논리 구분
//
// [04-C] MQTT RGB 수신
//   키워드: MQTT RGB, callback, 구독
//   파일  : CH04_LED_RGB/CH04_LED_RGB_C/CH04_LED_RGB_C.ino
//   동작  : 수신 → RGB
//   검색  : callback, RGBLED_Display
//   배선  : 브로커 + RGB
//   수정  : 오프라인이면 04 A 출력만 가져오기
//
// [04-D] millis LED 점멸
//   키워드: blink, delay 없이, 주기, 반전
//   파일  : CH04_LED_RGB/CH04_LED_RGB_D/CH04_LED_RGB_D.ino
//   동작  : 경과 시간 → LED 반전
//   검색  : millis, interval
//   배선  : 스케치 [배선] 확인
//   수정  : 통신과 동시에 실행할 때 적합
//
//
// ============================================================================
// [C05] CH05 — Digital Input
// ============================================================================
// [05-A] 터치 폴링 RGB 순환
//   키워드: 터치, 누름, 뗌, FALLING, RGB
//   파일  : CH05_DigitalInput/CH05_DigitalInput_A/CH05_DigitalInput_A.ino
//   동작  : 이전/현재 입력 비교 → 카운트 → 색
//   검색  : touchSensorPin, currentTouch, lastTouch, RGBLED_Display
//   배선  : 터치 D4; RGB D7/D8/D0
//   수정  : 센서 실제 HIGH/LOW 확인; 인터럽트 요구면 08 A
//
// [05-B] PIR 움직임 LED
//   키워드: PIR, 인체감지, 움직임
//   파일  : CH05_DigitalInput/CH05_DigitalInput_B/CH05_DigitalInput_B.ino
//   동작  : digitalRead → LED
//   검색  : digitalRead, pirPin
//   배선  : 스케치 [배선] 확인
//   수정  : RISING 인터럽트 요구면 08 B
//
// [05-C] 자석 스위치 상태 변화
//   키워드: 문 열림, 도어, 자석, 리드 스위치
//   파일  : CH05_DigitalInput/CH05_DigitalInput_C/CH05_DigitalInput_C.ino
//   동작  : 상태 비교 → 출력
//   검색  : digitalRead, INPUT_PULLUP
//   배선  : 스케치 [배선] 확인
//   수정  : 정상/열림 논리 확인
//
// [05-D] 터치 토글 디바운스
//   키워드: 토글, 채터링, debounce
//   파일  : CH05_DigitalInput/CH05_DigitalInput_D/CH05_DigitalInput_D.ino
//   동작  : 에지 검출 → 상태 반전
//   검색  : millis, debounce
//   배선  : 스케치 [배선] 확인
//   수정  : 입력 유지 중 중복 반전 방지
//
//
// ============================================================================
// [C06] CH06 — Analog Sensor
// ============================================================================
// [06-A] DHT22 온습도 측정
//   키워드: 온도, 습도, DHT, TEMP, HUMI
//   파일  : CH06_AnalogSensor/CH06_AnalogSensor_A/CH06_AnalogSensor_A.ino
//   동작  : 2초마다 읽기 → NaN 확인 → 출력
//   검색  : DHTPin, interval, readTemperature, readHumidity
//   배선  : DATA D4; 3V3/GND
//   수정  : 2초 이상; 외부 센서와 D4 충돌 확인
//
// [06-B] TMP36 온도
//   키워드: 아날로그 온도, ADC, TMP36, A0
//   파일  : CH06_AnalogSensor/CH06_AnalogSensor_B/CH06_AnalogSensor_B.ino
//   동작  : analogRead → 전압 → 온도
//   검색  : analogRead, A0
//   배선  : A0
//   수정  : ADC 입력 전압 범위와 변환식 확인
//
// [06-C] 가변저항 ADC
//   키워드: 포텐셔미터, 가변저항, A0
//   파일  : CH06_AnalogSensor/CH06_AnalogSensor_C/CH06_AnalogSensor_C.ino
//   동작  : ADC 읽기 → 값 출력
//   검색  : analogRead, A0
//   배선  : A0
//   수정  : PWM 연동은 07 C, 서보는 07 A
//
// [06-D] BH1750 조도
//   키워드: lux, 조도, I2C, BH1750
//   파일  : CH06_AnalogSensor/CH06_AnalogSensor_D/CH06_AnalogSensor_D.ino
//   동작  : I2C 조도 읽기
//   검색  : Wire, BH1750
//   배선  : D1 SCL / D2 SDA
//   수정  : 주소 및 읽기 실패 처리 확인
//
//
// ============================================================================
// [C07] CH07 — PWM / Servo
// ============================================================================
// [07-A] 가변저항으로 서보 제어
//   키워드: pot, map, 0~180, 서보
//   파일  : CH07_PWM_Servo/CH07_PWM_Servo_A/CH07_PWM_Servo_A.ino
//   동작  : ADC → map → servo.write
//   검색  : map, Servo, write
//   배선  : A0 + 서보; 코드 핀 확인
//   수정  : 서보 전원·공통 GND 확인
//
// [07-B] 시리얼 각도 서보
//   키워드: 각도 입력, servo, 90도
//   파일  : CH07_PWM_Servo/CH07_PWM_Servo_B/CH07_PWM_Servo_B.ino
//   동작  : 입력 → 각도 제한 → 서보
//   검색  : Servo, write, constrain
//   배선  : 스케치 [배선] 확인
//   수정  : 각도 범위 확인
//
// [07-C] 가변저항 PWM 밝기
//   키워드: 밝기, LED, duty, PWM
//   파일  : CH07_PWM_Servo/CH07_PWM_Servo_C/CH07_PWM_Servo_C.ino
//   동작  : ADC → PWM
//   검색  : analogRead, analogWrite, map
//   배선  : A0 + LED
//   수정  : analogWriteRange와 핀 확인
//
// [07-D] RGB 밝기 3값 파싱
//   키워드: 255,0,128, RGB, 콤마, PWM
//   파일  : CH07_PWM_Servo/CH07_PWM_Servo_D/CH07_PWM_Servo_D.ino
//   동작  : 콤마 위치 → RGB 값 → PWM
//   검색  : c1, c2, analogWriteRange, analogWrite
//   배선  : R D7 G D8 B D0
//   수정  : D0 PWM 지원 여부 확인; 필요 시 안전한 핀 재배치
//
// [07-E] 서보 각도 반복
//   키워드: servo sweep, 반복, 순환
//   파일  : CH07_PWM_Servo/CH07_PWM_Servo_E/CH07_PWM_Servo_E.ino
//   동작  : 각도 반복 → 서보
//   검색  : Servo, write
//   배선  : 스케치 [배선] 확인
//   수정  : 주기·각도 변경
//
//
// ============================================================================
// [C08] CH08 — Hardware Interrupt
// ============================================================================
// [08-A] 터치 인터럽트 RGB
//   키워드: FALLING, ISR, touch, RGB
//   파일  : CH08_HWInterrupt/CH08_HWInterrupt_A/CH08_HWInterrupt_A.ino
//   동작  : ISR 카운트 → loop 색 변경
//   검색  : touchOccur, attachInterrupt, touchInputNum
//   배선  : 터치 D4; RGB D7/D8/D0
//   수정  : 센서 에지 확인; ISR에서 통신/출력 금지
//
// [08-B] PIR 상승 에지
//   키워드: PIR, RISING, 감지, ISR
//   파일  : CH08_HWInterrupt/CH08_HWInterrupt_B/CH08_HWInterrupt_B.ino
//   동작  : 인터럽트 → 플래그 → 처리
//   검색  : attachInterrupt, RISING
//   배선  : 스케치 [배선] 확인
//   수정  : 에지 조건 확인
//
// [08-C] 인터럽트 카운터 디바운스
//   키워드: 카운트, 채터링, volatile
//   파일  : CH08_HWInterrupt/CH08_HWInterrupt_C/CH08_HWInterrupt_C.ino
//   동작  : ISR 카운트 → loop 처리
//   검색  : volatile, attachInterrupt
//   배선  : 스케치 [배선] 확인
//   수정  : ISR 공유 변수와 디바운스 시간
//
// [08-D] CHANGE + Timer1
//   키워드: 누르는 동안, 양쪽 에지, 타이머
//   파일  : CH08_HWInterrupt/CH08_HWInterrupt_D/CH08_HWInterrupt_D.ino
//   동작  : 에지 → 타이머 시작/정지
//   검색  : CHANGE, timer1
//   배선  : 스케치 [배선] 확인
//   수정  : 누름과 뗌 조건 확인
//
//
// ============================================================================
// [C09] CH09 — Timer
// ============================================================================
// [09-A] Ticker LED 반전
//   키워드: Ticker, 2초, 주기, 깜빡임
//   파일  : CH09_Timer/CH09_Timer_A/CH09_Timer_A.ino
//   동작  : Ticker 콜백 → 반전
//   검색  : Ticker, attach
//   배선  : 스케치 [배선] 확인
//   수정  : 주기 단위 초/ms 구분
//
// [09-B] Ticker RGB 순환
//   키워드: RGB, 색 순환, 타이머
//   파일  : CH09_Timer/CH09_Timer_B/CH09_Timer_B.ino
//   동작  : 주기마다 색 변경
//   검색  : Ticker, RGB
//   배선  : 스케치 [배선] 확인
//   수정  : 색 순서와 주기 변경
//
// [09-C] PIR + Timer1 카운트
//   키워드: PIR, 10초, 1초, 하드웨어 타이머
//   파일  : CH09_Timer/CH09_Timer_C/CH09_Timer_C.ino
//   동작  : PIR ISR → Timer1 → 카운트
//   검색  : detectsMovement, printCounter, timeSeconds
//   배선  : PIR D4; LED D5
//   수정  : LoRa와 결합 시 D5 충돌; 부팅 count=0 주의
//
// [09-D] 터치 스톱워치
//   키워드: 스톱워치, Ticker, 터치, 시간 측정
//   파일  : CH09_Timer/CH09_Timer_D/CH09_Timer_D.ino
//   동작  : 터치 → 타이머 상태 변경
//   검색  : Ticker, touch
//   배선  : 스케치 [배선] 확인
//   수정  : 시간 단위, 시작/정지 조건 확인
//
//
// ============================================================================
// [C10] CH10 — I2C / LCD
// ============================================================================
// [10-A] LCD 문자열 좌표 출력
//   키워드: LCD, 문자, 행, 열, 0-based
//   파일  : CH10_I2C_LCD/CH10_I2C_LCD_A/CH10_I2C_LCD_A.ino
//   동작  : 입력 → 좌표/문자 → 표시
//   검색  : setCursor, print, LCD_ADDRESS
//   배선  : LCD D1/D2
//   수정  : setCursor(열,행); 좌표 기준 확인
//
// [10-B] LCD DHT22 온습도
//   키워드: LCD, 온습도, 2초
//   파일  : CH10_I2C_LCD/CH10_I2C_LCD_B/CH10_I2C_LCD_B.ino
//   동작  : 센서 → LCD 표시
//   검색  : readTemperature, readHumidity, setCursor
//   배선  : LCD D1/D2 + DHT
//   수정  : DHT 최소 간격 유지
//
// [10-C] LCD BH1750 조도
//   키워드: LCD, lux, 조도
//   파일  : CH10_I2C_LCD/CH10_I2C_LCD_C/CH10_I2C_LCD_C.ino
//   동작  : 센서 → LCD 표시
//   검색  : Wire, setCursor
//   배선  : 공유 I2C D1/D2
//   수정  : 장치 주소 중복 확인
//
// [10-D] LCD Ticker 카운터
//   키워드: LCD, 주기, 카운트
//   파일  : CH10_I2C_LCD/CH10_I2C_LCD_D/CH10_I2C_LCD_D.ino
//   동작  : Ticker → 카운트 → LCD
//   검색  : Ticker, setCursor
//   배선  : LCD D1/D2
//   수정  : 콜백과 표시 로직 분리
//
// [10-E] 문자·센서 명령 좌표 표시
//   키워드: GetTemp, GetHumi, GetLight, LCD, 1-based
//   파일  : CH10_I2C_LCD/CH10_I2C_LCD_E/CH10_I2C_LCD_E.ino
//   동작  : 명령/행/열 파싱 → 센서/문자 표시
//   검색  : fstBlank, sndBlank, targetRow, targetCol
//   배선  : LCD/BH1750 D1/D2; DHT D4
//   수정  : 공백 포함 문자열 파싱 및 BH1750 대기 주의
//
//
// ============================================================================
// [C11] CH11 — SPI / NFC
// ============================================================================
// [11-A] NFC UID 및 읽기/쓰기/지우기
//   키워드: RFID, UID, MIFARE, read, write, erase
//   파일  : CH11_SPI_NFC/CH11_SPI_NFC_A/CH11_SPI_NFC_A.ino
//   동작  : 카드 인식 → 명령 처리
//   검색  : MFRC522, UID
//   배선  : SPI 배선은 파일 확인
//   수정  : 블록·인증키·전압 확인
//
// [11-B] 허가 UID 출입 제어
//   키워드: 허가 카드, 출입, 인증
//   파일  : CH11_SPI_NFC/CH11_SPI_NFC_B/CH11_SPI_NFC_B.ino
//   동작  : UID 비교 → 허가/거부
//   검색  : UID, MFRC522
//   배선  : SPI 배선은 파일 확인
//   수정  : UID 길이 및 비교값 확인
//
// [11-C] NFC 문자열 저장
//   키워드: 카드 쓰기, 문자열, 읽기 확인
//   파일  : CH11_SPI_NFC/CH11_SPI_NFC_C/CH11_SPI_NFC_C.ino
//   동작  : 문자열 → 블록 쓰기 → 확인
//   검색  : MIFARE_Write, MIFARE_Read
//   배선  : SPI 배선은 파일 확인
//   수정  : 블록 크기와 제어 블록 보호
//
// [11-D] NFC NTP 날짜 저장
//   키워드: 날짜, 시간, NTP, NFC, 덤프
//   파일  : CH11_SPI_NFC/CH11_SPI_NFC_D/CH11_SPI_NFC_D.ino
//   동작  : 시간 조회 → 카드 쓰기
//   검색  : NTP, MFRC522
//   배선  : SPI + 네트워크
//   수정  : 외부 NTP 불가; 시간 입력 방식 변경은 허용 시
//
//
// ============================================================================
// [C12] CH12 — UART
// ============================================================================
// [12-A] UART 프레임 명령
//   키워드: @CMD#VAL!, LED, RGB, 문자열 프레임
//   파일  : CH12_UART/CH12_UART_A/CH12_UART_A.ino
//   동작  : 수신 → 프레임 파싱 → 제어
//   검색  : indexOf, substring, Serial2
//   배선  : 스케치 [배선] 확인
//   수정  : 시작/구분/종료 문자 일치
//
// [12-B_A] 보드 직결 송신/응답 표시
//   키워드: 유선 UART, A 보드 입력, 송신
//   파일  : CH12_UART/CH12_UART_B_A/CH12_UART_B_A.ino
//   동작  : USB 입력 → Serial2 → 응답
//   검색  : UART2_BAUD, Serial2
//   배선  : A D5→B D6, A D6←B D5, GND 공통
//   수정  : 상대 B_B; 양쪽 baud 동일
//
// [12-B_B] 보드 직결 수신
//   키워드: 유선 UART, B 보드 수신, 출력
//   파일  : CH12_UART/CH12_UART_B_B/CH12_UART_B_B.ino
//   동작  : Serial2 수신 → trim → 출력
//   검색  : UART2_BAUD, Serial2
//   배선  : A D5→B D6, A D6←B D5, GND 공통
//   수정  : 상대 B_A; 응답 필요시 loop 확인/보완
//
// [12-C_A] 유선 계산기 A
//   키워드: UART, 계산식, 결과 수신
//   파일  : CH12_UART/CH12_UART_C_A/CH12_UART_C_A.ino
//   동작  : 입력 → 송신 → RES/ERR
//   검색  : Serial2, UART2_BAUD
//   배선  : 교차 TX/RX + GND
//   수정  : 상대 C_B
//
// [12-C_B] 유선 계산기 B
//   키워드: UART, 사칙연산, 계산 결과 회신
//   파일  : CH12_UART/CH12_UART_C_B/CH12_UART_C_B.ino
//   동작  : 수신 → calculate → RES/ERR
//   검색  : calculate, calcError, Serial2
//   배선  : 교차 TX/RX + GND
//   수정  : 상대 C_A
//
//
// ============================================================================
// [C13] CH13 — Bluetooth
// ============================================================================
// [13-A] BT 프레임 LED/RGB/TMP
//   키워드: Bluetooth, HC-06, @CMD#VAL!, LED, RGB, TMP
//   파일  : CH13_Bluetooth/CH13_Bluetooth_A/CH13_Bluetooth_A.ino
//   동작  : BT 수신 → 명령 처리
//   검색  : Serial3, FRAME, indexOf
//   배선  : HC-06; 파일 핀 확인
//   수정  : BT와 RGB 핀 충돌 확인; 상대 기기 허용 여부 확인
//
// [13-B] BT 과제13 프레임
//   키워드: !CMD@VAL#, RGB, TMP, 과제13
//   파일  : CH13_Bluetooth/CH13_Bluetooth_B/CH13_Bluetooth_B.ino
//   동작  : 수신 → !/@/# 파싱 → 처리
//   검색  : BT_BAUD, RxPin, TxPin, rLedPin
//   배선  : BT TXD D6 RXD D7; RGB D7/D8/D0
//   수정  : TxPin과 rLedPin 모두 GPIO13 충돌; PWM 핀 검증
//
// [13-C] HC-06 AT 설정
//   키워드: AT, HC-06, 이름, baud
//   파일  : CH13_Bluetooth/CH13_Bluetooth_C/CH13_Bluetooth_C.ino
//   동작  : USB ↔ BT AT 전달
//   검색  : Serial3, BT_BAUD
//   배선  : HC-06; 파일 핀 확인
//   수정  : 모듈 모드·baud 확인
//
//
// ============================================================================
// [C14] CH14 — LoRa
// ============================================================================
// [14-A] AT 수동 확인
//   키워드: AT, 초기 설정, +OK, 터미널
//   파일  : CH14_LoRa/CH14_LoRa_A/CH14_LoRa_A.ino
//   동작  : USB 입력 → 모듈 → 출력
//   검색  : Serial2, RxPin, TxPin
//   배선  : LoRa TXD D6 RXD D5
//   수정  : Both NL & CR; 수동 명령
//
// [14-B] 주기 송신
//   키워드: 2초, N초, 카운트, 송신
//   파일  : CH14_LoRa/CH14_LoRa_B/CH14_LoRa_B.ino
//   동작  : millis → value++ → loraSend
//   검색  : interval, value, lastTime
//   배선  : LoRa 공통
//   수정  : 상대 C; 기본 내 주소 115
//
// [14-C] 단방향 수신 출력
//   키워드: 수신, RSSI, +RCV, payload
//   파일  : CH14_LoRa/CH14_LoRa_C/CH14_LoRa_C.ino
//   동작  : +RCV → 필드 분리 → 출력
//   검색  : rcvString, rxData, indexOf
//   배선  : LoRa 공통
//   수정  : 상대 B; 콤마 payload는 loraReceive() 활용
//
// [14-D] DHT·LED 명령 처리
//   키워드: DHT, 온습도, LED ON, LED OFF, 응답
//   파일  : CH14_LoRa/CH14_LoRa_D/CH14_LoRa_D.ino
//   동작  : 수신 → 명령 비교 → 센서/LED
//   검색  : loraReceive, readTemperature, loraSend
//   배선  : LoRa + DHT D4; 온보드 LED
//   수정  : 상대 E; DHT D4와 온보드 LED D4 충돌 가능
//
// [14-E] 명령 입력·응답 표시
//   키워드: 양방향, 시리얼, 원격 명령
//   파일  : CH14_LoRa/CH14_LoRa_E/CH14_LoRa_E.ino
//   동작  : 입력 → 송신 → 수신 출력
//   검색  : Serial.readStringUntil, loraSend, loraReceive
//   배선  : LoRa 공통
//   수정  : 상대 D; LCD는 수신 조건에서 추가
//
// [14-F] 계산기 요청 A
//   키워드: 수식, 사칙연산, 결과 표시, 타임아웃
//   파일  : CH14_LoRa/CH14_LoRa_F/CH14_LoRa_F.ino
//   동작  : 수식 송신 → RES/ERR 수신
//   검색  : lastExpr, REPLY_TIMEOUT, loraReceive
//   배선  : LoRa 공통
//   수정  : 상대 G; A=116 기본
//
// [14-G] 계산기 처리 B (결과 회신 → 게이트웨이 시리얼)
//   키워드: 계산, 숫자, 소수, 나눗셈, 결과 회신
//   파일  : CH14_LoRa/CH14_LoRa_G/CH14_LoRa_G.ino
//   동작  : 수신 → calculate → RES/ERR
//   검색  : calculate, findOperator, isNumber, calcError
//   배선  : LoRa 공통
//   수정  : 상대 F; B=115 기본; LCD는 성공 분기에 추가
//   [!]   엔드노드 LCD 직접 표시는 N_B 사용
//
// [14-N_A] 계산기 게이트웨이 (엔드노드 LCD 출력용) [기출 추가]
//   키워드: 계산기, 수식 전송, LCD 출력, 게이트웨이
//   파일  : CH14_LoRa/CH14_LoRa_N_A/CH14_LoRa_N_A.ino
//   동작  : 시리얼 입력 → loraSend; 응답 대기 없음
//   검색  : PEER_ADDRESS, loraSend
//   배선  : LoRa 공통 (N_A에 LCD 없음)
//   수정  : 상대 N_B; A=116 기본
//
// [14-N_B] 계산기 엔드노드 LCD 출력 [기출 추가]
//   키워드: 계산기, LCD, 사칙연산, 엔드노드, calculate, showResult
//   파일  : CH14_LoRa/CH14_LoRa_N_B/CH14_LoRa_N_B.ino
//   동작  : 수신 → calculate → showResult(lcd 행0:식, 행1:"= 결과")
//   검색  : calculate, showResult, ENABLE_REPLY, LCD_ADDRESS
//   배선  : LoRa D5/D6; LCD SDA D2 SCL D1 (충돌 없음)
//   수정  : 상대 N_A; B=115 기본; LCD_ADDRESS 0x27/0x3F; ENABLE_REPLY 0→1
//   오류  : ERR:DIV0 / ERR:FORMAT — LCD 행1에 표시
//
// [14-H] 카운트 LCD·RGB 표시
//   키워드: 터치, LCD, RGB, reset, count
//   파일  : CH14_LoRa/CH14_LoRa_H/CH14_LoRa_H.ino
//   동작  : 수신 → showCount → 색/표시
//   검색  : showCount, setRGB, PIN_R, PIN_G, PIN_B
//   배선  : LoRa + LCD D1/D2; RGB D7/D8/D3
//   수정  : 상대 I; 기본 내 1183; reset 수신/회신
//
// [14-I] 터치 카운트 송신
//   키워드: 터치, 횟수, reset, 누름, 뗌
//   파일  : CH14_LoRa/CH14_LoRa_I/CH14_LoRa_I.ino
//   동작  : 에지 → count++ → 전송
//   검색  : TOUCH_PIN, nowTouch, lastTouch, count
//   배선  : LoRa + 터치 D4
//   수정  : 상대 H; 내 1184; 현재 뗌 카운트, reset은 I의 USB 입력
//
// [14-J] 프레임 요청 A
//   키워드: @CMD#VAL!, makeFrame, 명령 송신
//   파일  : CH14_LoRa/CH14_LoRa_J/CH14_LoRa_J.ino
//   동작  : 입력 → makeFrame → 수신 parseFrame
//   검색  : FRAME_START, FRAME_SEP, FRAME_END, RESP_TIMEOUT
//   배선  : LoRa 공통
//   수정  : 상대 K; 기본 @ # !, K와 다름
//
// [14-K] 프레임 처리 B
//   키워드: !CMD@VAL#, LED, ECHO, handleCommand
//   파일  : CH14_LoRa/CH14_LoRa_K/CH14_LoRa_K.ino
//   동작  : 수신 → parseFrame → 처리 → 응답
//   검색  : FRAME_START, FRAME_SEP, FRAME_END, handleCommand
//   배선  : LoRa + 온보드 LED
//   수정  : 상대 J; 기본 ! @ #, J와 일치시켜야 함
//
// [14-L] 인터럽트 카운트 송신
//   키워드: ISR, 터치, FALLING, volatile, 카운트
//   파일  : CH14_LoRa/CH14_LoRa_L/CH14_LoRa_L.ino
//   동작  : ISR 플래그 → loop 송신
//   검색  : INT_MODE, INT_PIN, DEBOUNCE_MS, intOccur
//   배선  : LoRa + 터치 D4
//   수정  : 상대 C 또는 H; 주소/형식 조정
//
// [14-M] ACK·재전송 요청측
//   키워드: ACK, timeout, 재전송, sequence
//   파일  : CH14_LoRa/CH14_LoRa_M/CH14_LoRa_M.ino
//   동작  : sendWithAck → ACK 기다림
//   검색  : ACK_TIMEOUT, MAX_RETRY, makeFrame, sendWithAck
//   배선  : LoRa 공통
//   수정  : 전용 응답 상대 없음; @MSG#n:text! → @ACK#n! 구현 필요
//
//
// ============================================================================
// [C15] CH15 — Sleep
// ============================================================================
// [15-A] DHT22 주기 수면
//   키워드: deepSleep, DHT, 주기 깨우기
//   파일  : CH15_Sleep/CH15_Sleep_A/CH15_Sleep_A.ino
//   동작  : 측정 → deepSleep → 재부팅
//   검색  : ESP.deepSleep, DHT
//   배선  : D0→RST + DHT; 파일 확인
//   수정  : 시간 단위 마이크로초; 업로드 후 D0-RST 연결
//
// [15-B] 타이머 수면·재부팅
//   키워드: deepSleep, wakeup, timer
//   파일  : CH15_Sleep/CH15_Sleep_B/CH15_Sleep_B.ino
//   동작  : setup → 수면 → 재부팅
//   검색  : ESP.deepSleep
//   배선  : D0→RST
//   수정  : 시간 단위 확인
//
// [15-C] 외부 리셋 깨우기
//   키워드: deepSleep(0), 버튼, RST
//   파일  : CH15_Sleep/CH15_Sleep_C/CH15_Sleep_C.ino
//   동작  : LED → 무기한 수면 → RST
//   검색  : ESP.deepSleep(0), RST
//   배선  : LED D5; RST-GND 순간 버튼
//   수정  : D0 시간 깨움과 구분
//
// [15-D] RTC 메모리 센서
//   키워드: RTC, 저장, 수면, 센서
//   파일  : CH15_Sleep/CH15_Sleep_D/CH15_Sleep_D.ino
//   동작  : 측정 → RTC 저장 → 수면
//   검색  : rtcUserMemory, ESP.deepSleep
//   배선  : 파일 [배선] 확인
//   수정  : 재부팅 후 데이터 복원 확인
//
// [15-E] WiFi 모뎀 슬립
//   키워드: modem sleep, WiFi, 절전
//   파일  : CH15_Sleep/CH15_Sleep_E/CH15_Sleep_E.ino
//   동작  : WiFi 절전 설정
//   검색  : WiFi, sleep
//   배선  : 네트워크 조건 확인
//   수정  : DeepSleep과 구분
//
//
// ============================================================================
// [M] 복합 문제 — 조립할 기능 선택
// ============================================================================
//   기본 통신 패턴을 통째로 열고 필요한 부품 블록만 이식.
//   계산 : CH14_LoRa_G / CH01_Serial_A → calculate + 보조함수 전체
//   문자열 파싱 : CH01_Serial_B / CH14_LoRa_K → indexOf / substring / parseFrame
//   LCD : CH10_I2C_LCD_A / CH10_I2C_LCD_E → 객체·init·setCursor·print
//   RGB : CH04_LED_RGB_A / CH07_PWM_Servo_D → 색 매핑 또는 PWM
//   온습도/조도 : CH06_AnalogSensor_A / CH06_AnalogSensor_D → 객체·begin·측정·오류 검사
//   터치/PIR : CH05_DigitalInput_A / CH08_HWInterrupt_B → 폴링 또는 ISR
//   시간/주기 : CH04_LED_RGB_D / CH09_Timer_A → millis 또는 Ticker
//
//   [1. INCLUDE]   라이브러리 / Common 헤더
//   [2. GLOBAL]    핀 / 주소 / 주기 / 객체 / 상태 변수
//   [3. FUNCTION]  필요한 함수 및 보조 함수 (ISR 포함)
//   [4. SETUP]     pinMode, begin, init 등 초기화
//   [5. LOOP]      통신의 수신 분기나 주기 조건 안에 기능 추가
//   [수정] [배선] [물리적 배선] → 각 패턴 파일에서 직접 검색.
//   매크로 설정은 Common 헤더 include 앞; setup/loop 각 하나만 유지.
//
// ============================================================================
// [P] 핀 충돌 및 오류 해결
// ============================================================================
//   D0=GPIO16  D1=GPIO5   D2=GPIO4   D3=GPIO0   D4=GPIO2
//   D5=GPIO14  D6=GPIO12  D7=GPIO13  D8=GPIO15  A0=ADC
//   실제 선택한 코드의 [배선]을 우선. 표준 배선은 00_MASTER_WIRING.md 참조.
//   D3/D4는 부팅 HIGH, D8은 LOW 필요. D0-RST 시간 깨움 배선은 업로드 시 확인.
//   LCD/BH1750: SCL D1, SDA D2; 전원 및 I2C 풀업 전압 확인.
//   CH13 B: Bluetooth TxPin과 RGB R가 GPIO13(D7) 중복 → 재배치.
//   CH14 D: DHT22 DATA D4와 온보드 LED가 같은 핀일 수 있음 → 재배치.
//   CH07 D: RGB B D0의 PWM 지원은 사용 코어/보드 기준 확인.
//   CH09 C: LED D5는 LoRa TX D5와 충돌. CH14 H의 RGB B는 D3 (다른 패턴 D0).
//   ISR 내부에서 Serial/LCD/LoRa 전송 대신 volatile 카운트·플래그 사용.
//
//   컴파일 오류 → 보드 NodeMCU 1.0, 라이브러리, .h 동봉, 중복 setup/loop/함수 확인
//   업로드 실패 → COM 포트 및 모니터 점유, 부팅 핀 D3/D4/D8 연결, D0-RST 연결 확인
//   LoRa +OK 없음 → 전원 3V3, 공통 GND, TX/RX 교차, baud, AT 줄 끝 확인
//   LoRa 수신 없음 → 주소 쌍, NETWORK_ID, BAND, PARAMETER 확인; A로 AT 점검
//   수신되나 분기 실패 → trim(), 프레임 시작/종료/구분자, 문자열 대소문자, 콤마 payload 확인
//   LCD 표시 없음 → 주소, D1/D2, 대비, 전원과 I2C 전압 확인
//   DHT NaN → DATA 핀, 풀업, DHT22 타입, 최소 2초 측정 간격
//   RGB 이상 → 공통극, 저항, 색별 실제 핀, PWM 범위·핀 지원 확인
//   DeepSleep 안 깸 → 시간 깨움은 D0-RST, 외부 깨움은 RST 순간 LOW; 시간 단위 확인
//
// ============================================================================
// [R] 통합 참고본 / 검증 범위
// ============================================================================
//   분리 패턴으로 찾지 못하면 각 CH 폴더 바로 아래의 동일 이름 .ino 확인.
//   CH01_Serial/CH01_Serial.ino
//   CH02_WiFi/CH02_WiFi.ino
//   CH03_MQTT/CH03_MQTT.ino
//   CH04_LED_RGB/CH04_LED_RGB.ino
//   CH05_DigitalInput/CH05_DigitalInput.ino
//   CH06_AnalogSensor/CH06_AnalogSensor.ino
//   CH07_PWM_Servo/CH07_PWM_Servo.ino
//   CH08_HWInterrupt/CH08_HWInterrupt.ino
//   CH09_Timer/CH09_Timer.ino
//   CH10_I2C_LCD/CH10_I2C_LCD.ino
//   CH11_SPI_NFC/CH11_SPI_NFC.ino
//   CH12_UART/CH12_UART.ino
//   CH13_Bluetooth/CH13_Bluetooth.ino
//   CH14_LoRa/CH14_LoRa.ino
//   CH15_Sleep/CH15_Sleep.ino
//   통합본은 활성/비활성 코드 혼재. 필요한 블록만 확인.
//   이 파일은 기존 HTML 및 GitHub 코드조립 가이드를 옮긴 정적 탐색 색인.
//   코드의 실제 동작/회로/컴파일은 미검증. 시험 요구 사항과 배선을 확인.
//   10_주차별_참조 밖의 파일은 선택 대상으로 넣지 않았음.

// 색인 전용: 실행 동작 없음. 업로드하지 마세요.
void setup() {}
void loop() {}
