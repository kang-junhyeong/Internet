# 01_개발환경_설정 — 시험장 Arduino IDE + ESP8266 환경 준비

> [확정] 강의/교재 내용 · [자체] 이 USB용 정리 · 시험장 인터넷 불가
> 이 폴더의 `오프라인설치파일_반입여부미확정/`은 **반입 허용 여부 미확정**. 교수님 허용 범위는 "기존 실습 소스코드"라고만 공지됨 → 시험 전에 확인하고, 허용되지 않으면 USB에서 빼고 갈 것.

## 1. 시험장 PC에 이미 환경이 있는지 먼저 확인 (1분)
1. Arduino IDE 실행 → **도구 > 보드** 목록에 `ESP8266 Boards` / `NodeMCU 1.0 (ESP-12E Module)`이 있는지
2. **스케치 > 라이브러리 포함** 목록에 `DHT sensor library`, `LiquidCrystal I2C`, `MFRC522`, `PubSubClient`가 있는지
3. 있으면 2절로. 없으면 5절(오프라인 설치)로.

## 2. 보드·포트 설정 [확정: 교재 1장]
| 항목 | 값 |
|---|---|
| 보드 | **NodeMCU 1.0 (ESP-12E Module)** (교재 보드 ESP-12F V2, CP2102) |
| 보드 패키지 | esp8266 by ESP8266 Community **3.1.2** |
| Upload Speed | 115200 (기본) — 업로드 실패 시 그대로 두고 케이블/포트부터 확인 |
| CPU Frequency | 80 MHz (기본) |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) (기본) |
| 포트 | 보드 연결 후 새로 생긴 COM 포트 (장치 관리자 > 포트(COM & LPT) > "Silicon Labs CP210x" 또는 "USB-SERIAL CH340") |
| 보드매니저 URL | `http://arduino.esp8266.com/stable/package_esp8266com_index.json` (파일 > 기본 설정 > 추가 보드 관리자 URL) |

- 드라이버: CP2102 보드는 Windows 10/11에서 보통 자동 인식. 포트가 안 보이면 **데이터 케이블인지**(충전 전용 케이블 X) 먼저 확인.
- 보드 2개를 동시에 꽂으면 COM 포트가 2개 생김 → **보드에 이름표(A/B) 붙이고**, 하나씩 꽂아 각각의 COM 번호를 메모해 둘 것.

## 3. 시리얼 모니터 2개 띄우기 [자체] — LoRa "창 2개" 실습용
- **Arduino IDE 2.x**: 한 창에서 시리얼 모니터는 1개 → **파일 > 새 창(New Window)** 으로 IDE 창을 하나 더 열고, 각 창에서 다른 COM 포트를 선택한 뒤 각각 시리얼 모니터 실행.
  - 창 A: A 보드 스케치 열기 → 포트 COMx → 업로드 → 시리얼 모니터
  - 창 B: B 보드 스케치 열기 → 포트 COMy → 업로드 → 시리얼 모니터
  - **업로드할 때는 그 포트의 시리얼 모니터가 포트를 점유**할 수 있음 → 업로드 실패 시 해당 창의 시리얼 모니터를 닫고 다시 업로드.
- **Arduino IDE 1.8.x**: IDE 실행 파일을 두 번 실행(인스턴스 2개)하면 각자 시리얼 모니터 사용 가능.
- 모니터 하단 설정: 통신속도 **115200 baud**, 줄 끝 **새 줄(Newline)** (LoRa AT 명령을 직접 칠 때만 **Both NL & CR**)

## 4. 업로드 → 확인 순서 (매 문제)
1. 스케치 열기(폴더명 = .ino 이름이어야 함 — USB 폴더 그대로 열면 됨)
2. `[시험 수정 구간]` 검색해서 핀/주소/주기 수정
3. 확인(✓) → 업로드(→)
4. 시리얼 모니터 115200 / 새 줄
5. 결과가 이상하면 `08_오류해결/` 참고

## 5. 오프라인 설치 (시험장 PC에 ESP8266 환경이 없을 때) [자체] — 반입 허용 시에만
폴더: `오프라인설치파일_반입여부미확정/`
```
├── package_esp8266com_index.json      ← 보드 목록 파일
├── esp8266_core_staging/              ← 보드 패키지 압축본 5개 (117MB)
│   ├── esp8266-3.1.2.zip
│   ├── x86_64-w64-mingw32.xtensa-lx106-elf-e5f9fec.220621.zip
│   ├── x86_64-w64-mingw32.mkspiffs-7fefeac.220621.zip
│   ├── x86_64-w64-mingw32.mklittlefs-30b7fc1.220621.zip
│   └── python3-3.7.2.post1-embed-win32v2a.zip
└── libraries_zip/                     ← 라이브러리 ZIP 7개
```
### 5-1. 라이브러리 (쉬움, 인터넷 불필요)
- IDE: **스케치 > 라이브러리 포함 > .ZIP 라이브러리 추가...** → `libraries_zip/`의 ZIP을 하나씩 선택
- 필요한 것: `DHT_sensor_library` + `Adafruit_Unified_Sensor`(DHT 의존), `LiquidCrystal_I2C`, `MFRC522`, (MQTT 코드 볼 때만 `PubSubClient`). `BH1750`, `NTPClient`는 이 USB 코드에서 사용 안 함(교수님 코드는 raw Wire / time.h).
- Servo, Ticker, SoftwareSerial, Wire, SPI, ESP8266WiFi는 **보드 패키지에 내장** → 설치 불필요.
### 5-2. ESP8266 보드 패키지 (방법 A: 캐시 이용)
1. IDE를 끈다.
2. `package_esp8266com_index.json`을 `C:\Users\<사용자>\AppData\Local\Arduino15\`에 복사
3. `esp8266_core_staging\*.zip` 5개를 `C:\Users\<사용자>\AppData\Local\Arduino15\staging\packages\`에 복사 (폴더 없으면 생성)
4. IDE 실행 → 기본 설정의 추가 보드 URL에 위 URL 입력 → 보드 매니저에서 `esp8266` **3.1.2** 설치 → 캐시된 ZIP으로 설치됨(다운로드 생략)
   - IDE가 인덱스 다운로드 실패 경고를 띄워도 로컬 json이 있으면 목록이 보이는 경우가 많음. 안 보이면 방법 B.
### 5-3. 방법 B (가장 확실): 설치된 폴더 통째로 복사
- 집 PC에서 설치된 `C:\Users\<사용자>\AppData\Local\Arduino15\packages\esp8266\` 폴더(약 360MB)를 USB에 복사해 두었다가, 시험장 PC의 같은 위치에 붙여넣고 json도 `Arduino15\`에 복사 → IDE 재시작.
- 이 프로젝트에서는 `C:\Users\USER\Internet\_toolchain\data\packages\esp8266\`에 설치되어 있음(필요 시 여기서 복사).
- ⚠ 이 폴더는 용량이 커서 USB에 기본 포함하지 않았음. 필요하면 직접 복사.

## 6. 이 프로젝트의 컴파일 검증 환경 (참고)
- arduino-cli (Arduino IDE 2 내장) + 전용 설정 `_toolchain/arduino-cli.yaml`
- 코어 esp8266 3.1.2, 라이브러리: DHT sensor library 1.4.7, Adafruit Unified Sensor 1.1.15, LiquidCrystal I2C 1.1.2, MFRC522 1.4.12, PubSubClient 2.8, BH1750 1.3.0, NTPClient 3.2.1
- 강의 기준 버전: DHT sensor library 1.4.6, MFRC522 1.4.11 (코드상 차이 없음, 컴파일 확인은 위 버전으로 함)
- 시험장 IDE 버전/코어 버전이 다르면: 코어 2.x에서는 `analogWriteRange` 기본값이 1023, 3.x는 255 → 이 USB 코드는 `analogWriteRange()`를 명시해서 버전 무관.

## 7. 시험 전날 체크리스트
- [ ] NodeMCU 2개에 A/B 이름표, 각각 업로드 테스트
- [ ] USB-A 데이터 케이블 2개 (데이터 전송 되는지 확인)
- [ ] LoRa 모듈 2개 + 점퍼선, 3.3V 연결 확인
- [ ] 부품통: RGB LED(캐소드 공통), LED, 220Ω/1kΩ, 터치스위치, PIR, DHT22, TMP36, 가변저항, I2C LCD, BH1750, RC522+카드, HC-06, 서보 SG90, 브레드보드
- [ ] USB 폴더 구조 확인, `00_시험장_빠른참조/START_HERE.txt` 출력본(종이) 지참 가능하면 지참
