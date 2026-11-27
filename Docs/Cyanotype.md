# 시아노타입(Cyanotype) 언어 명세

검토 기준: 2026-11-27, main `c2ed669`. 아래 EBNF는 팀의 **목표 문법 초안**이다. 현재 출력 구조를 반영하되, 값의 인용·이스케이프와 구조체 표기는 구현이 아직 모두 보장하지 않는다.

## 1. 시아노타입 소개

**시아노타입은 Unreal Engine의 블루프린트를 텍스트로 표현하는 중간 표현(IR) 언어다.** 화면에 배치된 노드와 핀의 연결을 글로 기록하여, 블루프린트의 구성과 변경 사항을 읽고 비교하기 쉽게 만드는 것이 목적이다.

Cyanotyper 플러그인은 블루프린트 데이터를 추출하고 변경 여부를 확인한 뒤, 그 내용을 `.cy` 파일로 저장한다. 시아노타입은 실행 명령을 작성하는 언어가 아니라 **블루프린트의 구조와 데이터를 기술하는 언어**다.

자동 동기화는 설정으로 켜거나 끌 수 있으며, 저장 경로 변경과 전체 블루프린트 수동 갱신도 지원한다. 이 설정들은 언어 문법을 바꾸지 않는다.

시아노타입은 다음 정보를 표현한다.

- **노드:** 타입, 이름, 고유 번호
- **노드 속성:** 활성화, 개발 전용, 중단점, 그래프, 클래스, 코멘트
- **핀:** 입력·출력 연결 관계, 입력 핀의 타입과 기본값

파일은 여러 노드 블록으로 구성된다. 노드는 `이름#번호`, 연결 대상은 `이름#번호.핀이름`으로 표현한다.

현재 출력 번호는 파일을 생성할 때의 배열 순번이며, 편집 전후에도 유지되는 영구 식별자는 아니다.

## 2. EBNF 문법

### 표기법 정리

| 표기 | 의미 |
|---|---|
| `=` | 문법 정의 |
| `,` | 순서대로 이어짐 |
| `\|` | 선택 |
| `[ ... ]` | 생략 가능 |
| `{ ... }` | 0번 이상 반복 |
| `"..."` 또는 `'...'` | 실제로 쓰는 문자 |
| `? ... ?` | 설명으로 정의하는 문자 집합 |

파일은 UTF-8 텍스트다. 줄바꿈은 LF와 CRLF를 허용하며, 들여쓰기와 빈 줄은 문법에 영향을 주지 않는다. 아래 문법에서는 토큰 사이의 공백을 생략했다. 단, 노드 타입과 이름 사이에는 공백이 필요하고, 따옴표 안의 공백은 값의 일부다.

### 문서와 노드 설명

```ebnf
document = node, { node } ;

node = node-type, space, node-id, newline,
       "{", newline,
       properties,
       input-section,
       output-section,
       "}", newline ;

node-type = identifier ;
node-id = identifier, "#", positive-integer ;

properties = "Properties:", newline,
             "Activated:", boolean, newline,
             "DevOnly:", boolean, newline,
             "Breakpoint:", boolean, newline,
             "GraphName:", line-text, newline,
             "Class:", line-text, newline,
             [ "Comment:", quoted-string, newline ] ;
```

- `Comment`는 덧붙일 설명이 없으면 생략한다.
- 불리언 타입은 `TRUE`와 `FALSE`만 사용한다.

### 핀과 연결 설명

```ebnf
input-section = "Input(", unsigned-integer, "):", newline,
                { connection | default-value } ;

output-section = "Output(", unsigned-integer, "):", newline,
                 { connection } ;

connection = identifier, ":", endpoint, newline ;
endpoint = node-id, ".", identifier ;
default-value = identifier, "(", type-name, "):", value, newline ;
```

- `Input(n)`과 `Output(n)`의 `n`은 **해당 섹션에 기록한 항목 수**다. 최신 출력 코드 기준이며, 한 핀에 연결이 두 개면 두 항목으로 센다.
- 연결은 한 줄에 하나씩 기록한다. 동일 핀이 여러 대상에 연결되면 핀 이름을 반복한다.
- 입력 연결은 상대 노드의 출력 핀을, 출력 연결은 상대 노드의 입력 핀을 가리킨다.
- 연결이 없는 입력 핀에 기본값이 있으면 `핀이름(타입): 값`으로 기록한다.
- 항목이 없으면 `Input(0):` 또는 `Output(0):`만 남기고 `NULL`은 쓰지 않는다.

### 타입과 값

```ebnf
type-name = primitive-type | struct-type | asset-path ;

primitive-type = "Boolean" | "Integer" | "Integer64"
               | "Float" | "Double" | "Byte"
               | "String" | "Name" | "Text" | "Enum" ;

struct-type = "Vector" | "Vector2D" | "Rotator" | "Transform"
            | "LinearColor" | "Color" ;

value = boolean | number | quoted-string | enum-value | tuple ;
boolean = "TRUE" | "FALSE" ;
enum-value = identifier, { "::", identifier } ;
tuple = "(", [ value, { ",", value } ], ")" ;

number = [ "+" | "-" ], digit, { digit },
         [ ".", digit, { digit } ],
         [ ( "e" | "E" ), [ "+" | "-" ], digit, { digit } ] ;

unsigned-integer = digit, { digit } ;
positive-integer = nonzero-digit, { digit } ;
digit = "0" | nonzero-digit ;
nonzero-digit = "1" | "2" | "3" | "4" | "5"
              | "6" | "7" | "8" | "9" ;
```

기본·내장 구조체 타입명은 공백 없는 PascalCase로 적는다. 예를 들어 `Linear Color`는 `LinearColor`다. 사용자 정의 구조체는 이 규칙의 예외로, 타입 식별을 위해 객체 경로를 사용한다.

| 분류 | 타입 | 값 예시 |
|---|---|---|
| 불리언 | Boolean | `TRUE` |
| 정수 | Integer, Integer64, Byte | `10`, `10000000000`, `255` |
| 실수 | Float, Double | `1.5`, `3.14159` |
| 문자열 계열 | String, Name, Text | `"Hello"`, `"Player"`, `"문승재"` |
| 열거형 | Enum | `Walking` |
| 벡터 | Vector, Vector2D | `(0, 0, 0)`, `(0, 0)` |
| 회전 | Rotator | `(0, 90, 0)` |
| 색상 | LinearColor, Color | `(1, 1, 1, 1)`, `(255, 255, 255, 255)` |
| 복합 구조체 | Transform, 사용자 정의 구조체 | 중첩 가능한 괄호 목록 |

### 이름과 문자열

```ebnf
identifier = identifier-start, { identifier-start | digit } ;
identifier-start = "_" | ? Unicode letter ? ;
asset-path = "/", identifier, { "/", identifier }, ".", identifier ;

quoted-string = '"', { string-character | escape }, '"' ;
string-character = ? Unicode character except quote, backslash, or control character ? ;
escape = "\", ( '"' | "\" | "n" | "r" | "t" ) ;

line-text = { ? any character except CR or LF ? } ;
space = ( " " | ? tab ? ), { " " | ? tab ? } ;
newline = ? LF or CRLF ? ;
```

문법 검사 외에도 올바른 문서는 다음 조건을 만족해야 한다. 현재 플러그인이 이 조건을 모두 검증하는 것은 아니다.

- 노드의 `이름#번호`는 문서 안에서 유일해야 한다.
- 연결 대상은 실제 노드와 핀을 가리켜야 한다.
- 섹션의 항목 수와 괄호 안 숫자가 일치해야 한다.
- 값은 선언한 타입에 맞아야 한다. 예를 들어 Boolean에는 숫자를 넣을 수 없고, Vector에는 숫자 성분 세 개가 필요하다.

현재 구현은 핀 기본값을 `GetDefaultAsString()`에서 받은 그대로 출력한다. 따라서 아래 예시의 문자열 따옴표, 핀 불리언의 대문자, 구조체의 `(값, 값, ...)` 형식을 항상 보장하지 않는다. 이름은 공백만 밑줄로 바꾸므로 위 `identifier`보다 넓은 문자가 나올 수 있고, 코멘트의 따옴표·줄바꿈 이스케이프도 아직 처리하지 않는다. Transform과 사용자 정의 구조체의 성분 순서는 추가 합의가 필요하다.


## 3. 언어 예시

### 시작 이벤트에서 문자열 출력

다음은 목표 문법으로 작성한 예시이며 실제 플러그인 출력 캡처는 아니다. `BeginPlay` 이벤트가 `PrintString` 노드로 연결되고, `InString`과 `PrintToLog`에는 기본값을 지정했다. 노드 타입 이름은 이해를 돕기 위한 예시다. 현재 구현은 엔진 노드 클래스 이름을 기록한다.

```cy
Event BeginPlay#1
{
    Properties:
        Activated: TRUE
        DevOnly: FALSE
        Breakpoint: FALSE
        GraphName: EventGraph
        Class: BP_Player_C

    Input(0):

    Output(1):
        then: PrintString#2.execute
}

CallFunction PrintString#2
{
    Properties:
        Activated: TRUE
        DevOnly: FALSE
        Breakpoint: FALSE
        GraphName: EventGraph
        Class: BP_Player_C
        Comment: "게임이 시작되면 인사한다."

    Input(3):
        execute: BeginPlay#1.then
        InString(String): "Hello"
        PrintToLog(Boolean): TRUE

    Output(0):
}
```

`PrintString#2`의 입력 항목은 연결 1개와 기본값 2개이므로 `Input(3)`이다. 출력에 기록할 항목이 없어 `Output(0)`이다.

### 여러 대상에 연결된 핀

아래는 노드 내부의 출력 섹션만 발췌한 예시다. `then` 핀 하나에 두 연결이 있으므로 항목 수는 2다. 연결 순서는 기록된 순서대로 보존한다.

```cy
Output(2):
    then: TaskA#2.execute
    then: TaskB#3.execute
```

### 구조체 기본값

다음은 입력 섹션의 예시다. 구조체 값은 성분을 괄호 안에 나열한다.

```cy
Input(3):
    Location(Vector): (0, 0, 100)
    Offset(Vector2D): (10, 20)
    Tint(LinearColor): (1, 0.5, 0, 1)
```
