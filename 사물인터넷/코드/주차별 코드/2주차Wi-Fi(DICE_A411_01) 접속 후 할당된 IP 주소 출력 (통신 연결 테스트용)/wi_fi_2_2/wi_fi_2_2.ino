char buffer[80];  // 충분히 큰 버퍼를 선언
void setup() {
  Serial.begin(115200);
  delay(2000);  //2초 지연
  Serial.println("--------[ toCharArray() 메소드 ]----------------");
  String str = "Hello";
  Serial.println(str + " 길이 :" + String(str.length()));  // 길이 5 출력
  str.toCharArray(buffer, str.length());                   // String을 char 배열로 변환
  Serial.println(buffer);                                  // Hell 시리얼 모니터에 출력
  str.toCharArray(buffer, str.length() + 1);               // String을 char 배열로 변환
  Serial.println(buffer);                                  // Hello 시리얼 모니터에 출력
  Serial.println("------------------------");
}
void loop() {
  // 루프 안에서는 아무것도 하지 않음
}