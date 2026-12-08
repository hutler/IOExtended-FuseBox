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
class FPlayFuseBoxSet : public IAutomationLatentCommand
{
public:
	explicit FPlayFuseBoxSet(FAutomationTestBase& InTest) : Test(InTest) {}

	bool Update() override
	{
		if (GetCurrentRunTime() > 30)
		{
			Test.AddError(TEXT("Timed out playing FuseBoxSet"));
			return true;
		}
		UWorld* World = GEditor->PlayWorld;
		auto* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player || !Player->PlayerInput || World->GetTimeSeconds() < Next)
			return false;
		TActorIterator<AIOVariables> Box(World);
		TActorIterator<AIODemoDoor> Door(World);
		if (!Test.TestTrue(TEXT("Placed variables and door exist"), bool(Box) && bool(Door)))
			return true;

		FIOValue Count;
		const int32 Expected[] = {0, 1, 2, 3, 3, 0, 0};
		const FKey Keys[] = {EKeys::E, EKeys::E, EKeys::E, EKeys::E, EKeys::R, EKeys::R};
		auto Key = [&](FKey InKey, EInputEvent Event) {
			Player->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), InKey, Event, FPlatformTime::Cycles64()));
		};
		if (Step)
		{
			Key(Keys[Step-1], IE_Released);
			CheckTrace(World, Expected[Step-1], Expected[Step], Keys[Step-1] == EKeys::R);
		}
		Test.TestTrue(FString::Printf(TEXT("Step %d stores Integer %d"), Step, Expected[Step]),
			Box->GetVariable(TEXT("Fuses"), Count) && Count.Type == EIOValueType::Integer && Count.IntValue == Expected[Step]);
		Test.TestEqual(TEXT("Only three fuses open the door"), Door->IsOpen(), Expected[Step] == 3);
		int32 Indicators = 0, Lit = 0;
		for (TActorIterator<AIODemoLamp> Lamp(World); Lamp; ++Lamp)
		{
			if (Lamp->ActorHasTag(TEXT("FuseIndicator")))
			{
				++Indicators;
				Lit += Lamp->Light->IsVisible() ? 1 : 0;
			}
		}
		Test.TestEqual(TEXT("Three physical sockets"), Indicators, 3);
		Test.TestEqual(TEXT("Lit sockets match the stored count"), Lit, Expected[Step]);
		if (Step <= 3)
			CaptureScene(Test, World, *FString::Printf(TEXT("fuse-set-%d.png"), Step));
		if (Step == UE_ARRAY_COUNT(Keys))
			return true;

		FirstEvent = FIOExtendedTrace::Events().Num();
		Key(Keys[Step], IE_Pressed);
		++Step;
		Next = World->GetTimeSeconds() + 0.9;
		return false;
	}

private:
	void CheckTrace(UWorld* World, int32 Previous, int32 Current, bool Reset)
	{
		const auto& Events = FIOExtendedTrace::Events();
		uint64 Chain = 0;
		TArray<FString> Facts;
		for (int32 Index = FirstEvent; Index < Events.Num(); ++Index)
		{
			const auto& E = Events[Index];
			const auto& R = *E.Route;
			if (R.World.Get() != World)
				continue;
			if (E.Stage == EIOTraceStage::Delivered && R.Input == TEXT("Set.Fuses") && E.Target == TEXT("FuseBox"))
			{
				Test.TestTrue(TEXT("Set.Fuses receives the absolute Integer"), R.Value.Type == EIOValueType::Integer && R.Value.IntValue == Current);
				Facts.Add(TEXT("Set"));
				Chain = R.Chain;
				continue;
			}
			if (E.Stage == EIOTraceStage::StateChanged && R.Source == TEXT("FuseBox"))
			{
				Test.TestEqual(TEXT("Trace reports old and new Fuses"), E.Detail, FString::Printf(TEXT("Fuses: %d → %d"), Previous, Current));
				Facts.Add(TEXT("Changed"));
			}
			else if (E.Stage == EIOTraceStage::Delivered && R.Output == TEXT("Changed.Fuses") && E.Target == TEXT("Compare") && R.Input == TEXT("Test"))
				Facts.Add(TEXT("Test"));
			else if (E.Stage == EIOTraceStage::Evaluated && R.Source == TEXT("Compare"))
			{
				Test.TestEqual(TEXT("Compare reads the just-written count"), E.Detail, FString(Current == 3 ? TEXT("Comparison = true") : TEXT("Comparison = false")));
				Facts.Add(TEXT("Evaluated"));
			}
			else if (E.Stage == EIOTraceStage::Delivered && R.Source == TEXT("Compare") && E.Target == TEXT("Door") && R.Input == TEXT("SetOpen"))
			{
				Test.TestTrue(TEXT("Door receives a Bool from the matching output"), R.Value.Type == EIOValueType::Bool && R.Value.BoolValue == (Current == 3)
					&& R.Output == (Current == 3 ? TEXT("True") : TEXT("False")));
				Facts.Add(TEXT("Door"));
			}
			else
				continue;
			Test.TestTrue(TEXT("All receipts share the write's chain"), Chain != 0 && R.Chain == Chain);
		}
		const FString Expected = Previous != Current ? TEXT("Set Changed Test Evaluated Door") : Reset ? TEXT("Set") : TEXT("");
		Test.TestEqual(TEXT("Trace records each stage once in order"), FString::Join(Facts, TEXT(" ")), Expected);
	}

	FAutomationTestBase& Test;
	int32 FirstEvent = 0;
	int32 Step = 0;
	double Next = 0.9;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFuseBoxSetPIE, "IOExtended.PIE.FuseBoxSet", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFuseBoxSetPIE::RunTest(const FString&)
{
	const FString File = FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/FuseBoxSet"), FPackageName::GetMapPackageExtension());
	if (!TestTrue(TEXT("Open the FuseBoxSet map"), FEditorFileUtils::LoadMap(File, false, false)))
		return false;
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FPlayFuseBoxSet(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif
