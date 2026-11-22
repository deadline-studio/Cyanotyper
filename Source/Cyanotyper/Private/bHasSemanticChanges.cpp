#include "Interface.h"

namespace
{

// 이름이나 값에 구분자가 포함되어도 서로 다른 필드 조합이 같은 키가 되지 않도록 길이를 함께 기록
void AppendField(FString& Key, const FString& Value)
{
    Key += FString::FromInt(Value.Len()) + TEXT(":") + Value;
}

// 포인터가 가리키는 내용을 읽기 전에 현재 스냅샷 소유 여부를 확인
// 다른 스냅샷을 가리키는 얕은 복사도 비교 가능한 입력으로 취급하지 않음
bool HasExternalLinks(const TArray<CyNode>& Nodes)
{
    TSet<const CyPin*> OwnedPins;
    for (const CyNode& Node : Nodes)
    {
        for (const CyPin& Pin : Node.PinIn) OwnedPins.Add(&Pin);
        for (const CyPin& Pin : Node.PinOut) OwnedPins.Add(&Pin);
    }
    for (const CyPin* Pin : OwnedPins)
    {
        for (const CyPin* Target : Pin->linkedTo)
        {
            if (Target && !OwnedPins.Contains(Target)) return true;
        }
    }
    return false;
}

// 같은 이름의 핀이 다른 그래프나 클래스에도 있을 수 있으므로 연결 대상의 소속과 방향까지 기록
// 포인터는 현재 스냅샷에서 대상을 찾는 용도로만 사용하고, 비교에는 이 식별 정보를 사용
void IndexPins(TMap<const CyPin*, FString>& EndpointKeys, const CyNode& Node,
    const TArray<CyPin>& Pins, bool bInput)
{
    for (const CyPin& Pin : Pins)
    {
        FString EndpointKey;
        AppendField(EndpointKey, Node.OwningClassName);
        AppendField(EndpointKey, Node.GraphName);
        AppendField(EndpointKey, Node.Name);
        AppendField(EndpointKey, Pin.OwningNodeName);
        AppendField(EndpointKey, Pin.PinName);
        EndpointKey += bInput ? TEXT("I") : TEXT("O");
        EndpointKeys.Add(&Pin, MoveTemp(EndpointKey));
    }
}

void AppendPins(FString& Key, const TArray<CyPin>& Pins,
    const TMap<const CyPin*, FString>& EndpointKeys)
{
    TArray<FString> PinKeys;
    PinKeys.Reserve(Pins.Num());
    for (const CyPin& Pin : Pins)
    {
        FString PinKey;
        AppendField(PinKey, Pin.OwningNodeName);
        AppendField(PinKey, Pin.PinName);
        // 연결이 그대로여도 타입이나 기본값이 바뀌면 감지한다.
        // 세부 타입 정보는 getNodeArray()가 Type에 담아 주어야 하며 여기서는 문자열 전체를 비교
        AppendField(PinKey, Pin.Type);
        // 기본값 없음과 빈 문자열 기본값을 구분한다. 기본값이 없을 때 남아 있는 Value는 비교X
        PinKey += Pin.hasDefault ? TEXT("1") : TEXT("0");
        if (Pin.hasDefault)
        {
            AppendField(PinKey, Pin.Value);
        }
        AppendField(PinKey, FString::FromInt(Pin.linkedTo.Num()));

        // 단일 연결에서 다중 연결로 바뀐 인터페이스에 맞춰 모든 연결을 기록
        // 순서 변경도 변경으로 판단하므로 연결 목록은 정렬하지 않음
        for (const CyPin* LinkedPin : Pin.linkedTo)
        {
            // null 항목도 위치와 개수를 보존하되 역참조하지 않음
            PinKey += LinkedPin ? TEXT("1") : TEXT("0");
            if (LinkedPin)
            {
                const FString* EndpointKey = EndpointKeys.Find(LinkedPin);
                // 진입점에서 소유 여부를 검증했으므로 대상의 내용을 역참조할 필요가 없음
                check(EndpointKey);
                AppendField(PinKey, *EndpointKey);
            }
        }
        PinKeys.Add(MoveTemp(PinKey));
    }
    // 핀 배열의 저장 순서만 바뀐 경우는 무시한다. 중복 항목은 제거하지 않아 개수 변화도 감지
    // 대소문자만 다른 키도 일정한 순서로 정렬해야 아래의 대소문자 구분 비교와 일치
    PinKeys.Sort([](const FString& Left, const FString& Right)
    {
        return Left.Compare(Right, ESearchCase::CaseSensitive) < 0;
    });
    AppendField(Key, FString::FromInt(PinKeys.Num()));
    for (const FString& PinKey : PinKeys)
    {
        AppendField(Key, PinKey);
    }
}

TArray<FString> MakeNodeKeys(const TArray<CyNode>& Nodes)
{
    // getNodeArray()를 각각 호출하면 핀 주소가 달라진다. 각 스냅샷의 주소를 소속 정보로 변환해 비교
    TMap<const CyPin*, FString> EndpointKeys;
    for (const CyNode& Node : Nodes)
    {
        IndexPins(EndpointKeys, Node, Node.PinIn, true);
        IndexPins(EndpointKeys, Node, Node.PinOut, false);
    }

    TArray<FString> Keys;
    Keys.Reserve(Nodes.Num());
    for (const CyNode& Node : Nodes)
    {
        FString Key;
        AppendField(Key, Node.Name);
        AppendField(Key, Node.NodeType);
        AppendField(Key, Node.GraphName);
        AppendField(Key, Node.OwningClassName);
        Key += Node.isActivated ? TEXT("1") : TEXT("0");
        Key += Node.isDevOnly ? TEXT("1") : TEXT("0");

        // 실행 로직 외에도 최종 IR에 포함되는 중단점과 코멘트가 바뀌면 파일 동기화가 필요
        Key += Node.isBreakpoint ? TEXT("1") : TEXT("0");
        AppendField(Key, Node.Comment);
        AppendPins(Key, Node.PinIn, EndpointKeys);
        AppendPins(Key, Node.PinOut, EndpointKeys);

        // GUID는 비교에서 제외한다. 현재 정책은 노드 이름과 소속을 식별 정보로 사용
        Keys.Add(MoveTemp(Key));
    }
    // 노드 배열의 나열 순서는 무시하며 원본 배열은 수정하지 않음
    Keys.Sort([](const FString& Left, const FString& Right)
    {
        return Left.Compare(Right, ESearchCase::CaseSensitive) < 0;
    });
    return Keys;
}
}

bool bHasSemanticChanges(TArray<CyNode>& Previous, TArray<CyNode>& Current)
{
    // 노드 개수가 다르면 키 생성과 정렬 없이 변경으로 판단
    if (Previous.Num() != Current.Num())
    {
        return true;
    }

    // bool 인터페이스에는 오류 상태가 없으므로 비교 불가능한 연결은 보수적으로 변경으로 반환
    // 잘못된 입력을 복구하거나 이후 출력 함수의 안전성을 보장하는 처리는 아님
    if (HasExternalLinks(Previous) || HasExternalLinks(Current))
    {
        return true;
    }

    // 비교용 복사본을 만들어 호출자가 보관한 노드/핀 순서와 연결을 그대로 유지
    const TArray<FString> PreviousKeys = MakeNodeKeys(Previous);
    const TArray<FString> CurrentKeys = MakeNodeKeys(Current);
    for (int32 Index = 0; Index < PreviousKeys.Num(); ++Index)
    {
        // FString의 기본 비교는 대소문자를 무시하므로 명시적으로 구분
        // 예를 들어 문자열 기본값 "hello"와 "HELLO"의 변경이 누락되지 않게함
        if (!PreviousKeys[Index].Equals(CurrentKeys[Index], ESearchCase::CaseSensitive))
        {
            return true;
        }
    }
    return false;
}
