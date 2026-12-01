# Windows 패키지와 설치 경로 보안 검토

2026년 12월 1일 기준으로 v0.1.7 패키징 기록과 현재 작업 트리를 검토하고, 수정한 소스로 격리된 Windows x64 설치 EXE와 ZIP을 만들었다. 공개 버전은 v0.1.7이다.

## 의존성과 영향 범위

| 구성 요소 | 확인한 내용과 조치 |
| --- | --- |
| 센서에 포함되는 .NET 런타임 | 잠금 파일에 나타나지 않는 `Microsoft.NETCore.App.Runtime.win-x64` 10.0.12가 NuGet 공지 11건의 영향 버전과 일치했다. 10.0.15에서는 같은 목록과 일치하는 공지가 0건이었다. 빌드 시 실제 게시 결과의 런타임 버전을 프로젝트 지정값과 대조한다. [Microsoft 보안 업데이트](https://devblogs.microsoft.com/dotnet/dotnet-and-dotnet-framework-november-2026-servicing-updates/) |
| NuGet 직접·전이 의존성 | 센서 서비스, 센서 테스트, Windows E2E의 잠금 파일 3개에서 중복을 제거한 이름·버전 조합 33개를 NuGet 버전 범위로 비교했다. 일치 0건. 기준 목록은 11월 30일 23:39 UTC 기본 자료와 12월 1일 05:39 UTC 증분 자료다. [NuGet 취약점 데이터](https://api.nuget.org/v3/vulnerabilities/index.json) |
| NSIS | v0.1.7 패키징 기록의 컴파일러는 3.04였다. 3.11에서 플러그인 임시 폴더 권한을 강화했고 3.12에서 권한 상승 시 낮은 무결성 수준의 임시 폴더를 사용하던 동작을 고쳤다. 공식 공지는 SYSTEM 실행 시 권한 상승 가능성을 명시한다. 앱·센서 설치기 모두 3.12 미만을 거부하며 3.13으로 패키징했다. [NSIS 변경 기록](https://nsis.sourceforge.io/Docs/AppendixF.html) |
| miniz | 3.0.2에서 3.1.2로 갱신했다. 앱이 서명을 확인한 패치 ZIP을 읽을 때 사용하는 중앙 디렉터리 오프셋 계산과 압축 해제의 무한 루프 처리가 수정됐다. [miniz 3.1.2 변경 기록](https://github.com/richgel999/miniz/releases/tag/3.1.2) |
| Monocypher | 4.0.2에서 4.0.3으로 갱신했다. 업스트림의 타이밍 수정은 일부 컴파일러에서의 Ed25519 서명 생성에 해당한다. 배포 앱의 용도는 공개키 검증이고 릴리즈 서명은 Node.js가 수행한다. [Monocypher 보안 공지](https://monocypher.org/bugs) |
| 기타 포함 구성 요소 | nlohmann/json 3.12.0 헤더를 업스트림과 대조했다. LibreHardwareMonitorLib 0.9.6을 확인했고, 패키징 중 PawnIO 2.2.0 설치기의 고정 SHA-256과 Windows Authenticode 서명을 검증했다. [nlohmann/json](https://github.com/nlohmann/json/releases/tag/v3.12.0) · [LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor/releases/tag/v0.9.6) · [PawnIO](https://github.com/namazso/PawnIO.Setup/releases/tag/2.2.0) |

런타임 공지 11건은 NuGet 기준 높음 10건·보통 1건이다. 버전 범위를 대조했으며 센서 서비스에서 각 공지의 코드 경로까지 도달하는지는 검증하지 않았다. 앱과 센서 서비스는 별도로 설치된다. 수정 버전 배포 후 기존 센서 서비스는 앱 설정의 **센서 도우미 설치 / 복구**로 갱신해야 한다.

## 앱과 배포 도구

- 앱에 함께 포장한 센서 설치기의 SHA-256을 내장한다. 앱은 관리자 권한을 요청하기 전에 파일을 읽어 검증하며 Windows에 실행을 넘길 때까지 파일 쓰기·교체와 경로 변경을 제한한다. 재분석 지점을 포함한 경로는 거부한다. 센서 제거는 Program Files에 설치된 제거 프로그램을 사용한다.
- 새 릴리즈에서는 패치 ZIP, 설치 EXE, 무설치 ZIP의 해시를 같은 Ed25519 서명으로 보호한다. 이전 설치본에서 업그레이드하는 검증 워크플로도 실행 전에 해당 설치본을 확인한다. 과거 정식 릴리즈는 저장소의 게시 영수증과 대조한다.
- 외부 API 응답, 설정, 캐시 및 업데이트 메타데이터의 JSON을 읽을 때 객체·배열 중첩을 64단계로 제한한다. 정상 경계값과 경계를 넘는 입력의 거부를 검사했다.

## 검증 결과

| 검사 | 통과 | 실패 | SKIP |
| --- | ---: | ---: | ---: |
| CTest 코어 · Release | 9,719 | 0 | 0 |
| CTest 코어 · AddressSanitizer | 9,719 | 0 | 0 |
| 관리형 센서 단위 검사 | 22 | 0 | 0 |
| Windows TestHost Release · API 목업 | 68 | 0 | 0 |
| Windows TestHost Release · 업데이트 | 118 | 0 | 0 |
| Windows TestHost Release · 온도 | 508 | 0 | 0 |
| Windows TestHost Release · 날씨 | 74 | 0 | 0 |
| Windows TestHost AddressSanitizer · 업데이트 | 118 | 0 | 0 |

E2E는 실제 Windows UI와 실행별 시험 데이터를 사용했다. 외부 API는 HTTP 경계에서 모의했고 등록되지 않은 요청은 실패하도록 했다. 시험 키를 사용해 정상 배포 세트가 통과하고 EXE 또는 ZIP과 평문 체크섬을 함께 변경하면 거부되는 것을 확인했다. 기존 v0.1.7 배포 세트와 v0.1.5 설치 EXE도 과거 공개 영수증으로 검증했다.

초기 패키지 복원은 샌드박스의 네트워크 제한으로 실패해 허용된 연결에서 잠금 모드로 다시 실행했다. 긴 경로 때문에 NSIS가 패키지 메타데이터를 읽지 못한 첫 패키징은 입력 경로 처리 수정 후 통과했다. 실제 UAC 승인, 서비스·드라이버 설치·제거, 외부 API 실연동, GitHub 호스팅 워크플로 실행과 정식 배포는 수행하지 않았다.

## 검증한 파일

아래 SHA-256은 2026년 12월 1일 19:56 KST에 만든 로컬 시험 패키지의 값이다. 무설치 ZIP과 패치 ZIP에서 앱 및 센서 설치기를 각각 다시 읽어 패키징 입력과 대조했다. 공개 v0.1.7의 해시는 [기존 배포 기록](release-v0.1.7.md)에 있다.

| 시험 파일 | SHA-256 |
| --- | --- |
| Tempos.exe | `253B67204E7BE0359E3B2B372B98F636A8C78E8B8B7F05F785D9781FFDC873BE` |
| Tempos.Sensors.Setup.exe | `F48C6B1AB5145365AAEA1C3102ADF0732FADA6BCC7576AAD80992E396FDCE303` |
| 앱 설치 EXE | `07E3E1BA660032A6121FFCF2D16090FE0DC3E0D0A00DAA78BEDC208D00FAD4EF` |
| 무설치 ZIP | `9B7A2238BDCFD8A78BF05B2C0323364EDE344019B3B6BB48B4BFBFD8B0EB9C57` |
| 패치 ZIP | `8563CE9211C3339698D6BB2C525D356DA5CA81D609C293356A0C51CDB3E954E2` |
