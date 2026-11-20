#include "Interface.h"

namespace
{

void AppendField(FString& Key, const FString& Value) //문자열 길이와 값을 함께 붙여 각 필드를 명확하게 구분
{
    Key += FString::FromInt(Value.Len()) + TEXT(":") + Value;
}

void AppendPins(FString& Key, const TArray<CyPin>& Pins) //핀 이름·연결 대상·핀 개수를 비교용 문자열로 만들고, 핀 순서의 영향을 없애도록 정렬
{
    TArray<FString> PinKeys;
    PinKeys.Reserve(Pins.Num());
    for (const CyPin& Pin : Pins)
    {
        FString PinKey;
        AppendField(PinKey, Pin.OwningNodeName);
        AppendField(PinKey, Pin.PinName);
        PinKey += Pin.linkedTo ? TEXT("1") : TEXT("0");
        if (Pin.linkedTo)
        {

            AppendField(PinKey, Pin.linkedTo->OwningNodeName);
            AppendField(PinKey, Pin.linkedTo->PinName);
        }
        PinKeys.Add(MoveTemp(PinKey));
    }
    PinKeys.Sort();
    AppendField(Key, FString::FromInt(PinKeys.Num()));
    for (const FString& PinKey : PinKeys)
    {
        AppendField(Key, PinKey);
    }
}

TArray<FString> MakeNodeKeys(const TArray<CyNode>& Nodes) //각 노드의 속성과 입출력 핀 정보를 비교용 문자열로 만들고, 노드 순서의 영향을 없애도록 정렬
{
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

        Key += Node.isBreakpoint ? TEXT("1") : TEXT("0");
        AppendField(Key, Node.Comment);
        AppendPins(Key, Node.PinIn);
        AppendPins(Key, Node.PinOut);

        Keys.Add(MoveTemp(Key));
    }
    Keys.Sort();
    return Keys;
}
}

bool bHasSemanticChanges(TArray<CyNode>& Previous, TArray<CyNode>& Current) //이전·현재 노드 배열을 위 방식으로 변환해 비교하고, 같으면 false, 다르면 true를 반환
{

    return MakeNodeKeys(Previous) != MakeNodeKeys(Current);
}
