// ============================================================
// [파일명] CH14_LoRa_N_B.ino
// [역할] 엔드노드: 계산식 수신 → 계산 → LCD 출력
// [키워드] LoRa, 계산기, LCD, 사칙연산, 수식 표시, 엔드노드
// [동작] LoRa 수신 → calculate → LCD 행1 계산식 / 행2 결과
// [용도 구분]
//   계산 결과를 게이트웨이 시리얼 출력 → F + G 사용
//   계산 결과를 엔드노드 LCD 표시 → N_A + N_B 사용  ← 이 패턴
//   양쪽 출력 → N_A + N_B (ENABLE_REPLY=1)
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// [배선 — I2C LCD 16×2 (주소 0x27 또는 0x3F)]
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [실행 예시]
//   게이트웨이 시리얼 입력: 12+34
//   LCD 행1: 12+34
//   LCD 행2: = 46
//   기타: 12-34 / 3*5 / 7/2 / -3*-2 / 8/0 (0으로 나누기)
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// LCD 주소 변경       → LCD_ADDRESS (파일 상단)
// 회신 여부 변경      → ENABLE_REPLY (1=회신, 0=안 함)
// LCD 출력 변경       → showResult() 내 lcd.setCursor() 및 lcd.print()
// [검증 상태] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // [수정] 엔드노드 주소
#define PEER_ADDRESS 116    // [수정] 게이트웨이 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define LCD_ADDRESS  0x27   // [수정] LCD 주소: 0x27 또는 0x3F
#define ENABLE_REPLY 0      // [수정] 계산 결과를 게이트웨이에도 회신 → 1
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

String calcError = "";
String calcText  = "";


// ===== [3. FUNCTION — LoRa 공통, 수정 불필요] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

// [공통] LoRa 초기 설정 — AT 명령 순서 고정, 수정 금지
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// [공통] 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// [공통] +RCV 수신 → payload 반환
// [예시] "+RCV=116,5,12+34,-45,8" → "12+34"
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// ----- 계산기 함수 (G 패턴에서 가져온 함수군) -----
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

bool isNumber(String s) {
  if (s.length()==0) return false;
  int start=0;
  if (s.charAt(0)=='+' || s.charAt(0)=='-') start=1;
  int digits=0, dots=0;
  for (int i=start; i<(int)s.length(); i++) {
    char c=s.charAt(i);
    if (c>='0'&&c<='9') digits++;
    else if (c=='.') dots++;
    else return false;
  }
  return digits>0 && dots<=1;
}

// [주의] 첫 문자가 '-'이면 음수 부호 → i=1 에서 연산자 탐색 시작
int findOperator(String e) {
  for (int i=1; i<(int)e.length(); i++) {
    char c=e.charAt(i);
    char p=e.charAt(i-1);
    if (isOp(c) && (p>='0'&&p<='9'||p=='.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError=""; calcText="";
  expr.trim();
  expr.replace(" ","");
  int opPos = findOperator(expr);
  if (opPos<0) { calcError="FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos+1);
  if (!isNumber(left)||!isNumber(right)) { calcError="FORMAT"; return ""; }
  double a=left.toDouble(), b=right.toDouble(), r=0;
  if      (op=='+') r=a+b;
  else if (op=='-') r=a-b;
  else if (op=='*') r=a*b;
  else if (op=='/') {
    if (b==0) { calcError="DIV0"; return ""; }
    r=a/b;
  }
  bool asInt = (left.indexOf('.')<0) && (right.indexOf('.')<0);
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);
  calcText = left+String(op)+right;
  return res;
}
// ----- 계산기 함수 끝 -----

void showResult(String expr, String result) {
  lcd.clear();             // LCD 화면 전체 지우기
  // ===== [시험 수정 구간: LCD 출력 형식] =====
  lcd.setCursor(0, 0);    // [수정] 행(0~1), 열(0~15). 행0=첫째 줄.
  lcd.print(expr.substring(0, 16));     // 16자 초과 방지
  lcd.setCursor(0, 1);    // [수정] 행1=둘째 줄.
  if (calcError == "") {
    lcd.print("= " + result.substring(0, 14));  // [수정] "= 46" 형식
  } else {
    lcd.print("ERR:" + calcError);              // [수정] "ERR:DIV0" / "ERR:FORMAT"
  }
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.print("N_B Ready");   // 초기 메시지 (삭제해도 무방)
  loraSetup();
  Serial.println("계산 노드 B (LCD 출력). 상대: N_A (주소 " + String(PEER_ADDRESS) + ")");
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive(); // 수신 메시지 ("" 이면 없음)
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String result = calculate(rx);
    showResult(rx, result);

    if (calcError == "") {
      Serial.println("계산: " + calcText + " = " + result);
    } else {
      Serial.println("오류: " + calcError + " (" + rx + ")");
    }

    // ===== [시험 수정 구간: 회신 여부] =====
    #if ENABLE_REPLY
      String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
      loraSend(PEER_ADDRESS, reply);
    #endif
    // ===== [수정 구간 끝] =====
  }
}

/*
==============================================================
시험 변형 문제 대응 매뉴얼  (CH14_LoRa_N_B — 엔드노드 LCD 계산기)
==============================================================
이 블록은 주석이므로 기존 스케치 컴파일에 영향 없음.
시험에서 조건이 추가되면 해당 항목의 코드를 복사해 기존 코드에 적용.
N_A 쪽 송신 처리는 CH14_LoRa_N_A.ino 하단 매뉴얼 참조.
==============================================================

──────────────────────────────────────────────────────────────
[변형 01] LCD 출력 문구·행·열 변경
  ► showResult() 내 setCursor() 및 print() 수정
  ► setCursor(col, row) → col=0~15, row=0(첫줄)~1(둘째줄)
  ──────────────────────────────────────────────────────────
  // showResult() 대체 예시 — "식:" 접두어, 행0 계산식, 행1 결과
  void showResult(String expr, String result) {
    lcd.clear();
    // ===== [시험 수정 구간: LCD 출력 형식] =====
    lcd.setCursor(0, 0);                          // [수정] 열0, 행0 (첫줄)
    lcd.print("식:" + expr.substring(0, 14));     // [수정] "식:" 접두어 + 수식
    lcd.setCursor(0, 1);                          // [수정] 열0, 행1 (둘째줄)
    if (calcError == "") {
      lcd.print("답:" + result.substring(0, 14)); // [수정] "답:" 접두어 + 결과
    } else {
      lcd.print("ERR:" + calcError);              // 오류 그대로 유지
    }
    // ===== [수정 구간 끝] =====
  }
  // 열 오프셋 예: lcd.setCursor(2, 0) → 3번째 칸부터 출력

──────────────────────────────────────────────────────────────
[변형 02] 계산 결과 소수점 자릿수 변경
  ► calculate() 함수 내 String res = ... 한 줄만 수정
  ──────────────────────────────────────────────────────────
  // 원본 (소수점 2자리):
  // String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);

  // 소수점 1자리:
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,1);

  // 소수점 3자리:
  // String res = (asInt && r==floor(r)) ? String((long)r) : String(r,3);

  // 항상 소수점 2자리 (정수도 소수점 표시):
  // String res = String(r, 2);

  // 정수만 (소수점 버림):
  // String res = String((long)r);

──────────────────────────────────────────────────────────────
[변형 03] 계산 결과·오류 메시지를 게이트웨이로 회신
  ► 방법1: 파일 상단 #define ENABLE_REPLY 1 로만 변경 (기존 코드 활성화)
  ► 방법2: loop() 내 직접 loraSend() 추가
  ──────────────────────────────────────────────────────────
  // 방법1: 상단에서 #define ENABLE_REPLY 1 로 변경
  // 회신 형식(원본 코드): "RES=46"  또는  "ERR=DIV0"

  // 방법2: showResult() 호출 직후 아래 삽입
  if (calcError == "") {
    loraSend(PEER_ADDRESS, "RES=" + result);    // [수정] 회신 형식
  } else {
    loraSend(PEER_ADDRESS, "ERR=" + calcError); // [수정] 오류 회신
  }
  // N_A에서 loraReceive() 주석 해제 필요 (N_A 매뉴얼 변형 03 참조)

──────────────────────────────────────────────────────────────
[변형 04] "@CALC#수식!" / "CALC:수식" 등 전송 프레임 파싱
  ► loraReceive() 반환값을 직접 calculate()에 넣지 말고 파싱 후 전달
  ──────────────────────────────────────────────────────────
  // ===== [함수 추가 — setup() 위에] =====
  // "@CALC#12+34!" → "12+34"
  String parseFrame(String raw) {
    int s = raw.indexOf('#');
    int e = raw.indexOf('!');
    if (s < 0 || e < 0 || e <= s) return "";
    return raw.substring(s + 1, e);
  }

  // ===== [loop() 내 rx 처리 블록 교체] =====
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String expr = parseFrame(rx);    // [수정] 프레임 파싱
    if (expr.length() == 0) return;  // 파싱 실패 시 무시
    String result = calculate(expr);
    showResult(expr, result);
    if (calcError == "") {
      Serial.println("계산: " + calcText + " = " + result);
    } else {
      Serial.println("오류: " + calcError + " (" + expr + ")");
    }
  }
  // "CALC:수식" 형식이면:
  // String expr = rx.startsWith("CALC:") ? rx.substring(5) : rx;

──────────────────────────────────────────────────────────────
[변형 05] 나머지 연산자(%) 추가 — isOp()·calculate() 두 곳 수정
  ──────────────────────────────────────────────────────────
  // isOp() 수정 (원본에 '%' 추가):
  bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/' || c=='%'; }

  // calculate() 내 else if (op=='/') 블록 아래에 삽입:
  else if (op=='%') {
    if (b==0) { calcError="DIV0"; return ""; }
    r = (double)((long)a % (long)b);  // 정수 나머지 연산
  }
  // 주의: % 는 정수 피연산자에서만 의미 있음 (소수점 입력 시 (long) 캐스트)
  // asInt 조건에 의해 String((long)r) 로 출력됨

──────────────────────────────────────────────────────────────
[변형 06] 계산 결과에 따라 RGB LED 색상 제어
  ► 음수=빨강, 0=초록, 양수=파랑, 오류=모두 OFF
  ► 배선: R=D7(GPIO13), G=D8(GPIO15), B=D0(GPIO16) — 공통음극
  ► 주의: D0(GPIO16)은 PWM 불가 (디지털 ON/OFF만)
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가] =====
  #define R_PIN 13   // D7
  #define G_PIN 15   // D8
  #define B_PIN 16   // D0  ※ PWM 불가

  // ===== [setup() 추가] =====
  pinMode(R_PIN, OUTPUT);  digitalWrite(R_PIN, LOW);
  pinMode(G_PIN, OUTPUT);  digitalWrite(G_PIN, LOW);
  pinMode(B_PIN, OUTPUT);  digitalWrite(B_PIN, LOW);

  // ===== [함수 추가 — setup() 위에] =====
  void setRGB(bool r, bool g, bool b) {
    digitalWrite(R_PIN, r ? HIGH : LOW);
    digitalWrite(G_PIN, g ? HIGH : LOW);
    digitalWrite(B_PIN, b ? HIGH : LOW);
  }

  // ===== [loop() 내 showResult() 호출 직후에 삽입] =====
  if (calcError != "") {
    setRGB(false, false, false);            // 오류: 모두 OFF
  } else {
    double val = result.toDouble();
    if      (val < 0)  setRGB(true,  false, false); // 음수: 빨강
    else if (val == 0) setRGB(false, true,  false); // 0: 초록
    else               setRGB(false, false, true);  // 양수: 파랑
  }

──────────────────────────────────────────────────────────────
[변형 07] "Get TEMP" / "Get HUMI" 명령으로 DHT22 측정 → LCD 출력
  ► 배선: DHT22 DATA → D4(GPIO2) + 10kΩ 풀업(VCC↔DATA)
  ► 필요 라이브러리: DHT sensor library (Adafruit)
  ──────────────────────────────────────────────────────────
  // ===== [include 추가] =====
  #include <DHT.h>

  // ===== [전역 변수 추가] =====
  #define DHTPIN  2        // D4(GPIO2)
  #define DHTTYPE DHT22
  DHT dht(DHTPIN, DHTTYPE);

  // ===== [setup() 추가] =====
  dht.begin();

  // ===== [loop() 내 rx.length() > 0 블록 맨 앞에 삽입] =====
  if (rx == "Get TEMP") {
    float t = dht.readTemperature();
    lcd.clear();
    if (isnan(t)) { lcd.print("DHT Error"); }
    else {
      lcd.setCursor(0, 0);  lcd.print("Temp:");
      lcd.setCursor(0, 1);  lcd.print(String(t, 1) + " C");
    }
    return;  // 계산 처리 건너뜀
  }
  if (rx == "Get HUMI") {
    float h = dht.readHumidity();
    lcd.clear();
    if (isnan(h)) { lcd.print("DHT Error"); }
    else {
      lcd.setCursor(0, 0);  lcd.print("Humi:");
      lcd.setCursor(0, 1);  lcd.print(String(h, 1) + " %");
    }
    return;
  }
  // 명령 비교는 대소문자 구분: "Get TEMP" != "get temp"
  // 대소문자 무시: rx.equalsIgnoreCase("Get TEMP")

──────────────────────────────────────────────────────────────
[변형 08] "reset" 명령 수신 시 LCD·RGB·카운터 초기화
  ► loop() 내 rx 처리 블록 맨 앞에 삽입 (계산 처리 전에 체크)
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가 (카운터 있을 경우)] =====
  int calcCount = 0;   // 계산 횟수 (필요 시)

  // ===== [loop() 내 if (rx.length() > 0) 블록 맨 앞에 삽입] =====
  if (rx == "reset" || rx == "RESET") {
    calcCount = 0;
    calcError = "";  calcText = "";
    lcd.clear();
    lcd.setCursor(0, 0);  lcd.print("RESET OK");
    // RGB 초기화 (변형 06 사용 시): setRGB(false, false, false);
    // 초기화 완료를 게이트웨이에 알림:
    // loraSend(PEER_ADDRESS, "reset_ok");
    return;  // 이후 계산 처리 건너뜀
  }
  // 과제 14주(1) 조건: "reset" 수신 → LCD 0 출력, LED OFF, 카운트 0

──────────────────────────────────────────────────────────────
[변형 09] 계산 결과 임계값에 따른 단색 LED 제어
  ► 배선: 양극→220Ω→D5(GPIO14), 음극→GND
  ► 주의: D5=LoRa TxPin — 충돌! D3(GPIO0)으로 이동 권장 (부팅 HIGH 필요)
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가] =====
  #define LED_PIN   14         // D5(GPIO14) ← LoRa TxPin과 충돌주의
  // #define LED_PIN  0        // D3(GPIO0) 으로 이동 시 (부팅 HIGH 주의)
  #define THRESHOLD 50.0       // [수정] 임계값

  // ===== [setup() 추가] =====
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // ===== [loop() 내 showResult() 호출 직후에 삽입] =====
  if (calcError == "") {
    double val = result.toDouble();
    digitalWrite(LED_PIN, (val > THRESHOLD) ? HIGH : LOW);
    // 절대값 비교:  if (abs(val) > THRESHOLD) ...
    // 범위 비교:    if (val >= 0 && val <= 100) ...
  }

──────────────────────────────────────────────────────────────
[변형 10] millis() 주기 처리 — N초마다 LCD 갱신 등 타이밍 작업
  ► N_A에서 주기 전송 (N_A 매뉴얼 변형 10 참조), N_B 수신 처리는 동일
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가] =====
  unsigned long lastUpdate    = 0;
  #define UPDATE_INTERVAL 2000  // [수정] 주기 ms (2000 = 2초)

  // ===== [loop() 내 loraReceive() 호출 블록과 별도로 추가] =====
  if (millis() - lastUpdate >= UPDATE_INTERVAL) {
    lastUpdate = millis();
    // 주기 작업 예: 경과 시간 LCD 우상단 표시
    // lcd.setCursor(13, 0);
    // lcd.print(millis() / 1000);
  }

──────────────────────────────────────────────────────────────
[변형 11] LoRa 주소 / 네트워크 ID / LCD 주소 변경
  ──────────────────────────────────────────────────────────
  // ===== [시험 수정 구간] =====
  #define MY_ADDRESS   115   // [수정] 이 보드(엔드노드) 주소 (1~65535)
  #define PEER_ADDRESS 116   // [수정] 상대(게이트웨이) 주소
  #define NETWORK_ID   6     // [수정] 두 보드 동일 (분반별 6·7·8)
  #define LCD_ADDRESS  0x27  // [수정] LCD I2C 주소: 0x27 또는 0x3F
  #define ENABLE_REPLY 0     // [수정] 1=회신, 0=안 함
  // ===== [수정 구간 끝] =====
  // 과제 14주(1) 예시: 엔드노드=1183, 게이트웨이=1184
  // LCD 주소 모를 때: I2C 스캐너 스케치로 확인 (0x27·0x3F 중 하나)

──────────────────────────────────────────────────────────────
[변형 12] 계산 결과로 PWM 밝기 / 서보 각도 제어
  ► LED PWM: D7(GPIO13) — analogWrite(pin, 0~255) [코어 3.x 기준]
  ► 서보: D7(GPIO13) — Servo.attach(13, 500, 2400)
  ► 주의: D7=RGB R 핀과 충돌; D0(GPIO16)은 PWM 불가
  ──────────────────────────────────────────────────────────
  // ===== [PWM 밝기 제어] =====
  // ===== [전역 변수 추가] =====
  #define PWM_PIN 13   // D7(GPIO13)
  // ===== [setup() 추가] =====
  pinMode(PWM_PIN, OUTPUT);
  // ===== [loop() 내 showResult() 직후 삽입] =====
  if (calcError == "") {
    // 코어 3.x: 범위 0~255
    int brightness = constrain((int)result.toDouble(), 0, 255);
    analogWrite(PWM_PIN, brightness);
    // 코어 2.x (범위 0~1023):
    // int brightness = constrain((int)result.toDouble(), 0, 1023);
    // analogWrite(PWM_PIN, brightness);
  }

  // ===== [서보 각도 제어 (PWM 대신 사용)] =====
  // #include <Servo.h>
  // Servo myServo;
  // setup(): myServo.attach(13, 500, 2400);  // D7(GPIO13)
  // loop() 내:
  // if (calcError == "") {
  //   int angle = constrain((int)result.toDouble(), 0, 180);
  //   myServo.write(angle);
  //   delay(500);  // 서보 이동 대기
  // }

──────────────────────────────────────────────────────────────
[변형 13] 터치센서 입력 → LoRa 메시지 처리 (엔드노드 측)
  ► 엔드노드에서 터치 카운트를 게이트웨이로 송신하는 경우
  ► 배선: 터치 모듈 OUT → D4(GPIO2)
  ──────────────────────────────────────────────────────────
  // ===== [전역 변수 추가] =====
  #define TOUCH_PIN 2    // D4(GPIO2) — 터치=HIGH, 비터치=LOW
  bool lastTouch  = false;
  int  touchCount = 0;

  // ===== [setup() 추가] =====
  // pinMode(TOUCH_PIN, INPUT);  // 모듈형은 내부 풀업 내장

  // ===== [loop() 말미에 추가 — loraReceive() 블록과 독립] =====
  bool nowTouch = digitalRead(TOUCH_PIN);
  if (nowTouch && !lastTouch) {        // 상승 에지: 터치 시작 순간
    touchCount++;
    loraSend(PEER_ADDRESS, "CNT=" + String(touchCount));
  }
  lastTouch = nowTouch;
  // "reset" 수신 시 카운터 초기화는 변형 08 참조
  // 과제 14주(1): 엔드노드가 카운트 수신, "reset" 보내면 초기화

──────────────────────────────────────────────────────────────
[변형 14] 쉼표 구분 여러 데이터 파싱 — indexOf/substring 활용
  ► N_A가 "12+34,5*6,7-2" 형식으로 보낸 경우
  ──────────────────────────────────────────────────────────
  // ===== [loop() 내 rx 처리 블록 교체] =====
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    if (rx.indexOf(',') < 0) {
      // 쉼표 없음 → 단일 계산식 (기본 처리)
      String result = calculate(rx);
      showResult(rx, result);
      if (calcError == "") {
        Serial.println("계산: " + calcText + " = " + result);
      } else {
        Serial.println("오류: " + calcError + " (" + rx + ")");
      }
    } else {
      // 쉼표 있음 → 첫 번째 항목만 계산하여 LCD 표시
      int comma = rx.indexOf(',');
      String first = rx.substring(0, comma);
      String rest  = rx.substring(comma + 1);
      String result = calculate(first);
      showResult(first, result);
      Serial.println("나머지: " + rest);
      // 모든 항목 순서대로 처리:
      // String token = rx;
      // while (token.length() > 0) {
      //   int c    = token.indexOf(',');
      //   String item = (c < 0) ? token : token.substring(0, c);
      //   String res  = calculate(item);
      //   Serial.println(item + " = " + (calcError=="" ? res : "ERR:"+calcError));
      //   if (c < 0) break;
      //   token = token.substring(c + 1);
      // }
    }
  }

==============================================================
배선 메모 (CH14_LoRa_N_B 기준, 추가 부품 사용 시)
==============================================================
LoRa RYLR896:  VDD→3.3V / RXD→D5(GPIO14) / TXD→D6(GPIO12) / GND→GND
I2C LCD 16×2:  VCC→5V(VIN) / GND→GND / SDA→D2(GPIO4) / SCL→D1(GPIO5)
RGB LED(공통음극): R→220Ω→D7(GPIO13) / G→220Ω→D8(GPIO15) / B→220Ω→D0(GPIO16)
  ※ D0(GPIO16) PWM 불가 — B는 디지털 ON/OFF만
단색 LED:      양극→220Ω→D3(GPIO0) / 음극→GND  ※D5는 LoRa TxPin과 충돌
DHT22 단품:    VCC→3.3V + 10kΩ풀업(VCC↔DATA) / DATA→D4(GPIO2) / GND→GND
터치 모듈:     VCC→3.3V / GND→GND / OUT→D4(GPIO2)
서보 SG90:     갈→GND / 빨→5V(VIN) / 주→D7(GPIO13)  ※RGB R(D7)과 충돌
==============================================================
끝
==============================================================
*/
