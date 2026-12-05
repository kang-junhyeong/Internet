/*
 * ==================================================================
 * 코드명   : CH10_01_I2CScanner
 * 분류     : [수업] 교재 실험 10-1 기반 (원문 그대로, 수정 거의 없음)
 * 구현 기능: I2C 주소 1~126을 차례로 호출해 응답한 장치 주소를 시리얼에 출력 (5초마다 반복)
 * 장/주차  : 10장 I2C / 11주(강의 [11주] I2C통신)
 * 출처     : 교재 p.276~278 (실험 10-1, 스케치명 ESP8266_I2C_Sensor_AddressFinding),
 *            original_code/CH10/CH10-01_I2CScanner_book.txt (강의 PDF에는 없음)
 * 준비 부품: NodeMCU 1, BH1750FVI 조도센서 1 (I2C LCD를 같이 꽂아도 됨)
 * 라이브러리: Wire(코어 내장)
 * 핀 연결  : BH1750 VCC-3V, GND-GND, ADD-GND(주소 0x23), SDA-D2(GPIO4), SCL-D1(GPIO5)
 *            I2C LCD 를 같이 연결하면 0x27(또는 0x3F)도 함께 표시됨
 * 시리얼   : 115200 bps
 * 입력 예시: (없음)
 * 예상 출력: I2C 장치 스캔 중 ... /  - 장치 발견 : 0x23 /  ==> 발견 된 I2C 장치 :1
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 스캔 주기
 * 원본 대비: 굽은 따옴표→직선 따옴표(전사 단계에서 처리), 스캔 주기를 상수로 뺌. 로직 동일.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h> //I2C 라이브러리 삽입

// ===== [시험 수정 구간] =====
const unsigned long SCAN_INTERVAL = 5000; // 5초 후 다시 스캔
// ===== [수정 구간 끝] =====

// I2C 시작 및 시리얼 설정
void setup() {
  Wire.begin(); // I2C 객체 시작 (SDA=D2, SCL=D1 기본핀)
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial.println("\nI2C Scanner"); // 문자열 출력
}

// 주소 1~126 을 스캔하여 응답한 장치 출력
void loop() {
  Serial.println("\nI2C 장치 스캔 중 ...");

  int deviceCount = 0; // 슬레이브 디바이스 개수를 저장하는 변수
  for (int address = 1; address < 127; address++) {
    Wire.beginTransmission(address); // 장치와 통신 시작
    if (Wire.endTransmission() == 0) { // 응답 확인 (0 = 성공, ACK 받음)
      Serial.print(" - 장치 발견 : 0x");
      Serial.println(address, HEX); // 장치 주소 출력
      deviceCount++;
    }
    delay(5); // 안정성을 위한 짧은 지연
  }

  if (deviceCount == 0) {
    Serial.println(" I2C 장치 없음\n");
  } else {
    Serial.print(" ==> 발견 된 I2C 장치 :");
    Serial.println(deviceCount);
  }
  delay(SCAN_INTERVAL); // 5초 후 다시 스캔
}
