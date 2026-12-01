#pragma once

#include "CoreMinimal.h"
#include "Engine/Blueprint.h"

enum class CyIOStatus: int
{
	Sucess,
	FileOpenFailed,
	WriteFailed,
	InvalidBlueprint
};

struct CyPin
{
	FString OwningNodeName;
	FString PinName;
	TArray<CyPin*> linkedTo;
	
    // 기본값이 있는지. 없으면 False.
	bool hasDefault;
    // 타입을 기록함. 중간에 공백이 있으면 공백 제거하고 PascalCase로. 
    // 예) Linear Color -> LinearColor 등
	FString Type;
    // 기본값을 기록함. 구조체 타입의 경우 (1, 2, 3) 식으로 기록함.
    // 예) Vector -> (0, 0, 0), Vector2D -> (0, 0), LinearColor -> (0, 0, 0, 0) 등등
	FString Value;
};

struct CyNode
{
	FString Name;
	FString NodeType;
	FString GUID;

	bool isActivated;
	bool isDevOnly;
	bool isBreakpoint;
	FString GraphName;
	FString OwningClassName;
	FString Comment;

	TArray<CyPin> PinIn;
	TArray<CyPin> PinOut;
};

TArray<CyNode> getNodeArray(UBlueprint* Blueprint);
TArray<CyNode> getNodeArray(UBlueprint* Blueprint, bool& bSuccess); // 추출 성공 여부도 전달
bool bHasSemanticChanges(TArray<CyNode>& Previous, TArray<CyNode>& Current);
CyIOStatus writeCyanotypeIR(const TArray<CyNode>& NodeArray, FString FilePath);