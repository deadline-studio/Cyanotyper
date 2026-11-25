#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CyanotyperSettings.generated.h"

/*
 변경 사항은 Config/DefaultEditor.ini 에 자동 저장 및 로드됨
 */
UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "Cyanotyper"))
class CYANOTYPER_API UCyanotyperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UCyanotyperSettings();

	// 1. 저장 경로 선택 UI ('...' 폴더 탐색 버튼 자동 생성)
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (DisplayName = "Output Directory"))
	FDirectoryPath OutputDirectory;

	// 2. 자동 동기화 활성화/비활성화 체크박스
	UPROPERTY(Config, EditAnywhere, Category = "Sync", meta = (DisplayName = "Enable Auto Sync"))
	bool bEnableAutoSync = true;

	// 설정된 경로를 실제 절대 경로로 변환해 반환
	FString GetResolvedOutputDirectory() const;

	// Project Settings 좌측 메뉴에서 'Plugins' 카테고리 아래에 표시
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

#if WITH_EDITOR
	// UI에서 값을 변경할 때 모듈에 반영
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};