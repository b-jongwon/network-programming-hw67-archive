네트워크 프로그래밍 중간고사 전체 구현 예제

사진에 제시된 문제와 구조체를 바탕으로 새로 작성한 학습용 코드입니다.
Linux/POSIX, C11, 같은 ABI/바이트 순서의 서버와 클라이언트를 가정합니다.
사진의 코드를 그대로 전사한 정답 코드가 아닙니다.

파일 구성
net.h: TCP 연결과 부분 송수신을 처리하는 공통 함수
reassemble_*: 2026-1 무작위 seq 패킷 재조립
ping_*: 2025-2 시간 정보가 포함된 PING 응답
numbers_*: 2024-2 5x5 숫자 맞추기
letters_*: 2024-1 5x5 알파벳 맞추기
viewer_*: 2023-1 원격 파일 뷰어
message.txt: 재조립 프로그램의 입력 파일

각 유형의 .h 파일과 net.h를 .c 파일과 같은 폴더에 둡니다.
예:
gcc -std=c11 -Wall -Wextra reassemble_server.c -o reassemble_server
gcc -std=c11 -Wall -Wextra reassemble_client.c -o reassemble_client
./reassemble_server 9190
./reassemble_client 127.0.0.1 9190
나머지 유형은 reassemble 부분을 ping, numbers, letters, viewer로 바꿉니다.
서버와 클라이언트는 별도의 터미널에서 실행합니다.

학번·이름 주석의 YOUR_ID와 YOUR_NAME은 본인 정보로 바꿉니다.
두 파일 제출이 요구되면 헤더 내용을 server.c/client.c에 합쳐야 합니다.
구조체 전송은 수업용 방식이며 서로 다른 시스템 간 직렬화는 포함하지 않았습니다.

검증: C 문법 파싱 및 요구사항 대조 완료.
컴파일러 부재로 실제 컴파일과 TCP 실행 검증은 수행하지 못했습니다.
자세한 문제, 배점, 구현 해석, 테스트 항목은 함께 제공된 PDF를 확인하세요.
