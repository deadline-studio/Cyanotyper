// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Blueprint.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/ObjectSaveContext.h"
#include "Misc/Paths.h"

#include "Interface.h"
#include "Modules/ModuleManager.h"


class FCyanotyperModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	void ProcessInitialBlueprints();
	void OnPackageSaved(
		const FString& PackageFileName,
		UPackage* Package,
		FObjectPostSaveContext SaveContext
	);
	void SetSavePath(const FString& NewPath); // 저장 폴더 변경
	void SetAutoSyncEnabled(bool bEnable); // 동기화 중단 or 재개
	void RefreshAllBlueprints(); // 블루프린트 전체 새로고침

private:
	FString SavePath;
	FDelegateHandle FilesLoadedHandle;
	FDelegateHandle PackageSavedHandle;
	TMap<FName, TArray<CyNode>> BlueprintCache;
	bool bAutoSyncEnabled = true;
};

