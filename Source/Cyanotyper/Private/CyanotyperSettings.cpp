#include "CyanotyperSettings.h"
#include "Cyanotyper.h"
#include "Misc/Paths.h"

#if WITH_EDITOR
#include "DetailLayoutBuilder.h"
#include "DetailCategoryBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailCustomization.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "PropertyEditorModule.h"
#endif

UCyanotyperSettings::UCyanotyperSettings()
{
	OutputDirectory.Path = TEXT("Cyanotypes");
	bEnableAutoSync = true;
}

FString UCyanotyperSettings::GetResolvedOutputDirectory() const
{
	if (OutputDirectory.Path.IsEmpty())
	{
		return FPaths::Combine(FPaths::ProjectDir(), TEXT("Cyanotypes"));
	}

	if (FPaths::IsRelative(OutputDirectory.Path))
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), OutputDirectory.Path));
	}

	return OutputDirectory.Path;
}

#if WITH_EDITOR
void UCyanotyperSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName MemberPropertyName = PropertyChangedEvent.MemberProperty
		? PropertyChangedEvent.MemberProperty->GetFName()
		: NAME_None;

	if (FModuleManager::Get().IsModuleLoaded("Cyanotyper"))
	{
		FCyanotyperModule& Module = FModuleManager::GetModuleChecked<FCyanotyperModule>("Cyanotyper");

		// 출력 폴더가 변경된 경우
		if (MemberPropertyName == GET_MEMBER_NAME_CHECKED(UCyanotyperSettings, OutputDirectory))
		{
			Module.SetSavePath(GetResolvedOutputDirectory());
		}
		// 자동 동기화 체크박스가 변경된 경우
		else if (MemberPropertyName == GET_MEMBER_NAME_CHECKED(UCyanotyperSettings, bEnableAutoSync))
		{
			Module.SetAutoSyncEnabled(bEnableAutoSync);
		}
	}
}

// Project Settings 화면에 'Refresh All Blueprints' 버튼을 추가하는 함수
class FCyanotyperSettingsCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance()
	{
		return MakeShareable(new FCyanotyperSettingsCustomization());
	}

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override
	{
		// 'Sync' 카테고리에 버튼 행 추가
		IDetailCategoryBuilder& SyncCategory = DetailBuilder.EditCategory("Sync");

		SyncCategory.AddCustomRow(FText::FromString(TEXT("Refresh All")))
			.NameContent()
			[
				SNew(STextBlock)
					.Text(FText::FromString(TEXT("Refresh All Blueprints")))
					.ToolTipText(FText::FromString(TEXT("블루프린트 내용을 최신화")))
					.Font(IDetailLayoutBuilder::GetDetailFont())
			]
			.ValueContent()
			[
				SNew(SButton)
					.Text(FText::FromString(TEXT("Refresh All Blueprints")))
					.ToolTipText(FText::FromString(TEXT("캐시를 초기화하고 프로젝트의 모든 블루프린트를 .cy 파일로 다시 출력합니다.")))
					.OnClicked_Lambda([]() -> FReply
						{
							if (FModuleManager::Get().IsModuleLoaded("Cyanotyper"))
							{
								FCyanotyperModule& Module = FModuleManager::GetModuleChecked<FCyanotyperModule>("Cyanotyper");
								Module.RefreshAllBlueprints();
							}
							return FReply::Handled();
						})
			];
	}
};

// 모듈에서 호출할 UI 등록/해제 함수
void RegisterCyanotyperSettingsCustomization()
{
	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.RegisterCustomClassLayout(
			UCyanotyperSettings::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FCyanotyperSettingsCustomization::MakeInstance)
		);
	}
}

void UnregisterCyanotyperSettingsCustomization()
{
	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.UnregisterCustomClassLayout(UCyanotyperSettings::StaticClass()->GetFName());
	}
}
#endif