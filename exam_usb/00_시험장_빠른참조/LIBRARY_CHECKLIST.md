# LIBRARY_CHECKLIST.md — 라이브러리/헤더 확인표

> 시험장 PC에서 **스케치 > 라이브러리 포함** 목록으로 확인. 없으면 `01_개발환경_설정/README.md` §5 (오프라인 ZIP — 반입 허용 시에만)

| #include | 라이브러리 이름 (라이브러리 매니저 검색어) | 설치 필요? | 쓰는 장 | 컴파일 검증 버전 | 강의 표기 버전 |
|---|---|---|---|---|---|
| `<ESP8266WiFi.h>` | ESP8266 코어 내장 | 코어만 | 2·3장, MQTT | core 3.1.2 | – |
| `<SoftwareSerial.h>` | 코어 내장 (EspSoftwareSerial) | 코어만 | 12·13·**14(LoRa)** | core 3.1.2 | – |
| `<Ticker.h>` | 코어 내장 | 코어만 | 9·15장 | core 3.1.2 | – |
| `<Servo.h>` | 코어 내장 | 코어만 | 7장 | core 3.1.2 | – |
| `<Wire.h>` | 코어 내장 | 코어만 | 10장 (I2C) | core 3.1.2 | – |
| `<SPI.h>` | 코어 내장 | 코어만 | 11장 (RC522) | core 3.1.2 | – |
| `<time.h>` | 코어 내장 | 코어만 | 11장 과제 NTP (인터넷 필요) | – | – |
| `<DHT.h>` | **DHT sensor library** (Adafruit) | 설치 | 6·14·15장 | 1.4.7 | 1.4.6 |
| `<Adafruit_Sensor.h>` | **Adafruit Unified Sensor** | 설치 (DHT 의존) | DHT 사용 시 자동 필요 | 1.1.15 | – |
| `<LiquidCrystal_I2C.h>` | **LiquidCrystal I2C** (Frank de Brabander) | 설치 | 10장, LCD 결합 | 1.1.2 | – |
| `<MFRC522.h>` | **MFRC522** (GithubCommunity) | 설치 | 11장 | 1.4.12 | 1.4.11 |
| `<PubSubClient.h>` | **PubSubClient** (Nick O'Leary) | 설치 | 3~13장 MQTT (시험장 실행 불가) | 2.8 | – |
| `<BH1750.h>` | BH1750 (Christopher Laws) | 선택 | **이 USB 코드는 사용 안 함** (교수님 방식 raw Wire 0x23) | 1.3.0 | – |
| `<NTPClient.h>` | NTPClient | 선택 | 사용 안 함 | 3.2.1 | – |

## 빠른 판단
- LoRa만 쓰는 문제: **추가 라이브러리 없음** (SoftwareSerial은 코어 내장) ✅
- LoRa + DHT22: DHT sensor library + Adafruit Unified Sensor
- LoRa + LCD: LiquidCrystal I2C
- NFC: MFRC522
- 컴파일 오류 `DHT.h: No such file or directory` → 라이브러리 미설치. `fatal error: Adafruit_Sensor.h` → Unified Sensor 미설치.
- LiquidCrystal I2C의 "may be incompatible with your current board (esp8266)" 경고는 **무시 가능** (컴파일 성공 확인).
- 같은 이름 라이브러리가 여러 개(예: "Multiple libraries were found for Servo.h")면 컴파일 로그의 "Used:" 경로가 esp8266 코어 쪽인지 확인. 코어 쪽이면 정상.
