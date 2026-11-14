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

typedef struct
{
	FString OwningNodeName;
	FString PinName;
	CyPin* linkedTo;
} CyPin;

typedef struct 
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
} CyNode;

TArray<CyNode> getNodeArray(UBlueprint* Blueprint);
bool bHasSemanticChanges(TArray<CyNode>& Previous, TArray<CyNode>& Current);
CyIOStatus writeCyanotypeIR(const TArray<CyNode>& NodeArray, FString FilePath);