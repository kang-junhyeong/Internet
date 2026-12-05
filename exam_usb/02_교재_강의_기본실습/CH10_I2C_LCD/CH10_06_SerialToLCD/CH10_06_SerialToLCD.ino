/*
 * ==================================================================
 * 코드명   : CH10_06_SerialToLCD
 * 분류     : [수업] 교재 실험 10-6(첫 번째) 기반 (최소 수정)
 * 구현 기능: 시리얼 입력 "열 행 문자열" 을 분리해 LCD 의 (열, 행) 위치에 문자열 표시
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 교재 p.287~288 (실험 10-6 첫 번째, 강의 없음), original_code/CH10/CH10-06_SerialToLCD_book.txt
 * 준비 부품: NodeMCU 1, I2C 16x2 문자 LCD 1
 * 라이브러리: LiquidCrystal I2C (Frank de Brabander)
 * 핀 연결  : LCD GND-GND, VCC-3V, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 3 1 Hello      (열 0~15, 행 0~1 — 0부터 셈!)
 * 예상 출력: 시리얼 " 수신 문자열 :3 1 Hello" / LCD 2행 4번째 칸부터 Hello
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소
 *            ※ 과제 12주 형식(문자열 행(1~2) 열(1~16))은 _EXTRA_자체제작/CH10_X04 사용
 * 원본 대비: StringPayload.trim() 한 줄 추가("Both NL & CR" 설정 시 '\r' 이 LCD 에 이상 문자로 찍히는 것 방지).
 *            그 외 원문 그대로 (lcd.clear() 로 전체 지운 뒤 표시).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <LiquidCrystal_I2C.h> //LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define lcdAddress 0x27 // lcd 주소 값 (안 되면 0x3F)
#define lcdColumns 16   // 열의 수
#define lcdRows 2       // 행의 수
String InitMessage = "Welcome I2C LCD"; // 초기메시지
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows); // 인스턴스 생성
int col, row;   // 시리얼 모니터로 입력받은 열, 행 값을 저장하는 변수
String message; // 시리얼 모니터로 입력받은 문자열을 저장하는 변수
boolean analysisDone = false; // 분석완료 플래그

// LCD 와 시리얼 초기화
void setup() {
  lcd.init();      // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcd.print(InitMessage); //초기메시지 문자열 출력
  Serial.begin(115200);
}

// 시리얼 수신 → 분석 → LCD 표시
void loop() {
  if (Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    String StringPayload = Serial.readStringUntil('\n'); // 수신 버퍼에서 '\n' 문자까지
                                     //문자열을 읽어 '\n' 문자전 까지 문자열 변수에 저장
    StringPayload.trim(); // [추가] 앞뒤 공백·'\r' 제거
    Serial.println(" 수신 문자열 :" + StringPayload); // 수신 문자열 출력
    int fstBlank = StringPayload.indexOf(' '); // 첫 번째 공백 위치
    int sndBlank = StringPayload.indexOf(' ', fstBlank + 1); // 두 번째 공백 위치
    col = (StringPayload.substring(0, fstBlank)).toInt(); // 열값
    row = (StringPayload.substring(fstBlank + 1, sndBlank)).toInt(); // 행값
    message = StringPayload.substring(sndBlank + 1); // 문자열
    analysisDone = true;
  }

  if (analysisDone) {
    lcd.clear(); // LCD를 지우고 커서를 홈 위치 이동
    lcd.setCursor(col, row); // 커서 이동
    lcd.print(message); // 메시지 출력
    analysisDone = false;
  }
}
