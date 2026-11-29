#include "Interface.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/KismetDebugUtilities.h"
// (추가) 핀 타입, 사용자 정의 구조체 판별 용 헤더
#include "EdGraphSchema_K2.h"
#include "StructUtils/UserDefinedStruct.h"
#include "UObject/Class.h"

namespace
{
    // 핀 IR 타입명 반환
    FString GetSupportedPinType(const FEdGraphPinType& Type)
    {
        if (Type.IsContainer()) return {};

        using K2 = UEdGraphSchema_K2;
        const FName Category = Type.PinCategory;
        const UObject* Subtype = Type.PinSubCategoryObject.Get();
        if (Category == K2::PC_Enum || (Category == K2::PC_Byte && Cast<UEnum>(Subtype)))
            return TEXT("Enum");

        const FName Kind = Category == K2::PC_Real ? Type.PinSubCategory : Category;
        if (Kind == K2::PC_Float)   return TEXT("Float");
        if (Kind == K2::PC_Double)  return TEXT("Double");
        if (Category == K2::PC_Boolean) return TEXT("Boolean");
        if (Category == K2::PC_Int)     return TEXT("Integer");
        if (Category == K2::PC_Int64)   return TEXT("Integer64");
        if (Category == K2::PC_Byte)    return TEXT("Byte");
        if (Category == K2::PC_String)  return TEXT("String");
        if (Category == K2::PC_Name)    return TEXT("Name");
        if (Category == K2::PC_Text)    return TEXT("Text");

        if (Category != K2::PC_Struct) return {};
        const UScriptStruct* Struct = Cast<UScriptStruct>(Subtype);
        if (!Struct) return {};

        // (추가) 구조체 구분을 위한 경로 기록
        if (Struct->IsA<UUserDefinedStruct>()) return Struct->GetPathName();
        if (Struct == TBaseStructure<FVector>::Get())      return TEXT("Vector");
        if (Struct == TBaseStructure<FVector2D>::Get())    return TEXT("Vector2D");
        if (Struct == TBaseStructure<FRotator>::Get())     return TEXT("Rotator");
        if (Struct == TBaseStructure<FTransform>::Get())   return TEXT("Transform");
        if (Struct == TBaseStructure<FLinearColor>::Get()) return TEXT("LinearColor");
        if (Struct == TBaseStructure<FColor>::Get())       return TEXT("Color");
        return {};
    }
}

// CyNode 배열 반환
// linkedTo의 각 포인터는 반환 배열 내 핀을 가리킴
TArray<CyNode> getNodeArray(UBlueprint* Blueprint)
{
    bool bSuccess;
    return getNodeArray(Blueprint, bSuccess); // 기존 호출 방식 유지
}

TArray<CyNode> getNodeArray(UBlueprint* Blueprint, bool& bSuccess)
{
    bSuccess = false; // 중간에 반환하면 추출 실패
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
                // (삭제) 기존 소유 노드 이름과 핀 이름 저장
                // (추가) 타입 기록, 기본값 사용 여부 판단 및 저장
                // 저장할 배열 선택
                const int32 PinIndex = Pins.Add(CyPin{});
                CyPin& Result = Pins[PinIndex];
                Result.OwningNodeName = Node.Name;
                Result.PinName = Pin->PinName.ToString();
                Result.Type = GetSupportedPinType(Pin->PinType);

                // 분할한 구조체는 자식 핀마다 판단
                Result.hasDefault = IsInput && !Result.Type.IsEmpty()
                    && Pin->LinkedTo.IsEmpty() && Pin->SubPins.IsEmpty() && !Pin->bDefaultValueIsIgnored;
                if (Result.hasDefault)
                {
                    // 빈 문자열을 유효한 기본값으로 판단
                    Result.Value = Pin->GetDefaultAsString();
                }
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
        CyPin& Pin = GetPin(Entry.Value);
        // 공간 확보(원본 연결 수 만큼) + Pin 대문자 변경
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
            // 반대 CyPin의 주소를 하나 추가 (복수일 경우 반복) / 배열 대입 오류 해결
            Pin.linkedTo.Add(&GetPin(*Target));
        }
    }
    bSuccess = true; // 노드가 0개여도 끝까지 추출했으면 성공
    return Nodes;
}