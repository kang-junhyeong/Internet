/*
 * ==================================================================
 * 코드명   : CH01_10_StringArray_LedColor
 * 분류     : [수업] 교재 실험 1-3 기반 (원문 그대로 컴파일됨)
 * 구현 기능: String 배열의 원소 4개를 loop()에서 플래그(doorStatus)로 딱 한 번만 출력
 * 장/주차  : 1장 아두이노 문법(String 배열) / 1주
 * 출처     : 교재 p.34 (실험 1-3, 제목 원문 오타 "Sting"), original_code/CH01/CH01-10_StringArray_LedColor_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: NO / Red(R) / Green(G) / Blue(B)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 배열 내용
 * 원본 대비: 굽은 따옴표 → 직선 따옴표만 바꿈. 반복 횟수 4를 배열 크기 계산식으로 바꾸지 않고 원문 유지.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
String LedColor[]={"NO", "Red(R)", "Green(G)", "Blue(B)"}; // 전역변수 (원소 4개)
// ===== [수정 구간 끝] =====
boolean doorStatus=true; // 전역변수: true 일 때 한 번만 출력

// 1회 실행: 시리얼 시작
void setup() {
        Serial.begin(115200); //시리얼 통신개방, 통신속도 설정
        Serial.println();
}

// 무한 반복: 플래그가 true면 배열을 출력하고 false로 바꿈 (1회 실행 패턴)
void loop() {
        if (doorStatus) {
          for(int i=0; i<4; i++) {
            Serial.println(LedColor[i]); // 문자열 출력
          }
          doorStatus=false;
        }
}
