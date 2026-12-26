// Copyright Aleksandr "Anaylan" Skobelev.

#include "Animation/AnimNotifyQueue.h"
#include "Animation/Notifies/AnimNotify_FoleyEvent.h"
#include "Components/AudioComponent.h"
#include "Components/GASPFoleyComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Foley/GASPFoleyEffectsSet.h"
#include "Foley/GASPFoleyLibrary.h"
#include "Foley/GASPFoleySubsystem.h"
#include "GameFramework/Actor.h"
#include "Interfaces/GASPFoleyInterface.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundBase.h"
#include "Tests/AutomationCommon.h"
#include "Types/TagTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GASPFoleyComponentTests
{
	constexpr auto TestFlags{EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter};

	const FSoftObjectPath OneShotSound{
		TEXT("/GASP/GASP/Audio/Foley/MetaSounds/Presets/MSS_FoleySound_Walk.MSS_FoleySound_Walk")
	};
	const FSoftObjectPath OtherSound{
		TEXT("/GASP/GASP/Audio/Foley/MetaSounds/Presets/MSS_FoleySound_Land.MSS_FoleySound_Land")
	};
	/** Used by one test only, so on its first run in an editor session the sound is not in memory yet. */
	const FSoftObjectPath UnloadedSound{
		TEXT("/GASP/GASP/Audio/Foley/MetaSounds/Presets/MSS_FoleySound_ScuffWall.MSS_FoleySound_ScuffWall")
	};
	const FSoftObjectPath LoopingSound{
		TEXT("/GASP/GASP/Audio/Foley/MetaSounds/Presets/MSS_FoleySound_Looping_Slide.MSS_FoleySound_Looping_Slide")
	};

	/** A playing world with an actor that has a foley component. */
	struct FFoleyWorld
	{
		FFoleyWorld()
		{
			if (World.CreateTestWorld(EWorldType::Game) && World.BeginPlayInTestWorld())
			{
				Owner = World.GetTestWorld()->SpawnActor<AActor>();
				Root = NewObject<USceneComponent>(Owner);
				Owner->SetRootComponent(Root);
				Root->RegisterComponent();
				Foley = NewObject<UGASPFoleyComponent>(Owner);
			}
		}

		FTestWorldWrapper World;
		AActor* Owner{nullptr};
		USceneComponent* Root{nullptr};

		/** Not registered yet, so a test can set it up before BeginPlay. */
		UGASPFoleyComponent* Foley{nullptr};
	};

	/** Sets a property the way the editor does, from text. For those a designer sets and code cannot reach. */
	void SetProperty(UObject& Object, const TCHAR* Name, const TCHAR* Value)
	{
		FindFProperty<FProperty>(Object.GetClass(), Name)->ImportText_InContainer(Value, &Object, &Object, PPF_None);
	}

	void SetSounds(UGASPFoleyEffectsSet& EffectsSet, const TMap<FName, FSoftObjectPath>& SoundsBySurface)
	{
		const auto Settings{
			FString::JoinBy(SoundsBySurface, TEXT(","), [](const auto& Sound)
			{
				return FString::Printf(TEXT("(%s,(SoundSettings=(Sound=\"%s\")))"), *Sound.Key.ToString(),
				                       *Sound.Value.ToString());
			})
		};
		SetProperty(EffectsSet, TEXT("FoleySettings"), *FString::Printf(TEXT("(%s)"), *Settings));
	}

	UGASPFoleyLibrary* MakeLibrary(const FGameplayTag& Event, const FSoftObjectPath& Sound)
	{
		auto* Library = NewObject<UGASPFoleyLibrary>();
		auto& EventEffects = Library->Effects.AddDefaulted_GetRef();
		EventEffects.Event = Event;
		EventEffects.EffectsSet = NewObject<UGASPFoleyEffectsSet>(Library);
		SetSounds(*EventEffects.EffectsSet, {{TEXT("SurfaceType_Default"), Sound}});
		return Library;
	}

	/** Load requests that keep an asset in memory, without those other objects made before the test. */
	class FAssetRequests
	{
	public:
		explicit FAssetRequests(const FSoftObjectPath& InAssetPath) : AssetPath{InAssetPath}
		{
		}

		int32 Num() const { return NumActive() - NumBefore; }

	private:
		int32 NumActive() const
		{
			TArray<TSharedRef<FStreamableHandle>> Handles;
			UAssetManager::GetStreamableManager().GetActiveHandles(AssetPath, Handles);
			return Handles.Num();
		}

		FSoftObjectPath AssetPath;
		int32 NumBefore{NumActive()};
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleyComponentLoadingTest, "GASP.Foley.Component.Loading",
                                 GASPFoleyComponentTests::TestFlags)

bool FGASPFoleyComponentLoadingTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyComponentTests;

	const TStrongObjectPtr Library{MakeLibrary(FoleyTags::Run, OneShotSound)};
	const TStrongObjectPtr OtherLibrary{MakeLibrary(FoleyTags::Run, OtherSound)};

	const FFoleyWorld FoleyWorld;
	if (!TestNotNull(TEXT("The test world starts"), FoleyWorld.Foley))
	{
		return false;
	}

	const FAssetRequests Requests{OneShotSound};
	const FAssetRequests OtherRequests{OtherSound};
	const FAssetRequests EditedRequests{LoopingSound};

	FoleyWorld.Foley->SetLibraries({Library.Get()});
	TestEqual(TEXT("Nothing is requested before play"), Requests.Num(), 0);

	FoleyWorld.Foley->RegisterComponent();
	TestEqual(TEXT("BeginPlay requests the effects"), Requests.Num(), 1);
	FlushAsyncLoading();
	TestNotNull(TEXT("The request brings the sound into memory"), OneShotSound.ResolveObject());

	FoleyWorld.Foley->SetLibraries({OtherLibrary.Get()});
	TestEqual(TEXT("New libraries request their effects"), OtherRequests.Num(), 1);

	SetSounds(*OtherLibrary->Effects[0].EffectsSet, {{TEXT("SurfaceType_Default"), LoopingSound}});
	const auto PlayRun = [&FoleyWorld]
	{
		IGASPFoleyInterface::Execute_PlayFoley(FoleyWorld.Foley, FoleyTags::Run, FoleyWorld.Root, NAME_None,
		                                       SurfaceType_Default, FGASPFoleyParams{});
	};
	PlayRun();
	PlayRun();
	TestEqual(TEXT("An effect that was not loaded ahead is requested once, when it plays"), EditedRequests.Num(), 1);

	// The streamable manager holds a request until it completes, so the loads end before their release is checked
	FlushAsyncLoading();
	FoleyWorld.Foley->DestroyComponent();
	TestEqual(TEXT("EndPlay of the component releases the effects"), Requests.Num() + OtherRequests.Num() + EditedRequests.Num(), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleyComponentTravelTest, "GASP.Foley.Component.Travel",
                                 GASPFoleyComponentTests::TestFlags)

bool FGASPFoleyComponentTravelTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyComponentTests;

	const TStrongObjectPtr Library{MakeLibrary(FoleyTags::Run, OneShotSound)};
	const FFoleyWorld NewWorld;
	TOptional<FFoleyWorld> OldWorld{InPlace};
	if (!TestNotNull(TEXT("The old world starts"), OldWorld->Foley) ||
		!TestNotNull(TEXT("The new world starts"), NewWorld.Foley))
	{
		return false;
	}

	const FAssetRequests Requests{OneShotSound};
	OldWorld->Foley->SetLibraries({Library.Get()});
	OldWorld->Foley->RegisterComponent();
	FlushAsyncLoading();

	// Seamless travel keeps an actor this way: a new level, but neither EndPlay nor a second BeginPlay
	OldWorld->Owner->Rename(nullptr, NewWorld.World.GetTestWorld()->PersistentLevel);
	OldWorld->Owner->RegisterAllComponents();
	OldWorld.Reset();
	TestEqual(TEXT("A character kept through seamless travel requests its effects again"), Requests.Num(), 1);

	FlushAsyncLoading();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleyComponentPlayTest, "GASP.Foley.Component.Play",
                                 GASPFoleyComponentTests::TestFlags)

bool FGASPFoleyComponentPlayTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyComponentTests;

	const TStrongObjectPtr Library{MakeLibrary(FoleyTags::Run, UnloadedSound)};

	const FFoleyWorld FoleyWorld;
	if (!TestNotNull(TEXT("The test world starts"), FoleyWorld.Foley))
	{
		return false;
	}

	const bool bWasLoaded{UnloadedSound.ResolveObject() != nullptr};
	FoleyWorld.Foley->SetLibraries({nullptr, Library.Get()});
	FoleyWorld.Foley->RegisterComponent();

	const auto Play = [&FoleyWorld](const FGameplayTag& Event, USceneComponent* AttachComponent)
	{
		return IGASPFoleyInterface::Execute_PlayFoley(FoleyWorld.Foley, Event, AttachComponent, NAME_None,
		                                              SurfaceType_Default, FGASPFoleyParams{}).Num();
	};

	TestEqual(TEXT("An event of the library gives one entry"), Play(FoleyTags::Run, FoleyWorld.Root), 1);
	if (bWasLoaded)
	{
		AddWarning(TEXT("The sound was already in memory, so the test cannot tell whether playing waits for it"));
	}
	else
	{
		TestNull(TEXT("Playing does not wait for the sound to load"), UnloadedSound.ResolveObject());
	}

	TestEqual(TEXT("An event missing from the library gives none"), Play(FoleyTags::Walk, FoleyWorld.Root), 0);

	AddExpectedMessagePlain(TEXT("foley needs a valid component to attach to"), ELogVerbosity::Warning);
	TestEqual(TEXT("Without a component to attach to nothing plays"), Play(FoleyTags::Run, nullptr), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleySubsystemSoundTest, "GASP.Foley.Subsystem.Sound",
                                 GASPFoleyComponentTests::TestFlags)

bool FGASPFoleySubsystemSoundTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyComponentTests;

	const FFoleyWorld FoleyWorld;
	if (!TestNotNull(TEXT("The test world starts"), FoleyWorld.Root))
	{
		return false;
	}

	if (!FoleyWorld.World.GetTestWorld()->GetAudioDeviceRaw())
	{
		AddWarning(TEXT("No audio device, the sounds are not tested"));
		return true;
	}

	auto* FoleySubsystem = FoleyWorld.World.GetTestWorld()->GetSubsystem<UGASPFoleySubsystem>();
	if (!TestNotNull(TEXT("A game world has the subsystem"), FoleySubsystem))
	{
		return false;
	}

	const auto PlaySound = [&FoleyWorld, FoleySubsystem](const FSoftObjectPath& Sound)
	{
		auto* Library = MakeLibrary(FoleyTags::Run, Sound);
		FoleySubsystem->LoadAssets(FoleyWorld.Owner, Library->GetAssetPaths());
		FlushAsyncLoading();
		return FoleySubsystem->PlayEvent(*FoleyWorld.Owner, FoleyTags::Run, {Library}, *FoleyWorld.Root, NAME_None,
		                                 SurfaceType_Default, FGASPFoleyParams{})[0].AudioComponent;
	};

	const auto OneShot{PlaySound(OneShotSound)};
	if (TestNotNull(TEXT("A one-shot plays"), OneShot.Get()))
	{
		TestFalse(TEXT("A one-shot rings out after its owner"), OneShot->bStopWhenOwnerDestroyed);
	}

	const auto Loop{PlaySound(LoopingSound)};
	if (TestNotNull(TEXT("A loop plays"), Loop.Get()))
	{
		TestTrue(TEXT("A loop stops with its owner"), Loop->bStopWhenOwnerDestroyed);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleySubsystemSurfaceTest, "GASP.Foley.Subsystem.Surface",
                                 GASPFoleyComponentTests::TestFlags)

bool FGASPFoleySubsystemSurfaceTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyComponentTests;

	const FFoleyWorld FoleyWorld;
	if (!TestNotNull(TEXT("The test world starts"), FoleyWorld.Foley))
	{
		return false;
	}

	const TStrongObjectPtr Library{MakeLibrary(FoleyTags::Run, OneShotSound)};
	SetSounds(*Library->Effects[0].EffectsSet,
	          {{TEXT("SurfaceType_Default"), OneShotSound}, {TEXT("SurfaceType1"), OtherSound}});
	FoleyWorld.Foley->SetLibraries({Library.Get()});

	const FAssetRequests DefaultRequests{OneShotSound};
	const FAssetRequests SurfaceRequests{OtherSound};
	const auto PlayOnSurface = [&FoleyWorld](const EPhysicalSurface Surface)
	{
		IGASPFoleyInterface::Execute_PlayFoley(FoleyWorld.Foley, FoleyTags::Run, FoleyWorld.Root, NAME_None, Surface,
		                                       FGASPFoleyParams{});
	};

	PlayOnSurface(SurfaceType1);
	TestEqual(TEXT("A surface plays its own effects"), SurfaceRequests.Num(), 1);
	TestEqual(TEXT("The default effects do not play then"), DefaultRequests.Num(), 0);

	PlayOnSurface(SurfaceType2);
	TestEqual(TEXT("A surface without its own effects plays the default ones"), DefaultRequests.Num(), 1);

	FlushAsyncLoading();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleyNotifyPlayTest, "GASP.Foley.Notify.Play",
                                 GASPFoleyComponentTests::TestFlags)

bool FGASPFoleyNotifyPlayTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyComponentTests;

	const TStrongObjectPtr Notify{NewObject<UAnimNotify_FoleyEvent>()};
	SetProperty(*Notify, TEXT("Event"), TEXT("(TagName=\"Foley.Event.Run\")"));
	SetProperty(*Notify, TEXT("bSpawnInAir"), TEXT("True"));

	const TStrongObjectPtr Library{MakeLibrary(FoleyTags::Run, OneShotSound)};
	const FAssetRequests Requests{OneShotSound};
	{
		const FFoleyWorld FoleyWorld;
		if (!TestNotNull(TEXT("The test world starts"), FoleyWorld.Foley))
		{
			return false;
		}

		FoleyWorld.Foley->SetLibraries({Library.Get()});
		auto* Mesh = NewObject<USkeletalMeshComponent>(FoleyWorld.Owner);
		Mesh->RegisterComponent();
		Notify->Notify(Mesh, nullptr, FAnimNotifyEventReference{});
		TestEqual(TEXT("The notify plays the library of the foley component"), Requests.Num(), 1);
		// A request can be released only after it completes
		FlushAsyncLoading();
	}
	TestEqual(TEXT("The end of the world releases the effects"), Requests.Num(), 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
