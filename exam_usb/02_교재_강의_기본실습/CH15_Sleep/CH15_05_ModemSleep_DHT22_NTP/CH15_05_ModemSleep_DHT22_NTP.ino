/*
 * ==================================================================
 * 코드명   : CH15_05_ModemSleep_DHT22_NTP
 * 분류     : [수업] 교재 실험 15-4 기반 (ssid 자리표시자만 변경, 로직 원문 그대로)
 * 구현 기능: 모뎀 수면(WiFi OFF) 상태에서 1초마다 온보드 LED 토글. 20회마다 모뎀 수면에서 깨어나
 *            WiFi 접속 → NTP(pool.ntp.org) 날짜·시간 + DHT22 온습도 출력 → 다시 모뎀 수면
 * 장/주차  : 15장 수면모드 / 14주 (교재 전용, 강의 없음)
 * 출처     : 교재 p.467~470 (ESP8266_modemSleep_DHT22_NTP), original_code/CH15/CH15-05_ModemSleep_DHT22_NTP_book.txt
 * 준비 부품: NodeMCU 1, DHT22 1 (온보드 LED 사용)
 * 라이브러리: ESP8266WiFi(코어), time.h(코어), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1-3V3, 2(DATA)-D7(GPIO13), 4-GND / 온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음
 * 예상 출력: ------------------------------------
 *            현재 날짜와 시간 :2026/12/9 10:05:20
 *            Temperature: 24.30 *C / Humidity: 35.20 % / Modem sleep 으로 들어감
 * 인터넷   : 필요 — WiFi + NTP 서버. 시험장 실행 불가(참고용). (모뎀 수면 자체만은 CH15_X02 참고)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, NTP 서버, DHTPin, 횟수(20)
 * 원본 대비: ssid/password → 자리표시자. 그 외 원문 그대로(";;" 이중 세미콜론, 미사용 weekDays 포함).
 *            원문 주의점(수정 안 함): setup에서 WiFi 연결 전에 configTime 호출 → 첫 출력이 1970/1/1일 수 있음,
 *            setup_wifi()에 WiFi.mode(WIFI_STA) 없음, DHT 실패 시 return 으로 modemSleepBegin()을 건너뜀.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <time.h>  // 시간과 관련된 함수를 위한 라이브러리
#include "DHT.h"   // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid= "your_ssid";  //WiFi 네트워크 이름
const char* password =  "your_password"; // WiFi 네트워크 비번

const char* NTP_server = "pool.ntp.org"; //NTP 서버
// ===== [수정 구간 끝] =====
int GMTOffset = 60 * 60 * 9; // 시간 오프셋 설정, 한국은 UTC/GMT +9
int daylightOffset = 0;  // 국가에서 서머타임을 사용하는 경우 오프셋 값 설정
const String weekDays[]={"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
String DateTime; // 날짜와 시간을 저장하는 변수

const int DHTPin=13; // D7 DHT 센서에 연결된 핀 번호 변수 정의
#define DHTType DHT22   // DHT 타입 결정 DHT 22
DHT dht(DHTPin, DHTType); // DHT 객체 생성

boolean ledState = HIGH; // 온보드 LED 끔
unsigned long lastTime=0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
int timeNum=0; // 20초 경과를 저장하는 변수

// 모뎀 수면 시작 (WiFi 끔)
void modemSleepBegin() {
  WiFi.disconnect(); // WiFi AP 연결 해제
  WiFi.forceSleepBegin(); // WiFi 종료
  delay(10); // WiFi가 종료될때 까지 대기
}

// 모뎀 수면에서 깨어나 WiFi 다시 연결
 void modemSleepWake() {
  WiFi.forceSleepWake(); // WiFi 실행
  setup_wifi(); //WiFi 연결
}

// WiFi 공유기(AP)에 연결
void setup_wifi() {
  delay(10); // 10ms 대기
  WiFi.begin(ssid, password); // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) { // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); //AP에 의해 ESP 모듈에 할당된 IP 출력
}

// 초기화: LED, DHT, NTP 설정 후 모뎀 수면 시작
void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, ledState); // 초기상태로 온보드 LED 끔
  pinMode(DHTPin, INPUT); // DHT 센서를 입력으로 설정
  Serial.begin(115200);  // 통신속도 설정
  configTime(GMTOffset, daylightOffset, NTP_server); // NTP 서버를 통한 시간 동기화
  dht.begin(); //DHT 센서 초기화

  modemSleepBegin(); // Modem sleep 시작
}

// 현재 날짜·시간을 DateTime 문자열로 만들기
void getDateTime(void) {
  // 현재시간 가져오기
  time_t rawtime=time(nullptr);
  struct tm *timeinfor = localtime(&rawtime);

  String Date=(String)(timeinfor->tm_year+1900)+"/"+(String)(timeinfor->tm_mon+1)+"/";
  Date += (String)timeinfor->tm_mday;

  String Time=(String)timeinfor->tm_hour+":";
  if (timeinfor->tm_min < 10) Time+="0";
  Time += (String) timeinfor->tm_min;
  Time += ":";
  if (timeinfor->tm_sec < 10) Time+="0";;
  Time += (String)timeinfor->tm_sec;

  DateTime=Date+" "+Time;
}

// 반복: 1초마다 LED 토글, 20회마다 깨어나 날짜·온습도 출력
void loop() {
  if(millis()-lastTime >=1000) { //1초가 지났는지 체크
    lastTime=millis(); // 현재시간을 이전시간에 저장
    ledState=!ledState;
    digitalWrite(LED_BUILTIN, ledState); // 온보드 LED 출력

    if(++timeNum == 20) {
      timeNum=0;

      modemSleepWake(); // Modem sleep에서 깨어나기 (Normal 모드로 복귀)
      getDateTime(); //날짜와 시간 가져오기

      float h = dht.readHumidity(); // 습도 읽기
      float t = dht.readTemperature(); // 온도 읽기
      // 온도 값이나 습도 값을 읽을 수 있는지 체크
      if (isnan(h) || isnan(t)) {
        Serial.println("DHT 센서 값을 읽는데 실패 !");
        return;
      }
      Serial.println("------------------------------------");
      Serial.println("현재 날짜와 시간 :"+DateTime);
      Serial.println("Temperature: "+(String)t+" *C ");
      Serial.println("Humidity: "+(String)h+" %");

      // Modem sleep 시작
      Serial.println("Modem sleep 으로 들어감");
      delay(300); // 지연 필요
      modemSleepBegin(); // Modem sleep 시작
      Serial.println("------------------------------------");
    }
  }
}
