// ============================================================
// CH06 / 패턴 D — 조도 센서에서 lux 읽기
// [키워드] BH1750, 조도, I2C
// [동작] 측정 명령 → 2바이트 수신 → lux 계산
// [배선] SCL D1 SDA D2 VCC 3.3V GND, ADDR에 따라 주소
// [물리적 배선 — BH1750 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC  → 3.3V
//   GND  → GND
//   SCL  → D1(GPIO5)
//   SDA  → D2(GPIO4)
//   ADDR → GND (I2C 주소 0x23) / VCC이면 0x5C
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 약 1초마다 자동 측정)
// 결과: 시리얼에 "조도: XX.X lx" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Wire.h>
// GLOBAL: BH1750_ADDR
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Wire.begin(); Power On 명령
// LOOP: 측정 명령 → 2바이트 수신 → lux 계산
// [수정] 주소/주기 변경. 2바이트 확보 확인 후 계산; LCD는 CH10 C.
// [시험 조건 변경 → 수정 위치]
// I2C 주소 변경      → #define BH1750_ADDR (0x23 또는 0x5C)
// 측정 주기 변경     → delay(820) 수정 (delay(180)은 측정 대기로 변경 불가)
// [주의] Wire.begin() 기본값: SCL=D1(GPIO5), SDA=D2(GPIO4)
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Wire.h>

// ===== [시험 수정 구간] =====
// ===== [2. GLOBAL] =====
#define BH1750_ADDR 0x23  // [수정] ADDR 핀 GND 시 0x23, VCC 시 0x5C
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Wire.begin(); // [공통] SDA=D2(GPIO4), SCL=D1(GPIO5) 기본값
  Serial.println("BH1750 조도 센서 시작");

  // 전원 ON 명령
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x01); // Power On
  Wire.endTransmission();
}


// ===== [5. LOOP] =====
void loop() {
  // Continuously H-Resolution Mode 명령 전송
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10); // 1 lx 분해능, 연속 측정 모드
  Wire.endTransmission();
  delay(180); // 측정 완료 대기 (최대 180ms, 변경 불가)

  // 2바이트 읽기
  Wire.requestFrom(BH1750_ADDR, 2);
  if (Wire.available() == 2) {
    int   hi  = Wire.read();
    int   lo  = Wire.read();
    // [예시] hi=0x0C, lo=0x1C → (12*256+28)/1.2 = 2580 lx
    float lux = (hi * 256 + lo) / 1.2;
    Serial.print("조도: ");
    Serial.print(lux, 1);
    Serial.println(" lx");
  } else {
    Serial.println("BH1750 읽기 실패");
  }

  delay(820); // [수정] 총 약 1초 주기 (180+820=1000ms)
}
