/*
 * ==================================================================
 * 코드명   : CH02_04_c_str
 * 분류     : [수업] 강의 2주 p.39 [추가] 기반 (원문 그대로 컴파일됨)
 * 구현 기능: String.c_str() → const char* (C 문자열) 변환 후 strlen / strcpy 사용
 *            (MQTT client.publish(topic, msg.c_str()) 처럼 const char* 인자에 넘길 때 사용)
 * 장/주차  : 2장 [추가] String 변환 / 2주
 * 출처     : 강의 [2주] p.39, original_code/CH02/CH02-04_c_str_lec.txt (교재 2장에는 없음)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음 (strlen/strcpy 는 C 표준)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: --------[ c_str() 메소드 ]---------------- / Koreatech! 길이 :10 / Koreatech! / Koreatech! / ------------------------
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 버퍼 크기
 * 원본 대비: 로직 변경 없음. 원문 주석 "koreatech!"(소문자)는 실제 출력 "Koreatech!"과 달라 주석만 정정.
 *            주의: c_str() 포인터는 원래 String 변수가 살아 있는 동안만 유효.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
char buffer[80]; // 충분히 큰 버퍼를 선언
// ===== [수정 구간 끝] =====

// 1회 실행: c_str() 변환 결과 출력
void setup() {
  Serial.begin(115200);
  delay(2000); //2초 지연
  Serial.println("--------[ c_str() 메소드 ]----------------");
  String str = "Koreatech!";
  const char* strPoint=str.c_str(); // String 객체를 C 스타일 문자열로 변환
  Serial.println(str+" 길이 :"+String(strlen(strPoint))); // 길이 10 출력
  Serial.println(strPoint); // Koreatech! 시리얼 모니터에 출력 (원문 주석: koreatech!)
  strcpy(buffer,strPoint);
  Serial.println(buffer); // Koreatech! 시리얼 모니터에 출력 (원문 주석: koreatech!)
  Serial.println("------------------------");
}

// 무한 반복: 아무것도 하지 않음
void loop() {
// 루프 안에서는 아무것도 하지 않음
}
