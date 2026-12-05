# 02_양방향통신 — LoRa 요청/응답·프레임·ACK·양방향 채팅

> 모두 **[자체]** 제작 (교재 실험 14-3 "게이트웨이 명령 → 엔드노드 처리·회신" 구조 확장). 공통 규격: `../LORA_PROTOCOL.md`
> 컴파일: 14개(7쌍) 전부 **컴파일 성공** (esp8266:esp8266:nodemcuv2, 코어 3.1.2) / 실제 하드웨어 검증 필요
> 각 쌍은 **A = `_A_Gateway` (주소 116, 사용자가 입력)**, **B = `_B_EndNode` (주소 115, 처리·회신)**. 모든 헤더에 "A/B 프로토콜 대조 완료".
> 배선(모든 스케치 동일): RYLR896 VDD→3V3, GND→GND, **TXD→D6(GPIO12)**, **RXD→D5(GPIO14)**

## 쌍 표 (LORA_PROTOCOL §6)
| A 스케치 (116) | B 스케치 (115) | A 주소 | B 주소 | 메시지 형식 (A→B / B→A) | 시리얼 줄끝 설정 | 필요 부품 | 어떤 문제에 쓰나 |
|---|---|---|---|---|---|---|---|
| `L02_01_ReqResp_A_Gateway` | `L02_01_ReqResp_B_EndNode` | 116 | 115 | 평문 `hello`, `UP hello`, `LEN abc`, `REV abc`, `PING` / `@ECHO#hello!`, `@UP#HELLO!`, `@LEN#3!`, `@REV#cba!`, `@PONG#초!` | A: 새 줄 | NodeMCU+RYLR896 ×2 | "명령 보내고 결과 받아 출력", **응답 시간(ms) 측정**, 타임아웃 표시, 문자열 가공 회신 |
| `L02_02_TypeDetect_A_Gateway` | `L02_02_TypeDetect_B_EndNode` | 116 | 115 | 평문 값 `12`, `-3.5`, `hello` / `@INT#24!`, `@FLOAT#-7.00!`, `@TEXT#5!` | A: 새 줄 | NodeMCU+RYLR896 ×2 | "정수/실수/문자열을 보내 종류 판별", "받은 숫자의 2배 회신" (`MULTIPLIER` 변경) |
| `L02_03_MultiValue_A_Gateway` | `L02_03_MultiValue_B_EndNode` | 116 | 115 | `12,3.5,hello` 또는 `12:3.5:hello` (`;`도 가능) / `@SUM#15.50,3!` (합계,항목수) | A: 새 줄 | NodeMCU+RYLR896 ×2 | "여러 값을 구분자로 묶어 전송·분리", CSV, 센서값 여러 개 한 번에 보내기 |
| `L02_04_Frame_A_Gateway` | `L02_04_Frame_B_EndNode` | 116 | 115 | `@LED#1!`, `@PWM#512!`, `@ECHO#hi!`, `@DOUBLE#3.5!`, `@GET#COUNT!` / `@LED#ON!`, `@PWM#512!`, `@RES#7.00!`, `@COUNT#n!`, **`@ERR#FRAME!`**, `@ERR#CMD!`, `@ERR#VAL!`, `@ERR#RANGE!`, `@ERR#NUM!` | A: 새 줄 | NodeMCU+RYLR896 ×2 (LED = 온보드 D4) | **교재 12·13장 프레임 `@CMD#VAL!`** 문제, "잘못된 프레임은 오류 응답", LED ON/OFF·PWM 원격 제어 |
| `L02_05_Frame2_A_Gateway` | `L02_05_Frame2_B_EndNode` | 116 | 115 | `!LED@ON#`, `!LEDPWM@512#`, `!GET@COUNT#` / `!LED@ON#`, `!LEDPWM@512#`, `!COUNT@n#`, `!ERR@FRAME#` | A: 새 줄 | NodeMCU+RYLR896 ×2 (LED = 온보드 D4) | **과제 13주 프레임 `!CMD@VAL#`** 스타일 문제 (L02_04에서 프레임 문자·LEDPWM 이름만 바꾼 판) |
| `L02_06_AckRetry_A_Gateway` | `L02_06_AckRetry_B_EndNode` | 116 | 115 | `@MSG#n:문장!` / `@ACK#n!` (형식 오류 시 `@ERR#FRAME!`) | A: 새 줄 | NodeMCU+RYLR896 ×2 | "확인 응답(ACK)", "3초 안에 응답 없으면 [타임아웃] 후 재전송", 신뢰성 전송. B의 `TEST_DROP_EVERY 2`로 재전송 시연 |
| `L02_07_FullDuplexChat_A_Gateway` | `L02_07_FullDuplexChat_B_EndNode` | 116 | 115 | 양쪽 동일 `번호:문장` | 양쪽 새 줄 | NodeMCU+RYLR896 ×2 | "양쪽 어디서든 언제든 대화", 메시지 번호·RSSI/SNR 표시, 누락 검출, `/stat` 통계 |

## 수정 포인트
- `[시험 수정 구간]`: `MY_ADDRESS` / `PEER_ADDRESS` / `NETWORK_ID`, `RESP_TIMEOUT` / `ACK_TIMEOUT`(기본 3000ms), `FRAME_START` / `FRAME_SEP` / `FRAME_END`(**A·B 반드시 같게**), `MULTIPLIER`, `DELIMS`, `LED_PIN`
- `[시험 수정 구간: 명령 처리]`: B의 `makeReply()` / `handleCommand()` 에 `if (cmd == "...")` 블록을 추가하면 새 명령 지원 (예: DHT 값 → `05_센서측정` 참고)
- 응답 프레임은 명령 이름을 되돌려 줌 (`@PWM#512!`) → A가 무엇에 대한 응답인지 판단 (LORA_PROTOCOL §4)

## 주의 (프로토콜 관련)
- 데이터에 콤마(`12,3.5,hello`)가 있어도 공통 `loraReceive()`는 `+RCV`의 **길이 필드**로 잘라 안전. 교수님 원본 3콤마 파싱을 쓰면 `12`까지만 잘림.
- 왕복 시간 ≈ 1초 (A·B 각각 `loraSend()`의 `delay(300)` + 공중 전송 시간 SF10). 표시되는 "응답 시간"에 이 대기가 포함됨.
- LoRa는 **반이중**: 양쪽이 정확히 같은 순간에 보내면 하나가 사라질 수 있음 → L02_07은 `[누락]`, L02_06은 재전송으로 대응.
- 한 패킷 최대 240바이트 (`+ERR=13`). 한글은 1글자 3바이트.
- L02_06: A를 리셋하면 순번이 1부터 다시 시작 → B도 같이 리셋하면 깔끔 (중복 판정 방지).
- L02_04/05 PWM: `analogWriteRange(1023)` 설정, 온보드 LED는 부논리라 `1023 - 값`으로 출력. 외부 LED는 D7 (D5는 LoRa).
