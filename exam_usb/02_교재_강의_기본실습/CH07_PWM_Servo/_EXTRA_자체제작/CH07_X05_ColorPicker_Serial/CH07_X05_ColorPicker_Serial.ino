/*
 * ==================================================================
 * 코드명   : CH07_X05_ColorPicker_Serial
 * 분류     : [자체] 과제 8주(2) Color Picker RGB LED 제어의 MQTT 없는 시리얼 버전
 * 구현 기능: Color Picker 전송 포맷 "rgba(rrr, ggg, bbb, 1)" 문자열을 시리얼로 받아 파싱 → RGB LED PWM 출력
 *            - 공백 위치/개수에 상관없이 동작: "rgba(255, 0, 0, 1)", "rgba(255,0,0,1)", "rgba( 255 , 0 , 0 , 1 )"
 *            - "rgb(255, 0, 0)", 괄호 없는 "255, 0, 0", "#FF0000" 도 허용
 *            - 숫자 아님/개수 부족 → 오류 메시지, 범위 밖(>255) → 0~255 로 제한
 *            - 알파(4번째 값)는 기본 무시 (APPLY_ALPHA=true 이면 밝기 배율로 적용)
 * 장/주차  : 7장 아날로그 출력(PWM) / 과제 8주(2) (task/8.png)
 * 출처     : 자체 제작 (과제 문제만 있고 파싱 코드는 강의·교재에 없음.
 *            핀·analogWriteRange(255) 는 [7주차 추가] RGB 랜덤 자료(CH07_06) 기준)
 * 준비 부품: NodeMCU 1, 캐소드 공통형 RGB LED 1, 220옴 저항 3
 * 라이브러리: 없음
 * 핀 연결  : R-220옴-D1(GPIO5), G-220옴-D2(GPIO4), B-220옴-D3(GPIO0), COM-GND
 *            (애노드 공통형이면 COM-3V, COMMON_ANODE=true)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: rgba(255, 0, 0, 1)   /   rgba(0, 128, 255, 1)   /   rgb(255,255,0)   /   #00FF00
 * 예상 출력: 수신: rgba(255, 0, 0, 1)
 *            파싱 : R=255 G=0 B=0 A=1.00
 *            RGB : 255 0 0
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, COMMON_ANODE, APPLY_ALPHA
 *            LoRa/BT/MQTT 로 바꿀 때: 받은 문자열을 parseRGBA() 에 넘기고 true 면 RGBLED_Write() 호출
 * 원본 대비: 해당 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = D1;            // 빨강 (GPIO5)
const int gLedPin = D2;            // 초록 (GPIO4)
const int bLedPin = D3;            // 파랑 (GPIO0)
const bool COMMON_ANODE = false;   // 애노드 공통형이면 true (값 반전)
const bool APPLY_ALPHA = false;    // true: 알파(0~1)를 밝기 배율로 적용
// ===== [수정 구간 끝] =====

int rValue = 0, gValue = 0, bValue = 0; // 파싱 결과 (0~255)
float aValue = 1.0;                     // 파싱 결과 알파 (없으면 1)

// PWM 범위·핀 초기화
void setup() {
  Serial.begin(115200);
  Serial.println();
  analogWriteRange(255); // 8비트 0~255 (Color Picker 값 범위와 같게)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Write(0, 0, 0);
  Serial.println("Color Picker 포맷 입력: rgba(255, 0, 0, 1)");
}

// 시리얼 한 줄 수신 → 파싱 → 출력
void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim(); // \r, 앞뒤 공백 제거
    if (rcvString.length() == 0) return;

    Serial.println("수신: " + rcvString);
    if (parseRGBA(rcvString)) {
      int r = rValue, g = gValue, b = bValue;
      if (APPLY_ALPHA) { // 알파를 밝기로
        r = (int)(r * aValue);
        g = (int)(g * aValue);
        b = (int)(b * aValue);
      }
      Serial.println("파싱 : R=" + String(rValue) + " G=" + String(gValue) + " B=" + String(bValue) + " A=" + String(aValue, 2));
      RGBLED_Write(r, g, b);
    } else {
      Serial.println("형식 오류 → 예: rgba(255, 0, 0, 1)");
    }
  }
}

// "rgba(r, g, b, a)" / "rgb(r,g,b)" / "r,g,b" / "#RRGGBB" 파싱 → rValue,gValue,bValue,aValue (성공 true)
bool parseRGBA(String s) {
  s.trim();
  aValue = 1.0;

  // 1) #RRGGBB (16진수) 형식
  if (s.startsWith("#") && s.length() == 7) {
    for (int i = 1; i < 7; i++) {
      if (!isHexadecimalDigit(s.charAt(i))) return false;
    }
    rValue = (int)strtol(s.substring(1, 3).c_str(), NULL, 16);
    gValue = (int)strtol(s.substring(3, 5).c_str(), NULL, 16);
    bValue = (int)strtol(s.substring(5, 7).c_str(), NULL, 16);
    return true;
  }

  // 2) 괄호 안쪽만 꺼내기: "rgba(" 이후 ~ ")" 이전
  int open = s.indexOf('(');
  int close = s.lastIndexOf(')');
  String inner = s;
  if (open >= 0) {
    if (close < 0 || close < open) close = s.length(); // 닫는 괄호 빠져도 허용
    inner = s.substring(open + 1, close);
  }

  // 3) 쉼표로 나누기 (최소 3개 값)
  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;
  int c3 = inner.indexOf(',', c2 + 1); // 4번째(알파) 구분 쉼표, 없으면 -1

  String rs = inner.substring(0, c1);
  String gs = inner.substring(c1 + 1, c2);
  String bs = (c3 < 0) ? inner.substring(c2 + 1) : inner.substring(c2 + 1, c3);
  rs.trim(); gs.trim(); bs.trim(); // "ggg", "bbb" 앞 공백 제거

  if (!isNumber(rs) || !isNumber(gs) || !isNumber(bs)) return false;

  rValue = constrain(rs.toInt(), 0, 255);
  gValue = constrain(gs.toInt(), 0, 255);
  bValue = constrain(bs.toInt(), 0, 255);

  if (c3 >= 0) { // 알파 값 (예: 1, 0.5)
    String as = inner.substring(c3 + 1);
    as.trim();
    if (as.length() > 0) aValue = constrain(as.toFloat(), 0.0, 1.0);
  }
  return true;
}

// 문자열이 0~9 숫자로만 이루어졌는지 확인
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// 값 제한(0~255) 후 RGB LED 에 PWM 출력
void RGBLED_Write(int r, int g, int b) {
  r = constrain(r, 0, 255);
  g = constrain(g, 0, 255);
  b = constrain(b, 0, 255);
  Serial.println("RGB : " + String(r) + " " + String(g) + " " + String(b));
  if (COMMON_ANODE) { // 애노드 공통형은 값 반전
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}
