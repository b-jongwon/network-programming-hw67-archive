# 네트워크 프로그래밍 과제 6·7 — 테스트 자료 아카이브

노트북에서 실제 확인된 테스트 보조 소스만 보존했습니다. 과제 원래 `outputs/mux_server.c`, `outputs/mux_client.c`는 노트북 초기화 이력/현재 파일 확인에서 찾지 못했습니다. 원 소스가 없으므로 현재 테스트 harness만으로는 실행할 수 없습니다.

[프로젝트 목적·개발 흐름·기술 선택·평가 근거](PROJECT_HISTORY.md)

## 복원 후 실행

- 원 C 파일 2개와 권한 있는 입력 `rfc1180.txt`를 복원합니다. `check-client.c`/`check-server.c`는 원래 outputs 위치를 참조합니다.
- Ubuntu VMware에서 `gcc -Wall -Wextra mux_server.c -o mux_server`, `gcc -Wall -Wextra mux_client.c -o mux_client`로 빌드합니다.
- 서버 `./mux_server 9190`, 클라이언트 세 개 `./mux_client 127.0.0.1 9190` 실행. Receiver 2개를 먼저 선택한 뒤 Sender를 선택합니다.
- Windows 호환 테스트 harness는 전체/정확한 배수/빈 파일을 검증하도록 작성됐습니다. `run-test.py`의 RFC 입력 위치는 이식 가능한 상대 경로로 조정했고 다른 테스트 코드는 기존 사본입니다. 실제 전송은 확인되지 않았습니다.

교수 제공 과제 PDF, 참고 코드, 바이너리, 원 RFC 데이터와 로그는 공개 사본에 복제하지 않았습니다. `SOURCES.json`에는 보존된 원본 보조 코드의 파일별 SHA256이 있습니다.

## 중간고사 학습 예제 (2026-10-20)

`midterm-practice/`에 사용자를 위해 새로 작성된 학습용 C 코드 18개를 보존했습니다. `README.txt`에는 문제 사진을 기반으로 만든 새 예제이며 정답 전사가 아니라는 설명이 있습니다. TCP seq 재조립, PING, 숫자/알파벳 프로토콜 게임, 원격 파일 뷰어 및 공통 net.h를 포함합니다. 실제 과제 6·7 원본 유실과 별개인 학습 소스입니다.
