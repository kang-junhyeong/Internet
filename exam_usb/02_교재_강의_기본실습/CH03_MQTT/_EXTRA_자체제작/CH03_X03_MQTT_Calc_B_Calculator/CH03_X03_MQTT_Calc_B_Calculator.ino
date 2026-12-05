/*
 * ==================================================================
 * 코드명   : CH03_X03_MQTT_Calc_B_Calculator
 * 분류     : [자체] 보충 — MQTT 2보드 계산기 B보드(계산 측) (작년 기출 유형 대비)
 * 구현 기능: 토픽 calc/req 구독 → 받은 식("12+34")을 파싱·계산 → 결과("12+34=46" 또는 "ERROR: ...")를
 *            calc/res 로 발행하고 시리얼에도 출력.
 *            콜백 안에서는 문자열만 저장(newReq 플래그)하고 계산·발행은 loop()에서 처리 (안전한 패턴)
 *            계산 함수 calculate()는 CH01_X06_Calculator 와 동일 (+ - * / %, 음수, 실수, 0으로 나누기 검사)
 * 장/주차  : 3장 MQTT 응용 / 3주
 * 출처     : 자체 제작 (기반: CH03_01 구조 + CH03_X01 콜백 패턴 + CH01_X06 계산 함수)
 * 준비 부품: NodeMCU 2 (A=CH03_X02, B=이 스케치), 인터넷 되는 WiFi 공유기
 * 라이브러리: ESP8266WiFi (코어 내장), PubSubClient (Nick O'Leary)
 * 핀 연결  : 없음 (온보드 LED D4: 요청 처리할 때 잠깐 깜빡임)
 * 시리얼   : 115200 bps
 * 입력 예시: (A보드 또는 MQTTBox에서 calc/req 로) 12+34  /  7/0  /  10%3
 * 예상 출력: 요청 수신: 12+34 → 응답 발행 [calc/res] 12+34=46 / ... ERROR: divide by zero / ... 10%3=1
 * 인터넷   : 필요 — 시험장 실행 불가 (계산 부분만 CH01_X06_Calculator 로 오프라인 연습)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽(A·B 똑같이!), 소수 자릿수
 *            [시험 수정 구간: 연산 처리] 검색 → 연산자 추가
 * 원본 대비: 해당 없음(자체 제작). 식은 연산자 1개만 지원 ("1+2+3" → ERROR: bad number).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";
const char* password = "your_password";
const char* mqtt_server = "test.mosquitto.org";

const char* reqTopic = "calc/req";   // 구독: A → B 계산식 (A의 발행 토픽과 같아야 함)
const char* resTopic = "calc/res";   // 발행: B → A 결과   (A의 구독 토픽과 같아야 함)
const int DECIMALS = 2;              // 정수가 아닌 결과의 소수 자릿수
const String OPERATORS = "+-*/%";    // 인식할 연산자 목록
#define LED_PIN LED_BUILTIN
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient);

String reqString = "";     // 콜백에서 받은 계산식
bool newReq = false;       // 새 요청 도착 플래그
String resultMsg = "";     // calculate() 결과 문자열

// ---------------- 계산 함수 (CH01_X06_Calculator 와 동일) ----------------

// 숫자 형식(부호 1개, 소수점 최대 1개, 숫자 1개 이상) 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  int start = 0, dots = 0, digits = 0;
  if (s.charAt(0) == '-' || s.charAt(0) == '+') start = 1;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c == '.') { if (++dots > 1) return false; }
    else if (isDigit(c)) digits++;
    else return false;
  }
  return digits > 0;
}

// 결과가 정수면 정수로, 아니면 소수 DECIMALS 자리로 문자열 변환
String formatNumber(double v) {
  if (v < 2000000000.0 && v > -2000000000.0 && v == (double)(long)v) return String((long)v);
  return String(v, DECIMALS);
}

// 식 expr 을 계산해 resultMsg 에 저장. 성공 true / 실패 false
bool calculate(String expr) {
  expr.replace(" ", "");                       // 공백 제거
  if (expr.endsWith("=")) expr.remove(expr.length() - 1);   // "12+34=" 허용

  // 연산자 찾기: 1번 인덱스부터, 바로 앞 글자가 숫자/소수점인 연산자 (앞의 '-'는 부호)
  int opPos = -1;
  for (int i = 1; i < (int)expr.length(); i++) {
    char c = expr.charAt(i);
    char prev = expr.charAt(i - 1);
    if (OPERATORS.indexOf(c) >= 0 && (isDigit(prev) || prev == '.')) { opPos = i; break; }
  }
  if (opPos == -1) { resultMsg = "ERROR: no operator"; return false; }

  String leftStr  = expr.substring(0, opPos);
  char op         = expr.charAt(opPos);
  String rightStr = expr.substring(opPos + 1);
  if (!isNumber(leftStr) || !isNumber(rightStr)) { resultMsg = "ERROR: bad number"; return false; }

  double a = leftStr.toDouble();
  double b = rightStr.toDouble();
  bool bothInt = (leftStr.indexOf('.') < 0 && rightStr.indexOf('.') < 0);
  double r = 0;

  // ===== [시험 수정 구간: 연산 처리] =====
  switch (op) {
    case '+': r = a + b; break;
    case '-': r = a - b; break;
    case '*': r = a * b; break;
    case '/':
      if (b == 0) { resultMsg = "ERROR: divide by zero"; return false; }
      r = a / b; break;
    case '%':
      if (!bothInt) { resultMsg = "ERROR: % needs integers"; return false; }
      if ((long)b == 0) { resultMsg = "ERROR: divide by zero"; return false; }
      r = (long)a % (long)b; break;
    default:
      resultMsg = "ERROR: unknown operator"; return false;
  }
  // ===== [연산 처리 끝] =====

  resultMsg = leftStr + op + rightStr + "=" + formatNumber(r);
  return true;
}

// ---------------- MQTT ----------------

// 1회 실행: WiFi, 브로커, 콜백
void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

// 무한 반복: 연결 유지, 새 요청이 있으면 계산 후 결과 발행
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  if (newReq) {
    newReq = false;
    digitalWrite(LED_PIN, LOW);
    Serial.println("요청 수신: " + reqString);
    calculate(reqString);                         // 성공/실패 모두 resultMsg 에 저장
    Serial.println("응답 발행 [" + String(resTopic) + "] " + resultMsg);
    client.publish(resTopic, resultMsg.c_str());
    digitalWrite(LED_PIN, HIGH);
  }
}

// 요청 토픽 수신 시 호출: payload → String 으로 저장만 하고 플래그 설정
void callback(char* topic, byte* payload, unsigned int length) {
  if (String(topic) != reqTopic) return;
  reqString = "";
  for (unsigned int i = 0; i < length; i++) reqString += (char)payload[i];
  reqString.trim();
  newReq = true;
}

// WiFi STA 모드 접속
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// 브로커 연결 + 요청 토픽 구독
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "CalcB-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(reqTopic);     // 요청 토픽 구독
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}
