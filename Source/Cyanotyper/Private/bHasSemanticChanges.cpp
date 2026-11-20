#include "Interface.h"

namespace
{

void AppendField(FString& Key, const FString& Value)
{
    Key += FString::FromInt(Value.Len()) + TEXT(":") + Value;
}

void AppendPins(FString& Key, const TArray<CyPin>& Pins)
{
    TArray<FString> PinKeys;
    PinKeys.Reserve(Pins.Num());
    for (const CyPin& Pin : Pins)
    {
        FString PinKey;
        AppendField(PinKey, Pin.OwningNodeName);
        AppendField(PinKey, Pin.PinName);
        AppendField(PinKey, FString::FromInt(Pin.linkedTo.Num()));

        for (const CyPin* LinkedPin : Pin.linkedTo)
        {
            PinKey += LinkedPin ? TEXT("1") : TEXT("0");
            if (LinkedPin)
            {
                AppendField(PinKey, LinkedPin->OwningNodeName);
                AppendField(PinKey, LinkedPin->PinName);
            }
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

TArray<FString> MakeNodeKeys(const TArray<CyNode>& Nodes)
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

bool bHasSemanticChanges(TArray<CyNode>& Previous, TArray<CyNode>& Current)
{

    return MakeNodeKeys(Previous) != MakeNodeKeys(Current);
}
