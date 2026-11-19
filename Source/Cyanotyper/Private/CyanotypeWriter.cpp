#include "Cyanotyper.h"
#include "Interface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

CyIOStatus writeCyanotypeIR(const TArray<CyNode>& NodeArray, FString FilePath){
	
	//노드 배열 비어있다면 에러 상태 반환
	if (NodeArray.IsEmpty()){
		return CyIOStatus::InvalidBlueprint;
	}

	//FilePath에 확장자가 없을때에는, 기본 확장자를 .cy로 설정
	if (FPaths::GetExtension(FilePath).IsEmpty()){
		FilePath += TEXT(".cy");
	}

	//bool값을 받아서 TEXT("TRUE") 혹은 TEXT("FALSE")로 변환하는 함수
	auto GetBoolText = [](bool bValue) -> const TCHAR* {
		if (bValue) {
			return TEXT("TRUE");
		}
		return TEXT("FALSE");
	};

	// 문자열 내의 공백을 언더바(_)로 치환하는 함수
	auto SanitizeName = [](const FString& InName) -> FString {
		return InName.Replace(TEXT(" "), TEXT("_"));
	};

	//노드 이름인 FString을 키, 노드 순번을 int32로 저장하는 맵

	TMap<FString, int32> NodeNameToIndex;
	for (int32 i = 0; i < NodeArray.Num(); ++i) {
		if (!NodeNameToIndex.Contains(NodeArray[i].Name)) {
			NodeNameToIndex.Add(NodeArray[i].Name, i + 1);
		}
	}

	//파일에 기록할 텍스트를 담을 OutputString의 메모리를 확보함
	FString OutputString = TEXT("");
	OutputString.Reserve(NodeArray.Num() * 512);


	//노드 기본 정보 및 Properties 기록
	//활성화 여부, 개발자 전용 여부, 브레이크포인트 여부, 속한 그래프 이름, 클래스 이름 포함

	for (int32 i = 0; i < NodeArray.Num(); ++i) {
		const CyNode& Node = NodeArray[i];
		int32 NodeNumber = i + 1;

		// 1. 노드 선언 부분 (공백을 언더바로 채움)
		OutputString += FString::Printf(TEXT("%s %s#%d\n{\n"), *Node.NodeType, *SanitizeName(Node.Name), NodeNumber);

		// 2. Properties 부분
		OutputString += TEXT("\tProperties:\n");
		OutputString += FString::Printf(TEXT("\t\tActivated: %s\n"), GetBoolText(Node.isActivated));
		OutputString += FString::Printf(TEXT("\t\tDevOnly: %s\n"), GetBoolText(Node.isDevOnly));
		OutputString += FString::Printf(TEXT("\t\tBreakpoint: %s\n"), GetBoolText(Node.isBreakpoint));
		OutputString += FString::Printf(TEXT("\t\tGraphName: %s\n"), *Node.GraphName);
		OutputString += FString::Printf(TEXT("\t\tClass: %s\n"), *Node.OwningClassName);

		//노드에 작성된 주석이 있으면 기록
		if (!Node.Comment.IsEmpty()){
			OutputString += FString::Printf(TEXT("\t\tComment: \"%s\"\n"), *Node.Comment);
		}
		OutputString += TEXT("\n");

		// 3. Input 부분(linkedTo를 통해 현재 핀이 다른 노드의 핀과 연결되어 있으면
		// 연결된 상대방 노드의 이름, 인덱스를 찾아서 나타냄)
		// 실제로 연결된 Input 핀의 갯수를 먼저 계산함
		int32 ConnectedInCount = 0;
		for (const CyPin& Pin : Node.PinIn) {
			if (Pin.linkedTo) {
				ConnectedInCount++;
			}
		}
		
		OutputString += FString::Printf(TEXT("\tInput(%d):\n"), ConnectedInCount);
		for (const CyPin& Pin : Node.PinIn) {
			if (Pin.linkedTo) {
				int32 LinkedIdx = 1;
				if (int32* FoundIdx = NodeNameToIndex.Find(Pin.linkedTo->OwningNodeName)) {
					LinkedIdx = *FoundIdx;
				}
				OutputString += FString::Printf(TEXT("\t\t%s: %s#%d.%s\n"), *SanitizeName(Pin.PinName), *SanitizeName(Pin.linkedTo->OwningNodeName), LinkedIdx, *SanitizeName(Pin.linkedTo->PinName));
			}
		}
		OutputString += TEXT("\n");

		// 4. Output 부분(linkedTo를 통해 현재 핀이 다른 노드의 핀과 연결되어 있으면
		// 연결된 상대방 노드의 이름, 인덱스를 찾아서 나타냄)
		// 실제로 연결된 Output 핀의 갯수를 먼저 계산
		int32 ConnectedOutCount = 0;
		for (const CyPin& Pin : Node.PinOut) {
			if (Pin.linkedTo) {
				ConnectedOutCount++;
			}
		}

		OutputString += FString::Printf(TEXT("\tOutput(%d):\n"), ConnectedOutCount);
		for (const CyPin& Pin : Node.PinOut){
			if (Pin.linkedTo){
				int32 LinkedIdx = 1;
				if (int32* FoundIdx = NodeNameToIndex.Find(Pin.linkedTo->OwningNodeName)){
					LinkedIdx = *FoundIdx;
				}
				OutputString += FString::Printf(TEXT("\t\t%s: %s#%d.%s\n"), *SanitizeName(Pin.PinName), *SanitizeName(Pin.linkedTo->OwningNodeName), LinkedIdx, *SanitizeName(Pin.linkedTo->PinName));
			}
		}

		OutputString += TEXT("}\n\n");
	}
	// 지정한 경로에 파일 기록(성공시 Success)
	if (FFileHelper::SaveStringToFile(OutputString, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8)){
		return CyIOStatus::Sucess;
	}

	return CyIOStatus::WriteFailed;		

}