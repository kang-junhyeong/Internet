// [전역]
const int MAX_STATE = 5;  // 예: 0~4 (5개 색상이면 5, 6개면 6)
int colorIdx = 0;
int dirMode  = 1;         // 1: 정방향(+1), 2: 역방향(-1)
int edgeMode = 1;         // 1: 하강에지(HIGH->LOW), 2: 상승에지(LOW->HIGH)

// [함수] 방향에 따라 다음 색으로 이동 (음수 방지 모듈로 연산)
void stepColor() {
  if (dirMode == 1) {
    colorIdx = (colorIdx + 1) % MAX_STATE;
  } else {
    colorIdx = (colorIdx - 1 + MAX_STATE) % MAX_STATE;
  }
  RGBLED_Display(colorIdx);  // P01 함수 호출
}

// [loop] 에지 모드 분기 (lastTouch, currTouch는 P02 사용)
if ((edgeMode == 1 && lastTouch == HIGH && currTouch == LOW) ||
    (edgeMode == 2 && lastTouch == LOW  && currTouch == HIGH)) {
  stepColor();
  delay(50);
}