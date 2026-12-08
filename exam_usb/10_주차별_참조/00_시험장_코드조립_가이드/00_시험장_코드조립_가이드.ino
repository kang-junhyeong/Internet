const char* x = R"X(

사물인터넷 실기: 문제 → 코드 조립

사용 방법
1. 아래 키워드로 패턴 폴더를 선택한다.
2. 폴더째 Arduino IDE로 열면 함께 포함된 .h가 자동으로 사용된다. 헤더가 없는 경우 코드 하단 전체 코드만 새 스케치로 복사한다.
3. 각 파일 상단의 문제/배선/동작을 먼저 읽고 [1. INCLUDE]~[5. LOOP] 영역을 확인한다.
4. [수정] 주소·핀·주기·명령어를 변경한다. 다른 기능을 합칠 때 setup/loop 각각 하나, 중복 선언 금지.
5. 실제 업로드 전 컴파일과 하드웨어 동작 확인. WiFi/MQTT는 AP/브로커가 필요하고 Bluetooth는 연결 상대가 필요하다.

공통 파일
Common은 반복되는 구현만 모아 두었다. 각 패턴 폴더에 같은 헤더를 동봉했으므로 별도 복사 불필요. 주소·핀 설정은 패턴 파일 상단에서 바꾼다. 헤더의 기본값만 수정하면 패턴별 override가 우선한다.

CH03_MQTT/CH03_MQTT_Common/MQTT_Common.h
CH04_LED_RGB/CH04_LED_RGB_Common/RGB_Common.h
CH07_PWM_Servo/CH07_PWM_Servo_Common/Servo_Common.h
CH10_I2C_LCD/CH10_I2C_LCD_Common/LCD_Common.h
CH11_SPI_NFC/CH11_SPI_NFC_Common/NFC_Common.h
CH12_UART/CH12_UART_Common/UART_Common.h
CH13_Bluetooth/CH13_Bluetooth_Common/Bluetooth_Common.h
CH14_LoRa/CH14_LoRa_Common/LoRa_Common.h

문제 키워드별 파일

CH01 A   사칙연산, 계산식                                   CH01_Serial/CH01_Serial_A/CH01_Serial_A.ino
CH01 B   문자열, indexOf, substring, trim                   CH01_Serial/CH01_Serial_B/CH01_Serial_B.ino
CH01 C   char 배열, c_str, sprintf                          CH01_Serial/CH01_Serial_C/CH01_Serial_C.ino
CH02 A   STA, 웹서버, AP 접속                               CH02_WiFi/CH02_WiFi_A/CH02_WiFi_A.ino
CH02 B   SoftAP, 오프라인 웹, LED                           CH02_WiFi/CH02_WiFi_B/CH02_WiFi_B.ino
CH02 C   WiFi 초기화, setup_wifi                            CH02_WiFi/CH02_WiFi_C/CH02_WiFi_C.ino
CH02 D   NTP, 현재 시각                                     CH02_WiFi/CH02_WiFi_D/CH02_WiFi_D.ino
CH03 A   MQTT, 주기 발행                                    CH03_MQTT/CH03_MQTT_A/CH03_MQTT_A.ino
CH03 B   MQTT, 구독, LED, RGB                               CH03_MQTT/CH03_MQTT_B/CH03_MQTT_B.ino
CH03 C_A MQTT, 계산기, 식 전송                              CH03_MQTT/CH03_MQTT_C_A/CH03_MQTT_C_A.ino
CH03 C_B MQTT, 계산기, 계산 회신                            CH03_MQTT/CH03_MQTT_C_B/CH03_MQTT_C_B.ino
CH03 D   MQTT, Will, 비정상 종료                            CH03_MQTT/CH03_MQTT_D/CH03_MQTT_D.ino
CH04 A   RGB, 0~4, 색 선택                                  CH04_LED_RGB/CH04_LED_RGB_A/CH04_LED_RGB_A.ino
CH04 B   LED ON, LED OFF, 외부 LED                          CH04_LED_RGB/CH04_LED_RGB_B/CH04_LED_RGB_B.ino
CH04 C   MQTT, RGB 구독                                     CH04_LED_RGB/CH04_LED_RGB_C/CH04_LED_RGB_C.ino
CH04 D   millis, 블링크, 주기                               CH04_LED_RGB/CH04_LED_RGB_D/CH04_LED_RGB_D.ino
CH05 A   터치, 폴링, RGB, 하강에지                          CH05_DigitalInput/CH05_DigitalInput_A/CH05_DigitalInput_A.ino
CH05 B   PIR, 움직임, LED                                   CH05_DigitalInput/CH05_DigitalInput_B/CH05_DigitalInput_B.ino
CH05 C   자석 스위치, 상태 변화                             CH05_DigitalInput/CH05_DigitalInput_C/CH05_DigitalInput_C.ino
CH05 D   터치 토글, 디바운스                                CH05_DigitalInput/CH05_DigitalInput_D/CH05_DigitalInput_D.ino
CH06 A   DHT22, 온도, 습도, 2초                             CH06_AnalogSensor/CH06_AnalogSensor_A/CH06_AnalogSensor_A.ino
CH06 B   TMP36, A0, 온도                                    CH06_AnalogSensor/CH06_AnalogSensor_B/CH06_AnalogSensor_B.ino
CH06 C   가변저항, ADC, A0                                  CH06_AnalogSensor/CH06_AnalogSensor_C/CH06_AnalogSensor_C.ino
CH06 D   BH1750, 조도, I2C                                  CH06_AnalogSensor/CH06_AnalogSensor_D/CH06_AnalogSensor_D.ino
CH07 A   가변저항, 서보, map                                 CH07_PWM_Servo/CH07_PWM_Servo_A/CH07_PWM_Servo_A.ino
CH07 B   각도 입력, 서보                                    CH07_PWM_Servo/CH07_PWM_Servo_B/CH07_PWM_Servo_B.ino
CH07 C   PWM, 밝기, 가변저항                                CH07_PWM_Servo/CH07_PWM_Servo_C/CH07_PWM_Servo_C.ino
CH07 D   RGB PWM, 콤마, 0~255                               CH07_PWM_Servo/CH07_PWM_Servo_D/CH07_PWM_Servo_D.ino
CH07 E   서보, 반복, 각도 순환                              CH07_PWM_Servo/CH07_PWM_Servo_E/CH07_PWM_Servo_E.ino
CH08 A   터치, FALLING, 인터럽트, RGB                       CH08_HWInterrupt/CH08_HWInterrupt_A/CH08_HWInterrupt_A.ino
CH08 B   PIR, RISING, 인터럽트                              CH08_HWInterrupt/CH08_HWInterrupt_B/CH08_HWInterrupt_B.ino
CH08 C   디바운스, 카운트, 인터럽트                         CH08_HWInterrupt/CH08_HWInterrupt_C/CH08_HWInterrupt_C.ino
CH08 D   CHANGE, Timer1, 누르는 동안                        CH08_HWInterrupt/CH08_HWInterrupt_D/CH08_HWInterrupt_D.ino
CH09 A   Ticker, 2초, LED 반전                              CH09_Timer/CH09_Timer_A/CH09_Timer_A.ino
CH09 B   Ticker, RGB 순환                                   CH09_Timer/CH09_Timer_B/CH09_Timer_B.ino
CH09 C   PIR, Timer1, 10초                                  CH09_Timer/CH09_Timer_C/CH09_Timer_C.ino
CH09 D   스톱워치, Ticker, 터치                             CH09_Timer/CH09_Timer_D/CH09_Timer_D.ino
CH10 A   LCD, 열 행 문자열, 0-based                         CH10_I2C_LCD/CH10_I2C_LCD_A/CH10_I2C_LCD_A.ino
CH10 B   LCD, DHT22, 2초                                    CH10_I2C_LCD/CH10_I2C_LCD_B/CH10_I2C_LCD_B.ino
CH10 C   LCD, BH1750, 조도                                  CH10_I2C_LCD/CH10_I2C_LCD_C/CH10_I2C_LCD_C.ino
CH10 D   LCD, Ticker, 카운터                                CH10_I2C_LCD/CH10_I2C_LCD_D/CH10_I2C_LCD_D.ino
CH10 E   LCD, 문자열 행 열, GetTemp, GetHumi, GetLight       CH10_I2C_LCD/CH10_I2C_LCD_E/CH10_I2C_LCD_E.ino
CH11 A   NFC, RFID, UID, 읽기/쓰기/지우기                   CH11_SPI_NFC/CH11_SPI_NFC_A/CH11_SPI_NFC_A.ino
CH11 B   UID, 허가 카드, 출입                               CH11_SPI_NFC/CH11_SPI_NFC_B/CH11_SPI_NFC_B.ino
CH11 C   NFC, 문자열 저장, 읽기 확인                        CH11_SPI_NFC/CH11_SPI_NFC_C/CH11_SPI_NFC_C.ino
CH11 D   NFC, NTP, 날짜, 시간, 덤프                         CH11_SPI_NFC/CH11_SPI_NFC_D/CH11_SPI_NFC_D.ino
CH12 A   UART 프레임, @CMD#VAL!, LED, RGB                   CH12_UART/CH12_UART_A/CH12_UART_A.ino
CH12 B_A UART, 보드간, 송신                                 CH12_UART/CH12_UART_B_A/CH12_UART_B_A.ino
CH12 B_B UART, 보드간, 수신                                 CH12_UART/CH12_UART_B_B/CH12_UART_B_B.ino
CH12 C_A UART, 계산기, 식 전송                              CH12_UART/CH12_UART_C_A/CH12_UART_C_A.ino
CH12 C_B UART, 계산기, 계산 회신                            CH12_UART/CH12_UART_C_B/CH12_UART_C_B.ino
CH13 A   Bluetooth, @CMD#VAL!, LED, RGB, TMP                CH13_Bluetooth/CH13_Bluetooth_A/CH13_Bluetooth_A.ino
CH13 B   Bluetooth, !CMD@VAL#, 과제13                       CH13_Bluetooth/CH13_Bluetooth_B/CH13_Bluetooth_B.ino
CH13 C   Bluetooth, AT, HC-06 설정                          CH13_Bluetooth/CH13_Bluetooth_C/CH13_Bluetooth_C.ino
CH14 A   LoRa, AT, 초기 설정 확인                           CH14_LoRa/CH14_LoRa_A/CH14_LoRa_A.ino
CH14 B   LoRa, N초마다, 주기 전송, 카운트                   CH14_LoRa/CH14_LoRa_B/CH14_LoRa_B.ino
CH14 C   LoRa, 단방향 수신, 출력                            CH14_LoRa/CH14_LoRa_C/CH14_LoRa_C.ino
CH14 D   LoRa, 요청 응답, DHT, LED                          CH14_LoRa/CH14_LoRa_D/CH14_LoRa_D.ino
CH14 E   LoRa, 시리얼 입력, 양방향, 명령 전송               CH14_LoRa/CH14_LoRa_E/CH14_LoRa_E.ino
CH14 F   LoRa, 계산기, 수식 입력 (결과→게이트웨이 시리얼)   CH14_LoRa/CH14_LoRa_F/CH14_LoRa_F.ino
CH14 G   LoRa, 계산기, 결과 회신 (→게이트웨이 시리얼)       CH14_LoRa/CH14_LoRa_G/CH14_LoRa_G.ino
CH14 N_A LoRa, 계산기, 수식 전송 (결과→엔드노드 LCD)        CH14_LoRa/CH14_LoRa_N_A/CH14_LoRa_N_A.ino
CH14 N_B LoRa, 계산기, LCD 출력 (N_A와 쌍, ENABLE_REPLY)   CH14_LoRa/CH14_LoRa_N_B/CH14_LoRa_N_B.ino
CH14 H   LoRa, 터치 카운트, LCD, RGB, reset                 CH14_LoRa/CH14_LoRa_H/CH14_LoRa_H.ino
CH14 I   LoRa, 터치 카운트, reset, 전송                     CH14_LoRa/CH14_LoRa_I/CH14_LoRa_I.ino
CH14 J   LoRa, 프레임, @CMD#VAL!, 명령 전송                 CH14_LoRa/CH14_LoRa_J/CH14_LoRa_J.ino
CH14 K   LoRa, 프레임, !CMD@VAL#, 명령 처리                 CH14_LoRa/CH14_LoRa_K/CH14_LoRa_K.ino
CH14 L   LoRa, 하드웨어 인터럽트, 카운트                    CH14_LoRa/CH14_LoRa_L/CH14_LoRa_L.ino
CH14 M   LoRa, ACK, 재전송, 타임아웃                        CH14_LoRa/CH14_LoRa_M/CH14_LoRa_M.ino
CH15 A   Deep Sleep, DHT22, 주기 깨우기                     CH15_Sleep/CH15_Sleep_A/CH15_Sleep_A.ino
CH15 B   Deep Sleep, 타이머, 재부팅                         CH15_Sleep/CH15_Sleep_B/CH15_Sleep_B.ino
CH15 C   Deep Sleep, 외부 깨움, 버튼                        CH15_Sleep/CH15_Sleep_C/CH15_Sleep_C.ino
CH15 D   Deep Sleep, RTC 메모리, 센서                       CH15_Sleep/CH15_Sleep_D/CH15_Sleep_D.ino
CH15 E   모뎀 슬립, WiFi 절전                               CH15_Sleep/CH15_Sleep_E/CH15_Sleep_E.ino

)X";
void setup(){}
void loop(){}
