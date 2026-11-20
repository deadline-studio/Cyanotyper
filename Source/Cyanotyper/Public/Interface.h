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
	
	bool hasDefault;
	FString Type;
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
bool bHasSemanticChanges(TArray<CyNode>& Previous, TArray<CyNode>& Current);
CyIOStatus writeCyanotypeIR(const TArray<CyNode>& NodeArray, FString FilePath);