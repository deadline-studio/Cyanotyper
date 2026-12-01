#include "Cyanotyper.h"
#include "CyanotyperSettings.h"

#define LOCTEXT_NAMESPACE "FCyanotyperModule"

// CyanotyperSettings.cpp에 정의된 Project Settings 버튼 UI 등록/해제 함수 선언
#if WITH_EDITOR
void RegisterCyanotyperSettingsCustomization();
void UnregisterCyanotyperSettingsCustomization();
#endif

namespace
{
    FString GetIRFilePath(const FString& Directory, const UBlueprint* Blueprint)
    {
        // 예: /Game/Player/BP_Status → 출력폴더/Game/Player/BP_Status.cy
        FString RelativePath = Blueprint->GetPackage()->GetName();
        RelativePath.RemoveFromStart(TEXT("/"));
        return FPaths::Combine(Directory, RelativePath + TEXT(".cy"));
    }
}

void FCyanotyperModule::StartupModule()
{
	// Project Settings(DefaultEditor.ini)에서 초기값 로드
    const UCyanotyperSettings* Settings = GetDefault<UCyanotyperSettings>();
    SavePath = Settings->GetResolvedOutputDirectory();
    bAutoSyncEnabled = Settings->bEnableAutoSync;

    // Project Settings 화면에 'Refresh All Blueprints' 버튼 UI 등록
#if WITH_EDITOR
    RegisterCyanotyperSettingsCustomization();
#endif

    // Auto Sync가 켜져 있을 때만 에디터 시작 시 블루프린트 초기 스캔 및 갱신 수행
    if (!bAutoSyncEnabled)
    {
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Init] Auto sync is disabled. Skipping initial Blueprint scan."));
        return;
    }

    FAssetRegistryModule& RegistryModule =
        FModuleManager::LoadModuleChecked<FAssetRegistryModule>(
            "AssetRegistry"
        );

    IAssetRegistry& Registry = RegistryModule.Get();

    // 블루프린트 전체 스캔 + 저장
    if (Registry.IsLoadingAssets())
    {
        FilesLoadedHandle = Registry.OnFilesLoaded().AddRaw(
            this,
            &FCyanotyperModule::ProcessInitialBlueprints
        );
    }
    else
    {
        ProcessInitialBlueprints();
    }
}

void FCyanotyperModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

    // Project Settings UI 
#if WITH_EDITOR
    UnregisterCyanotyperSettingsCustomization();
#endif

    // 로딩 핸들러 해제
    if (FModuleManager::Get().IsModuleLoaded("AssetRegistry"))
    {
        FAssetRegistryModule& RegistryModule =
            FModuleManager::GetModuleChecked<FAssetRegistryModule>(
                "AssetRegistry"
            );

        RegistryModule.Get().OnFilesLoaded().Remove(
            FilesLoadedHandle
        );
    }

    FilesLoadedHandle.Reset();

    // 에셋 저장시 호출되는 핸들러 해제
    if (PackageSavedHandle.IsValid())
    {
        UPackage::PackageSavedWithContextEvent.Remove(
            PackageSavedHandle
        );
        PackageSavedHandle.Reset();
    }
}

void FCyanotyperModule::ProcessInitialBlueprints()
{
    FAssetRegistryModule& RegistryModule =
        FModuleManager::LoadModuleChecked<FAssetRegistryModule>(
            "AssetRegistry"
        );

    IAssetRegistry& Registry = RegistryModule.Get();

    TArray<FAssetData> BlueprintAssets;

    Registry.GetAssetsByClass(
        UBlueprint::StaticClass()->GetClassPathName(),
        BlueprintAssets,
        true
    );

    UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Init] Found %d Blueprints."),
        BlueprintAssets.Num());

    UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Init] Caching Blueprints..."));

    for (const FAssetData& AssetData : BlueprintAssets)
    {
        UBlueprint* Blueprint = Cast<UBlueprint>(AssetData.GetAsset());

        if (!IsValid(Blueprint)) 
            continue;

        bool bSuccess;
        TArray<CyNode> NodeArray = getNodeArray(Blueprint, bSuccess);
        if (!bSuccess)
        {
            continue; // 이 에셋만 건너뛰고 다음 블루프린트 처리
        }

        FString FilePath = GetIRFilePath(SavePath, Blueprint);
        CyIOStatus IOStatus = writeCyanotypeIR(NodeArray, FilePath);

        switch (IOStatus)
        {
        case CyIOStatus::Sucess:
            BlueprintCache.Add(Blueprint->GetPackage()->GetFName(), MoveTemp(NodeArray)); // 블루프린트 캐싱
            continue;
            break;
        case CyIOStatus::FileOpenFailed:
            UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Init] Cannot open Blueprint %s"), *Blueprint->GetName());
            break;
        case CyIOStatus::WriteFailed:
            UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Init] Cannot write Blueprint %s"), *Blueprint->GetName());
            break;
        case CyIOStatus::InvalidBlueprint:
            UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Init] Invalid Blueprint %s"), *Blueprint->GetName());
            break;
        default:
            break;
        }

    }

    UE_LOG(LogTemp, Log,
        TEXT("[Cyanotyper Init] Initial scan completed. %d Blueprints processed."),
        BlueprintCache.Num());

    // 설정값에 따라 에셋 저장 핸들러 등록/해제 처리 (중복 등록 방지)
    SetAutoSyncEnabled(bAutoSyncEnabled);

    Registry.OnFilesLoaded().Remove(FilesLoadedHandle);
    FilesLoadedHandle.Reset();
}

void FCyanotyperModule::OnPackageSaved(
    const FString& PackageFileName,
    UPackage* Package,
    FObjectPostSaveContext SaveContext
)
{
    if (!Package) 
        return;

    UBlueprint* Blueprint = nullptr;

    ForEachObjectWithPackage(
        Package,
        [&Blueprint](UObject* Object)
        {
            if (UBlueprint* CastedObject = Cast<UBlueprint>(Object))
            {
                Blueprint = CastedObject;
                return false;
            }

            return true;
        },
        false
    );

    if (!IsValid(Blueprint)) 
        return;

    const FName PackageName = Blueprint->GetPackage()->GetFName();

    bool bSuccess;
    TArray<CyNode> NewSnapshot = getNodeArray(Blueprint, bSuccess);
    if (!bSuccess)
    {
        return; // 추출 실패 시 기존 .cy 파일 보존
    }
    if (TArray<CyNode>* OldSnapshot = BlueprintCache.Find(PackageName))
    {
        if (!bHasSemanticChanges(*OldSnapshot, NewSnapshot)) 
            return;
    }
    
    UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] %s change detected. Synchronizing..."),
        *Blueprint->GetName());
    FString FilePath = GetIRFilePath(SavePath, Blueprint);
    CyIOStatus IOStatus = writeCyanotypeIR(NewSnapshot, FilePath);

    switch (IOStatus)
    {
    case CyIOStatus::Sucess:
        BlueprintCache.Add(PackageName, MoveTemp(NewSnapshot));
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] Synced %s"),
            *Blueprint->GetName());
        break;
    case CyIOStatus::FileOpenFailed:
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] Cannot open Blueprint %s"), *Blueprint->GetName());
        break;
    case CyIOStatus::WriteFailed:
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] Cannot write Blueprint %s"), *Blueprint->GetName());
        break;
    case CyIOStatus::InvalidBlueprint:
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] Invalid Blueprint %s"), *Blueprint->GetName());
        break;
    default:
        break;
    }
}

// 출력 폴더 변경
void FCyanotyperModule::SetSavePath(const FString& NewPath)
{
    if (NewPath.IsEmpty())
    {
        return;
    }

    SavePath = NewPath;
    UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Settings] SavePath updated to: %s"), *SavePath);
}

// 자동 동기화 체크박스 상태에 따른 핸들러 등록/해제
void FCyanotyperModule::SetAutoSyncEnabled(bool bEnable)
{
    bAutoSyncEnabled = bEnable;

    if (bAutoSyncEnabled == PackageSavedHandle.IsValid())
        return;

    if (bAutoSyncEnabled)
    {
        PackageSavedHandle = UPackage::PackageSavedWithContextEvent.AddRaw(
            this,
            &FCyanotyperModule::OnPackageSaved
        );
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] Auto sync resumed."));
    }
    else
    {
        UPackage::PackageSavedWithContextEvent.Remove(PackageSavedHandle);
        PackageSavedHandle.Reset();
        UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] Auto sync paused."));
    }
}

// 'Refresh All Blueprints' 버튼 클릭 시 전체 블루프린트 재스캔 및 출력
void FCyanotyperModule::RefreshAllBlueprints()
{
    UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Refresh] Refreshing all Blueprints..."));

    const UCyanotyperSettings* Settings = GetDefault<UCyanotyperSettings>();
    SavePath = Settings->GetResolvedOutputDirectory();

    BlueprintCache.Empty();
    ProcessInitialBlueprints();
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FCyanotyperModule, Cyanotyper)