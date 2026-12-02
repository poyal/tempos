# Tempos v0.1.9 Windows 배포 검증

2026년 12월 2일, 커밋 `62f019dec3dd9ceda7efd40ffb66a81a85d0dcc1`에서 Tempos v0.1.9와 CPU 온도 센서 도우미 1.0.1을 빌드해 게시했다. [정식 릴리스](https://github.com/poyal/tempos/releases/tag/v0.1.9) · [변경 내역](../releases/v0.1.9.md)

| 검사 | 통과 | 실패 | SKIP |
| --- | ---: | ---: | ---: |
| Release 코어 | 9,719 | 0 | 0 |
| AddressSanitizer 코어 | 9,719 | 0 | 0 |
| 센서 도우미 단위 검사 | 22 | 0 | 0 |
| Release 업데이트 E2E | 141 | 0 | 0 |
| AddressSanitizer 업데이트 E2E | 141 | 0 | 0 |
| Release 온도 E2E | 508 | 0 | 0 |

Windows TestHost에서 실제 설정창과 파일 버전, 재시작을 검사했다. 기존 센서 버전과 관리자 설치 결과는 모의했고, 외부 API는 HTTP 경계에서 목업을 사용했다. 앱 업데이트 후 구버전 도우미 안내가 나타나고, 도우미 업데이트에 성공하면 안내가 사라지는 것을 확인했다. 취소·실패·재부팅 필요 시 다시 시도할 수 있었고 CPU 온도 표시의 켜짐·꺼짐 설정도 보존됐다. 실제 센서 서비스·드라이버 설치는 이번 검증 범위에서 제외했다.

NSIS 3.13으로 만든 설치 패키지와 패치 ZIP의 파일 340개를 크기·SHA-256으로 대조했다. 무설치 ZIP의 앱 및 센서 설치기도 빌드 원본과 일치했다. 비공개 초안과 정식 공개 후에 자산 8개를 각각 다시 내려받아 배포 서명, 체크섬, 원본 해시를 확인했다. [공개 파일별 검증 기록](release-v0.1.9-published.json)

깨끗한 Windows Server 2022 러너에서 정식 v0.1.8 설치본에 v0.1.9 패치를 적용했다. 새 프로세스 기동, Windows 설치 버전 등록, 파일 목록, 제거 후 사용자 파일 및 설정 보존까지 통과했다. [Windows 설치 검증](https://github.com/poyal/tempos/actions/runs/46798719550)
