# 네트워크 프로그래밍 — 중간고사 학습과 과제 6·7 TCP 포워더

- 활동 ID: ACT-014
- 분류: 전공 과제·개인 실습
- 기간: 2026-10-20 중간고사 학습 자료, 2026-11-15 과제 6·7
- 상태: 중간고사 학습 소스 18개 및 과제 작성·정적 검사 기록·테스트 보조 코드 확인; 원 과제 C 파일 미발견
- 본인 역할·공동 작업: 본인의 수업 과제 작성 요청을 기반으로 AI가 코드 작성·검사를 수행. 과제 원 제출 결과와 직접 구현 분담 미확인. 중간고사 복습 코드는 AI가 새로 작성한 학습 예제로 README에 명시.
- 기술 스택: C, POSIX socket, select I/O multiplexing, TCP, PACKET 구조체, gcc/Ubuntu VMware, Windows MSVC 호환 검사, Python 테스트 harness.

## 문제와 프로젝트 목적

Sender가 보낸 파일 조각을 TCP 서버가 다중 Receiver에게 전달하는 I/O multiplexing 과제. 역할 선택, 조각 전송 형식과 종료 제어, 정확한 전체 파일 복원을 확인하는 테스트 설계.

## 의사결정과 작업 흐름

1. 10/20 노트북에서 중간고사 전체코드 ZIP과 재작성 PDF 확인. ZIP README에 문제 사진을 기반으로 새로 작성한 학습용 예제라고 명시. Linux/POSIX C11, 공통 net.h의 TCP 연결·부분 송수신, sequence 패킷 재조립, 시간 포함 PING, 5x5 숫자/알파벳 맞추기, 원격 파일 뷰어의 5유형 C 코드와 헤더/입력 예제. 실제 시험 정답 전사나 채점 증빙이 아니라 학습·복습 산출물로 구분.
2. 11/15 이전 과제 코드 스타일과 제공된 과제 요구사항/사진을 기반으로 mux_server.c 및 mux_client.c 작성 기록. 패킷 크기 1032B, 명령 width4, buffer1025를 _Static_assert로 검증하도록 구성.
3. Sender/Receiver 역할 선택에서 Receiver 두 곳을 먼저 연결한 후 Sender가 1024B 조각 62개 및 마지막 436B를 전송하는 예상 로그와 포워딩 구조 설계. 실제 파일 내용이 두 Receiver에서 byte 단위 동일한지 검증 목표.
4. Python harness에서 rfc-full, rfc-exact(2048B), rfc-empty 세 case를 동시에 구성. Receiver 둘의 동일 바이트, 전송 조각 길이, 순서, 4개 프로세스 정상 종료, 시간 조건 및 접속/종료 로그를 검사.
5. Windows 호환 헤더로 C17 컴파일/정적 검사는 통과했다는 세션 기록. 실제 Windows 실행은 앱 제어 정책으로 막혔고 현재 남은 server log/err 6개가 모두 0B. Ubuntu VMware 재실행을 안내했으나 성공 결과 미확인.
6. 현재 노트북 원 outputs 폴더에는 mux_server.c·mux_client.c 두 파일이 없음. work/win-test 테스트 보조 C/Python/헤더/빌드 스크립트만 별도 보존. 과제 PDF·교수 제공 샘플과 컴파일 바이너리는 공개 사본에서 제외.

## 결과와 증빙 범위

PACKET 크기/정적 검증 요구, 테스트 harness와 실행 명령, 과제 코드 생성 기록 확보. 원 제출 소스·실제 파일 전송 성공은 확인할 수 없음. 10/20 복습 코드 ZIP의 학습 소스 18개도 별도 midterm-practice 폴더로 확보.

## 미확인 및 다음 검증

다른 PC·개인 백업 또는 이전 Codex 산출물에서 mux_server.c/mux_client.c 복원. Ubuntu에서 full/exact/empty 케이스 재실행 및 제출·채점 확인.

## 코드·원본 기록

- 새 아카이브: [network-programming-hw67-archive](https://github.com/b-jongwon/network-programming-hw67-archive)
- local: Windows laptop / 2026-11-15 Codex work/win-test → `test-harness/` / 기준 날짜 2026-11-15, 파일별 SHA256은 SOURCES.json에 기록.
- local: Windows laptop / 2026-10-20 network programming study code ZIP → `midterm-practice/` / 기준 날짜 2026-10-20, 파일별 SHA256은 SOURCES.json에 기록.
