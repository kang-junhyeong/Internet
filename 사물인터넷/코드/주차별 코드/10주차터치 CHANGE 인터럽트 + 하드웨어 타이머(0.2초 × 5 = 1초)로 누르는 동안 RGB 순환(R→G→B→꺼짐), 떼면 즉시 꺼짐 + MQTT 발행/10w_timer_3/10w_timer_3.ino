const int ledPin = 14;          // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2;  // PIR 센서에 연결된 핀 번호 변수 정의
#define timeSeconds 10          // 10초 설정
volatile int count = 0;         // 10초를 카운트하기 위한 변수
boolean motionDetect = false;   // 움직임 감지를 저정하는 변수
// 움직임이 감지되면 호출되는 인터럽트 서비스 루틴(ISR), 타이머 시작
ICACHE_RAM_ATTR void detectsMovement() {
  Serial.println("MOTION DETECTED!!!");
  motionDetect = true;                           // 움직임 갑지
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);  // 타이머1 초기화
  timer1_write(5000000);                         // 타이머1을 1초로 설정 및 타이머 시작
  count = 0;                                     // 타이머 카운터 초기화
}
// 타이머 인터럽트 서비스 루틴(ISR), 10초 체크
void printCounter() {
  count++;  // 타이머 카운터 증가
  Serial.print("Counter : ");
  Serial.println(count);
  if (count == timeSeconds) {  // 설정시간에 도달
    timer1_disable();          // 타이머 해제
    motionDetect = false;      // 움직임 감지 종료
  }
}

void setup() {
  pinMode(motionSensorPin, INPUT);  //PIR 센서를 입력으로 설정
  // 하드웨어 인터럽트 사용, ISR 지정, 상승에지에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);
  pinMode(ledPin, OUTPUT);               // LED를 출력으로 설정
  digitalWrite(ledPin, LOW);             //LED를 오프
  Serial.begin(115200);                  // 통신속도 설정
  timer1_attachInterrupt(printCounter);  // 타이머 ISR 지정
}
void loop() {
  if (motionDetect) {
    digitalWrite(ledPin, HIGH);
  } else {
    digitalWrite(ledPin, LOW);
  }
}