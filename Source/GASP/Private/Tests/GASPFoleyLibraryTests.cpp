// Copyright Aleksandr "Anaylan" Skobelev.

#include "Foley/GASPFoleyEffectsSet.h"
#include "Foley/GASPFoleyLibrary.h"
#include "Misc/AutomationTest.h"
#include "Types/TagTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GASPFoleyLibraryTests
{
	constexpr auto TestFlags{EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter};

	UGASPFoleyEffectsSet* AddSet(UGASPFoleyLibrary& Library, const FGameplayTag& Event,
	                             const FGameplayTagContainer& Context)
	{
		auto& EventEffects = Library.Effects.AddDefaulted_GetRef();
		EventEffects.Event = Event;
		EventEffects.Context = Context;
		EventEffects.EffectsSet = NewObject<UGASPFoleyEffectsSet>(&Library);
		return EventEffects.EffectsSet;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleyLibraryFindEffectsTest, "GASP.Foley.Library.FindEffects",
                                 GASPFoleyLibraryTests::TestFlags)

bool FGASPFoleyLibraryFindEffectsTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyLibraryTests;

	const FGameplayTagContainer NoTags;
	const FGameplayTagContainer SprintTags{GaitTags::Sprint};
	const FGameplayTagContainer WalkTags{GaitTags::Walk};
	const FGameplayTagContainer SprintAndWalkTags{
		FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{GaitTags::Sprint, GaitTags::Walk})
	};

	const TStrongObjectPtr Library{NewObject<UGASPFoleyLibrary>()};
	const auto* DefaultSet = AddSet(*Library, FoleyTags::Run, NoTags);
	const auto* SprintSet = AddSet(*Library, FoleyTags::Run, SprintTags);
	const auto* SprintAndWalkSet = AddSet(*Library, FoleyTags::Run, SprintAndWalkTags);
	AddSet(*Library, FoleyTags::Land, SprintTags);
	AddSet(*Library, FGameplayTag{}, NoTags);
	// A row the designer has not finished
	Library->Effects.AddDefaulted_GetRef().Event = FoleyTags::Jump;

	const auto TestSets = [this, &Library](const TCHAR* What, const FGameplayTag& Event,
	                                       const FGameplayTagContainer& Context,
	                                       const TArray<const UGASPFoleyEffectsSet*>& Expected)
	{
		TestTrue(What, Library->FindEffects(Event, Context) == Expected);
	};

	TestSets(TEXT("The set without a context plays without tags"), FoleyTags::Run, NoTags, {DefaultSet});
	TestSets(TEXT("The set without a context plays when no other matches"), FoleyTags::Run, WalkTags, {DefaultSet});
	TestSets(TEXT("A matching context replaces the set without one"), FoleyTags::Run, SprintTags, {SprintSet});
	TestSets(TEXT("Every matching context plays"), FoleyTags::Run, SprintAndWalkTags, {SprintSet, SprintAndWalkSet});
	TestSets(TEXT("Without a match and a set without a context nothing plays"), FoleyTags::Land, NoTags, {});
	TestSets(TEXT("An event missing from the library plays nothing"), FoleyTags::Walk, SprintTags, {});
	TestSets(TEXT("A row without a set plays nothing"), FoleyTags::Jump, NoTags, {});
	TestSets(TEXT("An event that is not set plays nothing"), FGameplayTag{}, NoTags, {});

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPFoleyLibraryAssetPathsTest, "GASP.Foley.Library.GetAssetPaths",
                                 GASPFoleyLibraryTests::TestFlags)

bool FGASPFoleyLibraryAssetPathsTest::RunTest(const FString& Parameters)
{
	using namespace GASPFoleyLibraryTests;

	// Only the paths are compared, so the assets do not have to exist
	const FSoftObjectPath Sound{TEXT("/GASP/Test/Sound.Sound")};
	const FSoftObjectPath Decal{TEXT("/GASP/Test/Decal.Decal")};
	const FSoftObjectPath Particles{TEXT("/GASP/Test/Particles.Particles")};

	const TStrongObjectPtr Library{NewObject<UGASPFoleyLibrary>()};
	TestTrue(TEXT("An empty library has no assets"), Library->GetAssetPaths().IsEmpty());

	// The way the editor sets it, from text: only a designer changes the effects of a set
	const auto SetEffects = [](UGASPFoleyEffectsSet& EffectsSet, const FString& Settings)
	{
		FindFProperty<FProperty>(EffectsSet.GetClass(), TEXT("FoleySettings"))
			->ImportText_InContainer(*Settings, &EffectsSet, &EffectsSet, PPF_None);
	};

	SetEffects(*AddSet(*Library, FoleyTags::Run, {}),
	           FString::Printf(
		           TEXT("((SurfaceType_Default,(SoundSettings=(Sound=\"%s\"))),")
		           TEXT("(SurfaceType1,(DecalSettings=(DecalMaterial=\"%s\"))))"),
		           *Sound.ToString(), *Decal.ToString()));
	Library->Effects.AddDefaulted();
	SetEffects(*AddSet(*Library, FoleyTags::Run, FGameplayTagContainer{GaitTags::Sprint}),
	           FString::Printf(
		           TEXT("((SurfaceType_Default,(ParticleSettings=(ParticleSystem=\"%s\"))))"),
		           *Particles.ToString()));

	TestTrue(TEXT("Every set gives the assets of all its surfaces"),
	         Library->GetAssetPaths() == TArray<FSoftObjectPath>{Sound, Decal, Particles});

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
