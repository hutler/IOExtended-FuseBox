#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "IOExtendedTrace.h"
#include "IOVariables.h"
#include "SwitchLampActors.h"
#include "Components/PointLightComponent.h"
#include "Components/LineBatchComponent.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "InputKeyEventArgs.h"
#include "Tests/AutomationEditorCommon.h"
#include "Widgets/Docking/SDockTab.h"

namespace
{
void SavePixels(FAutomationTestBase &Test, const FString &File, TArray<FColor> &Pixels, int32 Width, int32 Height)
{
	for (FColor &Pixel : Pixels)
		Pixel.A = 255;
	Test.TestTrue(TEXT("Saved trace capture"), FImageUtils::SaveImageByExtension(*File, FImageView(Pixels.GetData(), Width, Height)));
}

void CaptureScene(FAutomationTestBase &Test, UWorld *World, const TCHAR *Filename)
{
	FString Dir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("IOTraceShots="), Dir))
		return;
	IFileManager::Get().MakeDirectory(*Dir, true);
	auto *View = World->GetGameViewport() ? World->GetGameViewport()->Viewport : nullptr;
	TArray<FColor> Pixels;
	if (Test.TestTrue(TEXT("Read Signal Hall viewport"), View && View->ReadPixels(Pixels)))
	{
		auto Size = View->GetSizeXY();
		SavePixels(Test, Dir / Filename, Pixels, Size.X, Size.Y);
	}
}

class FPlayFuseBox : public IAutomationLatentCommand
{
  public:
	explicit FPlayFuseBox(FAutomationTestBase& InTest): Test(InTest) {}
	bool Update() override
	{
		UWorld* World=GEditor->PlayWorld;
		auto* PC=World?World->GetFirstPlayerController():nullptr;
		if (GetCurrentRunTime()>12) {Test.AddError(TEXT("Timed out playing FuseBox"));return true;}
		if (!PC || !PC->PlayerInput || World->GetTimeSeconds()<Next) return false;
		TActorIterator<AIOVariables> Store(World);
		TActorIterator<AIODemoDoor> Door(World);
		if (!Test.TestTrue(TEXT("Map contains placed store and door"),bool(Store) && bool(Door))) return true;
		FIOValue Fuses;
		if (Step==6)
		{
			Test.TestTrue(TEXT("Three E presses installed three fuses in placed container"),Store->GetVariable(TEXT("Fuses"),Fuses) && Fuses.IntValue==3);
			Test.TestFalse(TEXT("Door awaits power"),Door->IsOpen());
		}
		if (Step==8)
		{
			Test.TestTrue(TEXT("R enabled power and opened the door"),Door->IsOpen());
			CaptureScene(Test,World,TEXT("fuse-box-open.png"));
		}
		if (Step==10)
		{
			Test.TestFalse(TEXT("Second R closed the live interlock"),Door->IsOpen());
			return true;
		}
		auto Key=Step<6 ? EKeys::E:EKeys::R;
		PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Step%2?IE_Released:IE_Pressed,FPlatformTime::Cycles64()));
		++Step; Next=World->GetTimeSeconds()+.16; return false;
	}
  private:
	FAutomationTestBase& Test;int32 Step=0;double Next=.6;
};
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOFuseBoxPIE,"IOExtended.PIE.FuseBox",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FIOFuseBoxPIE::RunTest(const FString&)
{
	if(!FEditorFileUtils::LoadMap(FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/FuseBox"), FPackageName::GetMapPackageExtension()),false,false))return false;
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FPlayFuseBox(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
