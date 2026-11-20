#include "Interface.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/KismetDebugUtilities.h"

// CyNode 배열 반환
// linkedTo의 각 포인터는 반환 배열 내 핀을 가리킴
TArray<CyNode> getNodeArray(UBlueprint* Blueprint)
{
    TArray<CyNode> Nodes;
    if (!IsValid(Blueprint))
    {
        UE_LOG(LogTemp, Warning, TEXT("Cyanotype: invalid Blueprint"));
        return Nodes;
    }

    // 변환된 핀 위치 기록
    struct FPinLocation
    {
        int32 NodeIndex;
        bool IsInput;
        int32 PinIndex;
    };
    TMap<const UEdGraphPin*, FPinLocation> Locations;


    // 노드 및 핀 생성 및 위치 저장
    for (const UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        if (!IsValid(Graph)) continue;

        for (const UEdGraphNode* Source : Graph->Nodes)
        {
            if (!IsValid(Source)) continue;

            // 결과 배열에 노드 추가
            const int32 Index = Nodes.Add(CyNode{});
            CyNode& Node = Nodes[Index];
            // Name: 화면 표시 이름, GUID: 노드 식별자, NodeType: 엔진 노드 클래스 이름
            Node.Name = Source->GetNodeTitle(ENodeTitleType::ListView).ToString();
            Node.GUID = Source->NodeGuid.ToString();
            Node.NodeType = Source->GetClass()->GetName();
            // 그래프, 클래스, 주석 기록
            Node.GraphName = Graph->GetName();
            Node.OwningClassName = GetNameSafe(static_cast<UClass*>(Blueprint->GeneratedClass));
            Node.Comment = Source->NodeComment;
            // 비활성 상태 isActivated 처리
            const auto State = Source->GetDesiredEnabledState();
            Node.isActivated = State != ENodeEnabledState::Disabled;
            Node.isDevOnly = State == ENodeEnabledState::DevelopmentOnly;
            // 노드 내 중단점 등록 확인
            Node.isBreakpoint = FKismetDebugUtilities::FindBreakpointForNode(
                Source, Blueprint, false) != nullptr;

            for (const UEdGraphPin* Pin : Source->Pins)
            {
                if (!Pin) continue;
                // 핀 방향에 따른 저장할 배열 선택
                const bool IsInput = Pin->Direction == EGPD_Input;
                TArray<CyPin>& Pins = IsInput ? Node.PinIn : Node.PinOut;
                // 소유 노드 이름과 핀 이름 저장
                const int32 PinIndex = Pins.Add(CyPin{ Node.Name, Pin->PinName.ToString(), nullptr });
                Locations.Add(Pin, FPinLocation{ Index, IsInput, PinIndex });
            }
        }
    }
    // 기록한 위치를 받아 해당 CyPin참조 반환
    auto GetPin = [&Nodes](const FPinLocation& Location) -> CyPin&
        {
            CyNode& Node = Nodes[Location.NodeIndex];
            return (Location.IsInput ? Node.PinIn : Node.PinOut)[Location.PinIndex];
        };

    for (const auto& Entry : Locations)
    {
        // 원본 핀, 결과 배열에서 연결을 채울 핀
        const UEdGraphPin* Source = Entry.Key;
        Cypin& Pin = GetPin(Entry.Value);
        // 공간 확보(원본 연결 수 만큼)
        Pin.linkedTo.Reserve(Source->LinkedTo.Num());
        for (const UEdGraphPin* LinkedPin : Source->LinkedTo)
        {
            // 원본 핀이 결과 배열의 어느 위치에 저장되었는지 탐색
            const FPinLocation* Target = Locations.Find(LinkedPin);
            if (!Target)
            {
                // 연결 대상을 찾지 못하면 오류 로그 및 빈 배열 반환
                UE_LOG(LogTemp, Error, TEXT("Cyanotype: target outside extracted pins for %s.%s"),
                    *Pin.OwningNodeName, * Pin.PinName);
                return {};
            }
            // 반대 CyPin의 주소를 하나 추가 (복수일 경우 반복)
            GetPin(Entry.Value).linkedTo = &GetPin(*Target);
        }
    }
    return Nodes;
}
