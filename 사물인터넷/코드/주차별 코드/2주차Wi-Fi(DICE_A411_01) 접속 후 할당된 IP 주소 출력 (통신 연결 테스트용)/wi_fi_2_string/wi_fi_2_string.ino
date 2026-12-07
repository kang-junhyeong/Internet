char buffer[80];  // 충분히 큰 버퍼를 선언
void setup() {
  Serial.begin(115200);
  delay(2000);  //2초 지연
  Serial.println("--------[ c_str() 메소드 ]----------------");
  String str = "Koreatech!";
  const char* strPoint = str.c_str();                          // String 객체를 C 스타일 문자열로 변환
  Serial.println(str + " 길이 :" + String(strlen(strPoint)));  // 길이 10 출력
  Serial.println(strPoint);                                    // koreatech! 시리얼 모니터에 출력
  strcpy(buffer, strPoint);
  Serial.println(buffer);  // koreatech! 시리얼 모니터에 출력
  Serial.println("------------------------");
}
void loop() {
  // 루프 안에서는 아무것도 하지 않음
}