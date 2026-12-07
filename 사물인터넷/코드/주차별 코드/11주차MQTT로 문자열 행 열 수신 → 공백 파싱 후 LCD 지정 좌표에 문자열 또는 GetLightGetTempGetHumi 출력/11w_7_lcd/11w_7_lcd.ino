#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

#define lcdAddress 0x27 // lcd 주소 값
#define lcdColumns 16 // 열의 수
#define lcdRows 2 // 행의 수

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows); // 인스턴스 생성
String InitMessage = "Welcome I2C LCD"; // 초기메시지
int col, row; // 시리얼 모니터로 입력받은 열, 행 값을 저장하는 변수
String message; // 시리얼 모니터로 입력받은 문자열을 저장하는 변수
boolean analysisDone = false; // 분석완료 플래그

void setup() {
  lcd.init(); // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcd.print(InitMessage); // 초기메시지 문자열 출력
  Serial.begin(115200); // 시리얼 개방 및 통신속도 설정
}

void loop() {
  if (Serial.available()) { // 수신 버퍼에 수신 데이터가 있는지 확인
    String stringPayload = Serial.readStringUntil('\n'); // 수신 버퍼에서 '\n' 문자전까지 읽어 변수에 저장
    Serial.println(" 수신 문자열 :" + stringPayload); // 수신 문자열 출력

    int fstBlank = stringPayload.indexOf(' '); // 첫 번째 공백 위치
    int sndBlank = stringPayload.indexOf(' ', fstBlank + 1); // 두 번째 공백 위치

    col = (stringPayload.substring(0, fstBlank)).toInt(); // 열값
    row = (stringPayload.substring(fstBlank + 1, sndBlank)).toInt(); // 행값
    message = stringPayload.substring(sndBlank + 1); // 문자열
    analysisDone = true;
  }

  if (analysisDone) {
    lcd.clear(); // LCD를 지우고 커서를 홈 위치 이동
    lcd.setCursor(col, row); // 커서 이동
    lcd.print(message); // 메시지 출력
    analysisDone = false;
  }
}