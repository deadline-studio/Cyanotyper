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

		// 3. Input 부분(실제 출력될 항목만 먼저 배열에 수집하는 식으로 변경)
		TArray<FString> InputLines;
		for (const CyPin& Pin : Node.PinIn) {
			// 연결된 핀이 있는지 먼저 확인하는 if문 추가
			if (!Pin.linkedTo.IsEmpty()) {
				// TArray<CyPin*>로 변경되어, 연결된 모든 핀을 순회하며 출력
				for (const CyPin* LinkedPin : Pin.linkedTo) {
					if (LinkedPin != nullptr) {
						int32 LinkedIdx = 1;
						if (int32* FoundIdx = NodeNameToIndex.Find(LinkedPin->OwningNodeName)) {
							LinkedIdx = *FoundIdx;
						}
						InputLines.Add(FString::Printf(TEXT("\t\t%s: %s#%d.%s\n"), *SanitizeName(Pin.PinName), 
							*SanitizeName(LinkedPin->OwningNodeName), LinkedIdx, *SanitizeName(LinkedPin->PinName)));
					}
				}
			}
			// 연결된 핀이 없고 기본값이 있을 때(hasDefault == true), Type과 Value 출력
			else if (Pin.hasDefault) {
				InputLines.Add(FString::Printf(TEXT("\t\t%s(%s): %s\n"), *SanitizeName(Pin.PinName), *Pin.Type, *Pin.Value));
			}
		}
		// 실제 출력될 InputLines.Num()을 표시하고 내용 기록
		OutputString += FString::Printf(TEXT("\tInput(%d):\n"), InputLines.Num());
		for (const FString& Line : InputLines) {
			OutputString += Line;
		}
		OutputString += TEXT("\n");

		// 4. Output 부분(실제 출력될 항목만 먼저 배열에 수집하는 식으로 변경)
		TArray<FString> OutputLines;
		for (const CyPin& Pin : Node.PinOut) {
			// TArray<CyPin*>로 변경되어, 연결된 모든 핀을 순회하며 출력
			for (const CyPin* LinkedPin : Pin.linkedTo) {
				if (LinkedPin != nullptr) {
					int32 LinkedIdx = 1;
					if (int32* FoundIdx = NodeNameToIndex.Find(LinkedPin->OwningNodeName)) {
						LinkedIdx = *FoundIdx;
					}
					OutputLines.Add(FString::Printf(TEXT("\t\t%s: %s#%d.%s\n"), *SanitizeName(Pin.PinName), 
						*SanitizeName(LinkedPin->OwningNodeName), LinkedIdx, *SanitizeName(LinkedPin->PinName)));
				}
			}
		}
		// 실제 출력될 OutputLines.Num()을 표시하고 내용 기록
		OutputString += FString::Printf(TEXT("\tOutput(%d):\n"), OutputLines.Num());
		for (const FString& Line : OutputLines) {
			OutputString += Line;
		}

		OutputString += TEXT("}\n\n");
	}
	// 지정한 경로에 파일 기록(성공시 Success)
	if (FFileHelper::SaveStringToFile(OutputString, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8)){
		return CyIOStatus::Sucess;
	}

	return CyIOStatus::WriteFailed;		

}