<div align="center">
  <img src="./Resources/plugin_logo.png" alt="로고" width="500" />
</div>

> [!NOTE]
> English version is in `Docs/README/english.md`.

# Cyanotyper

시아노타이퍼(Cyanotyper)는 언리얼 엔진의 블루프린트를 자체 텍스트 형식인 시아노타입(Cyanotype)으로 변환하는 플러그인입니다.

시아노타입은 높은 가독성을 제공하며, 버전 관리 시스템에서 변경 사항을 손쉽게 비교할 수 있습니다. 또한, 언리얼 엔진을 실행하지 않고도 블루프린트의 내용을 확인할 수 있죠.

블루프린트가 변경되면 시아노타입에도 자동으로 반영되므로, 별도의 변환 작업 없이 항상 최신 상태를 유지할 수 있습니다.

> [!NOTE]
> 본 플러그인은 언리얼 엔진 5.8에서 작동을 확인했습니다.

# 목차
- [설치 가이드](#설치-가이드)
    - [빠른 시작](#빠른-시작)
    - [직접 빌드하기](##직접-빌드하기)
- [사용법](#사용법)
# 설치 가이드
> [!IMPORTANT]
> 본 설치법은 Windows 환경을 기준으로 설명합니다.
## 빠른 시작
1. 빌드된 플러그인을 다운받습니다.
2. `프로젝트_폴더/Plugins/` 경로에 압축을 풉니다.
3. 언리얼 엔진을 실행하고, 플러그인을 활성화합니다.
## 직접 빌드하기
> [!NOTE]
> 이 과정을 진행하려면 관련 의존성을 미리 설치해야합니다.
1. `프로젝트_폴더/Plugins/` 경로로 갑니다.
2. 다음 명령을 실행합니다:
```Powershell
git clone --branch main --single-branch --depth 1 https://github.com/deadline-studio/Cyanotyper.git
```
3. 프로젝트 실행 후 플러그인을 컴파일 합니다.

# 사용법

TODO: 사용법 적기