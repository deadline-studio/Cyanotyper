#include "Cyanotyper.h"

#define LOCTEXT_NAMESPACE "FCyanotyperModule"

void FCyanotyperModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
    SavePath = FPaths::Combine(
        FPaths::ProjectDir(),
        TEXT("Cyanotypes")
    );

    FAssetRegistryModule& RegistryModule =
        FModuleManager::LoadModuleChecked<FAssetRegistryModule>(
            "AssetRegistry"
        );

    IAssetRegistry& Registry = RegistryModule.Get();

    // 블루프린트 전체 스캔 +저장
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
    UPackage::PackageSavedWithContextEvent.Remove(
        PackageSavedHandle
    );

    PackageSavedHandle.Reset();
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

        TArray<CyNode> NodeArray = getNodeArray(Blueprint);

        // 파일에 초기 스캔한 블루프린트 반영
        FString FilePath = FPaths::Combine(
            SavePath,
            Blueprint->GetName()
        );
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

    // 에셋 저장시 호출되는 핸들러 등록
    PackageSavedHandle = UPackage::PackageSavedWithContextEvent.AddRaw(
        this,
        &FCyanotyperModule::OnPackageSaved
    );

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

    TArray<CyNode> NewSnapshot = getNodeArray(Blueprint);
    if (TArray<CyNode>* OldSnapshot = BlueprintCache.Find(PackageName))
    {
        if (!bHasSemanticChanges(*OldSnapshot, NewSnapshot)) 
            return;
    }
    
    UE_LOG(LogTemp, Log, TEXT("[Cyanotyper Sync] %s change detected. Synchronizing..."),
        *Blueprint->GetName());
    FString FilePath = FPaths::Combine(
        SavePath,
        Blueprint->GetName()
    );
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

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FCyanotyperModule, Cyanotyper)