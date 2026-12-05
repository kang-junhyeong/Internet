# 05-01 입출력 복합 응용 (LoRa 없음, [자체] 제작)

모든 스케치: 분류 **[자체]**, 시리얼 115200 bps(줄 끝 "새 줄"), 인터넷 불필요, esp8266 코어 3.1.2 / NodeMCU 1.0 으로 컴파일.
핀·임계값·주기는 각 .ino 의 `// ===== [시험 수정 구간] =====` 에 모여 있음. 실제 하드웨어 검증은 하지 않음(보드 미연결).

| 폴더 | 기능 | 부품/핀 | 관련 교재 실습 | 컴파일 |
|---|---|---|---|---|
| IO01_ButtonModeLED | 터치/버튼 누를 때마다 LED 모드 OFF→ON→BLINK→FADE, 시리얼 0~3 | 터치 D4, LED D5(PWM) | 5-2 터치, 7-1 PWM 페이드, 4-2 millis | 성공 |
| IO02_TouchRGBCycle | 터치 → RGB 8색 순환, 시리얼 F/R 로 정/역방향, 0~7 직접 선택 | 터치 D4, RGB D1/D2/D3 | 5-2, 5-3 (RGBLED_Display) | 성공 |
| IO03_PIRAutoLight | PIR 감지 시 조명 ON, 마지막 감지 후 N초 무감지면 OFF, 재감지 연장, 시리얼 보고(T20 으로 시간 변경) | PIR D4, LED D5 | 5-5 PIR LED, 9-2 10초 유지 | 성공 |
| IO04_TempRGBBands | 온도 → RGB (파랑 <20, 초록 20~27, 빨강 >27), DHT22/TMP36 선택(DHT/TMP), LOW/HIGH 명령으로 기준 변경 | DHT22 D7 또는 TMP36 A0, RGB D1/D2/D3 | 6-1 TMP36, 6-3 DHT22, 6-5 | 성공 |
| IO05_PotPWMLED | 가변저항 → LED 밝기 PWM, 변할 때만 ADC/PWM/% 막대 출력, I = 반전 | 가변저항 A0, LED D5 | 7-2 가변저항 PWM | 성공 |
| IO06_PotServo | 가변저항 → 서보 각도(범위 설정), 숫자 입력 시 수동 각도, A 로 복귀 | 가변저항 A0, 서보 D7 attach(13,500,2400) | 7-4 서보 | 성공 |
| IO07_PotStagedOutput | 가변저항 0~1023 → 5단계: LED 개수(0~4) + RGB 색 + 서보 0/45/90/135/180 | A0, LED D5/D6/D0/D8, RGB D1/D2/D3, 서보 D7 | 6-5, 7-4 | 성공 |
| IO08_LightInverseLED | BH1750 조도 → 어두울수록 LED 밝게(반비례), DARK/BRIGHT 기준 변경 | BH1750 0x23 (SCL D1, SDA D2, raw Wire), LED D5 | 10-2 BH1750, 7장 PWM | 성공 |
| IO09_SerialControlPanel | 시리얼 메뉴 제어판 `processCommand()`: LED ON/OFF, PWM n, RGB 색/r,g,b, SERVO a, READ, AUTO n, STATUS, HELP | LED D5, RGB D1/D2/D3, 서보 D7, **DHT22 D6(재배치)**, 가변저항 A0 | 4-3, 4-5, 7-2, 7-4, 6-3, 12-5 | 성공 |

## 핀 결정 메모
- IO09: 서보가 D7 → DHT22 를 표준 D7 에서 **D6(GPIO12)** 로 이동.
- IO07: 모든 출력을 동시에 쓰므로 LED 막대에 D5/D6/D0/D8 사용. D8(GPIO15)은 부팅 시 LOW 필요 → LED+저항→GND 연결은 문제 없음(풀업 금지). 필요 없는 출력은 `USE_LEDBAR/USE_RGB/USE_SERVO = false`.
- `#define PRESSED LOW` 기본: 터치센서(IM120710023, 터치=LOW [확정 5장])와 푸시버튼(핀-버튼-GND, 내부 풀업 자동 설정) 모두 LOW. (검수 수정: 이전 기본값 HIGH는 터치센서에서 반대로 동작)

## 문제 키워드 → 스케치
- "버튼/터치로 LED 모드 바꾸기", "켜기·끄기·깜빡임·페이드" → IO01
- "터치할 때마다 색 변경", "순서 반대로", "RGB 순환" → IO02
- "사람 감지 자동 조명", "일정 시간 후 꺼짐", "PIR + 타이머 연장" → IO03
- "온도에 따라 색", "온도 구간", "DHT22 또는 TMP36" → IO04
- "가변저항으로 밝기" → IO05 / "가변저항으로 서보" → IO06
- "단계별 출력", "레벨 표시", "LED 개수로 표시", "구간별 서보 위치" → IO07
- "어두우면 켜지는 등", "조도 반비례 밝기", "BH1750 + LED" → IO08
- "시리얼 명령으로 여러 장치 제어", "메뉴", "명령 해석 함수", "STATUS/READ" → IO09
- LCD 와 결합해야 하면 → `02_인터럽트_타이머` 의 `lcdPrintLine()` 을 복사 (LCD 쓰면 RGB 를 D6/D7/D8 로 이동, IT03 참고)
