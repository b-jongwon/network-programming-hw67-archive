# 네트워크 프로그래밍 — 중간고사 학습과 과제 6·7 TCP 포워더

## 2026-12-29 · 과제 6·7 구현 복원

C 소스 9개를 [데스크톱 실습 폴더](desktop/README.md)에 추가했다. [서버](desktop/mux/mux_server.c)와 [클라이언트](desktop/mux/mux_client.c)를 복원한 뒤 수신자 두 명이 받은 내용을 입력과 대조했다. 0·2,048·63,924바이트 모두 일치했다. 가장 큰 입력에서는 63개 조각을 두 곳으로 전달해 전송 로그가 126줄이었다.

Ubuntu에서 이 저장소 루트에서 python3 desktop/verify.py를 실행한다. 사용자가 복구한 실습 코드를 임시 폴더에서 빌드하고 서버를 루프백에 한정한다. 원본 입력 파일 없이 약 65초에 세 사례를 실행한다.

예전 노트북의 기록은 복원 경위를 보여준다. 최신 검증은 [실행 기록](desktop/검증기록.txt)을 따른다.

## 이전 보존 시점의 기록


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

## 노트북 정리 당시의 확인 과제

다른 PC·개인 백업 또는 이전 Codex 산출물에서 mux_server.c/mux_client.c 복원. Ubuntu에서 full/exact/empty 케이스 재실행 및 제출·채점 확인.

## 코드·원본 기록

- 새 아카이브: [network-programming-hw67-archive](https://github.com/b-jongwon/network-programming-hw67-archive)
- local: Windows laptop / 2026-11-15 Codex work/win-test → `test-harness/` / 기준 날짜 2026-11-15, 파일별 SHA256은 SOURCES.json에 기록.
- local: Windows laptop / 2026-10-20 network programming study code ZIP → `midterm-practice/` / 기준 날짜 2026-10-20, 파일별 SHA256은 SOURCES.json에 기록.


## 2026-12-29 · 추가 확인
# 데스크톱에서 복원한 네트워크 프로그래밍 실습

2026-10-09~11-15의 개인 학습용 사본이다. 소스 상단의 이름과 학번을 제거했다. Codex 도움을 받은 산출물이며 제출·채점 여부는 확인되지 않았다.

| 디렉터리 | 구현과 관찰 | 검증 범위 |
|---|---|---|
| viewer | TCP 파일 뷰어. 짧은 읽기와 100바이트 경계에 대응 | 기존 기록에 0·1·99·100·101·200바이트 및 63,924바이트 사례 통과 |
| udp | UDP 알파벳 요청과 보드 상태 | 기존 검증 문서에 중복 요청, 입력 오류, 종료 및 ASan·UBSan 검사 기록 |
| mux | 과제 6·7. select로 송신자와 수신자들을 구분해 전달 | 두 파일 복원. 루프백 시험 3건에서 수신자 2명 모두 원본 일치. 채점 미확인 |
| multicast | hw09. fork, 그룹 가입·탈퇴, select, 종료 신호 | 정적 확인 |
| ott | pthread 동시 접속, 등급별 10/100/1000바이트, 파일 종료 ACK | 정적 확인. 별도 로컬 테스트용 hw09.mp4 필요 |

## 재검증

Linux에서 이 디렉터리로 이동한 뒤 아래 명령을 실행한다. Ubuntu 24.04 GCC 13.3에서 C 파일 9개가 모두 통과했다.

```sh
for f in */*.c; do
  gcc -std=c11 -pthread -Wall -Wextra -Wpedantic -Werror -fsyntax-only "$f" || exit 1
done
gcc -std=c11 -pthread mux/mux_server.c -o mux_server
gcc -std=c11 -pthread mux/mux_client.c -o mux_client
```

빈 파일·1024바이트의 정확한 배수·마지막 조각이 짧은 파일을 나누어 시험한다. 수신자 둘의 최종 파일을 원본과 바이트 단위로 비교한다. 문법 검사는 소켓 실행 결과를 보장하지 않는다.



63924 bytes, 63 reads, 126 forwarding lines, both receivers match, all exits 0, elapsed 62.5s

복원한 TCP 파일은 desktop/mux/ 아래에 있다. desktop/README.md에서 세 가지 시험을 확인할 수 있다.
