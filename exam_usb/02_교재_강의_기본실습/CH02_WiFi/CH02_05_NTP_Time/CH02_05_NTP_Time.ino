/*
 * ==================================================================
 * 코드명   : CH02_05_NTP_Time
 * 분류     : [수업] 교재 실험 2-1 (ESP8266_NTP_Server) 기반
 * 구현 기능: NTP 서버(pool.ntp.org)와 시간 동기화 → 1초마다 "YYYY/M/D (요일) H:MM:SS" 시리얼 출력
 * 장/주차  : 2장 WiFi·NTP / 2주
 * 출처     : 교재 p.55~59 (실험 2-1), 강의 [2주] p.48~50(조각),
 *            original_code/CH02/CH02-05_NTP_Time_book.txt (+ CH02-05_NTP_snippet_lec/book.txt 조각)
 * 준비 부품: NodeMCU 1, 인터넷 되는 WiFi 공유기
 * 라이브러리: ESP8266WiFi, time.h (둘 다 코어 내장, NTPClient 라이브러리 아님)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: 2026/12/9 (Wed) 9:05:07  (1초마다)
 *            ※ 동기화 전 몇 초간은 1970/1/1 (Thu) 9:00:0x 처럼 나옴(원문에 대기 코드 없음)
 * 인터넷   : 필요 — 시험장 실행 불가 (인터넷 없으면 1970년 시간만 출력, AP 없으면 setup에서 멈춤)
 *            → 오프라인 대체: millis 기반 소프트웨어 시계 = ../CH11_SPI_NFC/_EXTRA_자체제작/CH11_X05_DateTimeTag_Serial (컴파일 시각+시리얼 설정)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, NTP 서버, 시차
 * 원본 대비: 교재 인쇄본 굽은 따옴표·꺾쇠 〈〉 → 직선 기호. ssid/password 자리표시자로.
 *            로직 변경 없음(동기화 대기·WiFi 타임아웃은 원문에 없어 넣지 않음).
 *            변수명 timeinfor(교재) 유지 — 강의 조각은 timeinfo, gmtOffset 표기 9*60*60(강의)/9*3600(교재) 같은 값.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 검수 수정: (2026-12-05 독립 검수) 오프라인 대체 경로 주석 추가 — 코드 변경 없음
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <time.h> // 시간과 관련된 함수를 위한 라이브러리

// ===== [시험 수정 구간] =====
const char* ssid= "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번
const char* NTP_server = "pool.ntp.org"; //NTP 서버 (한국: time.kriss.re.kr)

int GMTOffset = 60 * 60 * 9; // 시간 오프셋 설정, 한국은 UTC/GMT +9
int daylightOffset = 0; // 국가에서 서머타임을 사용하는 경우 오프셋 값 설정
// ===== [수정 구간 끝] =====
const String weekDays[]={"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

// WiFi STA 모드로 AP에 접속하고 IP 출력
void setup_wifi() {
  delay(10); // 10ms 대기
  WiFi.mode(WIFI_STA); // WiFi를 STA 모드로 설정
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
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// 1회 실행: WiFi 접속 후 NTP 시간 동기화 설정
void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정 함수 호출
  configTime(GMTOffset, daylightOffset, NTP_server); // NTP 서버를 통한 시간 동기화
}

// 무한 반복: 현재 시간을 읽어 날짜·요일·시간 출력 후 1초 대기
void loop() {

  // 현재 시간 가져오기
  time_t rawtime=time(nullptr);
  struct tm *timeinfor = localtime(&rawtime);

  //날짜 출력
  Serial.print(timeinfor->tm_year+1900);   // 1900년부터 센 햇수 → +1900
  Serial.print("/");
  Serial.print(timeinfor->tm_mon+1);       // 0~11 → +1
  Serial.print("/");
  Serial.print(timeinfor->tm_mday);
  Serial.print(" ");

  // 요일 출력
  Serial.print("(");
  Serial.print(weekDays[timeinfor->tm_wday]); // 0 = 일요일
  Serial.print(") ");

  // 시간 출력
  Serial.print(timeinfor->tm_hour);
  Serial.print(":");
  if (timeinfor->tm_min < 10) Serial.print("0");
  Serial.print(timeinfor->tm_min);
  Serial.print(":");
  if (timeinfor->tm_sec < 10) Serial.print("0");
  Serial.println(timeinfor->tm_sec);

  delay(1000);
}
