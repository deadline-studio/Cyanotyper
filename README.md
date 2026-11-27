<div align="center">
  <img src="./Resources/plugin_logo.png" alt="로고" width="500" />
</div>

> [!NOTE]
> Translated versions are in `Docs/README/`.

# Cyanotyper

시아노타이퍼(Cyanotyper)는 언리얼 엔진의 블루프린트를 자체 텍스트 형식인 시아노타입(Cyanotype)으로 변환하는 플러그인입니다.

시아노타입은 높은 가독성을 제공하며, 버전 관리 시스템에서 변경 사항을 손쉽게 비교할 수 있습니다. 또한, 언리얼 엔진을 실행하지 않고도 블루프린트의 내용을 확인할 수 있습니다.

언어의 목적, EBNF 문법과 예시는 [시아노타입 언어 명세](Docs/Cyanotype.md)를 참고하세요.

블루프린트가 변경되면 시아노타입에도 자동으로 반영되므로, 별도의 변환 작업 없이 항상 최신 상태를 유지할 수 있습니다.

> [!NOTE]
> 본 플러그인은 언리얼 엔진 5.8에서 작동을 확인했습니다.

# 목차
- [설치 가이드](#설치-가이드)
    - [직접 빌드하기](##직접-빌드하기)
- [사용법](#사용법)
# 설치 가이드
> [!IMPORTANT]
> 본 설치법은 Windows 환경을 기준으로 설명합니다.
## 직접 빌드하기
1. `프로젝트_폴더/Plugins/` 경로로 갑니다.
2. 다음 명령을 실행합니다:
```Bash
git clone --branch main --single-branch --depth 1 https://github.com/deadline-studio/Cyanotyper.git
```
3. 프로젝트 실행 후 플러그인을 컴파일 합니다.
4. 컴파일 후 언리얼 에디터를 재실행합니다.

# 사용법

시아노타이퍼(Cyanotyper)는 모든 블루프린트를 시아노타입으로 자동 변환하여 `ProjectRoot/Cyanotypes/` 디렉터리에 저장합니다.

에디터를 처음 실행하면 블루프린트의 변경 사항을 스캔하여 시아노타입 파일을 생성하거나 갱신합니다. 이후에는 블루프린트를 저장할 때마다 해당 파일이 자동으로 동기화됩니다.

사용자는 별도의 설정이나 작업 없이 `ProjectRoot/Cyanotypes/` 디렉터리를 버전 관리하기만 하면 됩니다.
