// Copyright Aleksandr "Anaylan" Skobelev.

#include "Actors/GASPCharacter.h"
#include "Animation/AnimMontage.h"
#include "Components/BoxComponent.h"
#include "Components/GASPTraversalComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "MovementSet/GASPMoverComponent.h"
#include "MovementSet/Modes/MovementMode_Ragdolling.h"
#include "Tasks/CharacterTask_Ragdoll.h"
#include "Tests/AutomationCommon.h"
#include "Types/TagTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GASPTraversalComponentTests
{
	constexpr auto TestFlags{EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter};

	const TCHAR* CharacterClassPath{TEXT("/GASP/GASPExtras/Blueprints/CBP_SandboxCharacter.CBP_SandboxCharacter_C")};
	const TCHAR* MontagePath{
		TEXT("/GASP/GASP/Characters/UE5_Mannequins/Animations/Traversal/Mantle/"
			"AM_M_Neutral_Traversal_Mantle_1_0_stand_F_Lfoot.AM_M_Neutral_Traversal_Mantle_1_0_stand_F_Lfoot")
	};

	/** A playing world with a character that stands on a floor. */
	struct FTraversalWorld
	{
		FTraversalWorld()
		{
			if (World.CreateTestWorld(EWorldType::Game) && World.BeginPlayInTestWorld())
			{
				// The montages play foley, which these tests do not need
				World.GetTestWorld()->bAllowAudioPlayback = false;
				SpawnFloor();
				SpawnCharacter();
			}
		}

		/** Gives up after ten seconds of game time, so a test has to check the result itself. */
		void TickUntil(const TFunctionRef<bool()> IsDone)
		{
			constexpr int32 MaxFrames{600};
			for (int32 Frame{0}; Frame < MaxFrames && !IsDone(); ++Frame)
			{
				World.TickTestWorld(1.f / 60.f);
			}
		}

		void StartTraversal(const FGameplayTag& ActionType)
		{
			FTraversalCheckResult Traversal;
			Traversal.ActionType = ActionType;
			Traversal.ChosenMontage = LoadObject<UAnimMontage>(nullptr, MontagePath);
			Traversal.PlayRate = 1.f;
			Traversal.bHasFrontLedge = true;
			Traversal.FrontLedgeLocation = Character->GetActorLocation() + FVector{60., 0., 10.};
			Traversal.FrontLedgeNormal = FVector::BackwardVector;
			Character->GetTraversalComponent()->Multicast_Traversal(Traversal);

			TickUntil([this] { return Character->GetMoverComponent()->GetMovementModeName() == DefaultModeNames::Flying; });
		}

		FTestWorldWrapper World;
		AGASPCharacter* Character{nullptr};

	private:
		void SpawnFloor() const
		{
			auto* Floor = World.GetTestWorld()->SpawnActor<AActor>();
			auto* Box = NewObject<UBoxComponent>(Floor);
			Box->SetBoxExtent({5000., 5000., 50.});
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Floor->SetRootComponent(Box);
			Box->RegisterComponent();
			Floor->SetActorLocation({0., 0., -50.});
		}

		void SpawnCharacter()
		{
			const FTransform Transform{FVector{0., 0., 90.}};
			Character = World.GetTestWorld()->SpawnActor<AGASPCharacter>(
				LoadClass<AGASPCharacter>(nullptr, CharacterClassPath), Transform);
			if (Character)
			{
				Character->SpawnDefaultController();
				StopCamera();
				TickUntil([this] { return Character->GetMovementMode() == MovementModeTags::Grounded; });
			}
		}

		/** The camera logs errors about NaN when no player looks through it. */
		void StopCamera() const
		{
			const TSubclassOf<UActorComponent> CameraClass{
				LoadClass<UActorComponent>(nullptr, TEXT("/Script/GameplayCameras.GameplayCameraComponentBase"))
			};
			if (auto* Camera = Character->FindComponentByClass(CameraClass))
			{
				Camera->SetComponentTickEnabled(false);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPTraversalRagdollTest, "GASP.Traversal.Component.Ragdoll",
                                 GASPTraversalComponentTests::TestFlags)

bool FGASPTraversalRagdollTest::RunTest(const FString& Parameters)
{
	using namespace GASPTraversalComponentTests;

	for (const bool bStopActiveMontages : {true, false})
	{
		AddInfo(bStopActiveMontages ? TEXT("The ragdoll stops the montage") : TEXT("The montage plays on"));

		FTraversalWorld TraversalWorld;
		auto* Character = TraversalWorld.Character;
		if (!TestNotNull(TEXT("The character spawns"), Character))
		{
			return false;
		}

		TraversalWorld.StartTraversal(LocomotionActionTags::Mantle);
		TestEqual(TEXT("The traversal starts"), Character->GetMoverComponent()->GetMovementModeName(), DefaultModeNames::Flying);

		Character->StartRagdolling(bStopActiveMontages, FMontageBlendSettings{}, FGameplayTag::EmptyTag);
		TraversalWorld.TickUntil([Character] { return !Character->IsDoingTraversal(); });
		TestFalse(TEXT("The traversal ends"), Character->IsDoingTraversal());
		TestEqual(TEXT("The end of the traversal leaves the ragdoll in charge"),
		          Character->GetMoverComponent()->GetNextMovementModeName(), MovementModeNames::Ragdolling);

		TraversalWorld.TickUntil([Character] { return Character->IsRagdolling(); });
		TestTrue(TEXT("The character ragdolls"), Character->IsRagdolling());

		Character->StopRagdolling();
		TraversalWorld.TickUntil([Character] { return !Character->RagdollTask; });
		TestNull(TEXT("The character can leave the ragdoll"), Character->RagdollTask.Get());
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGASPTraversalFinishTest, "GASP.Traversal.Component.Finish",
                                 GASPTraversalComponentTests::TestFlags)

bool FGASPTraversalFinishTest::RunTest(const FString& Parameters)
{
	using namespace GASPTraversalComponentTests;

	const TPair<FGameplayTag, FName> Traversals[]{
		{LocomotionActionTags::Mantle, DefaultModeNames::Walking},
		{LocomotionActionTags::Vault, DefaultModeNames::Falling},
	};
	for (const auto& [ActionType, NextModeName] : Traversals)
	{
		FTraversalWorld TraversalWorld;
		auto* Character = TraversalWorld.Character;
		if (!TestNotNull(TEXT("The character spawns"), Character))
		{
			return false;
		}

		TraversalWorld.StartTraversal(ActionType);
		TestEqual(TEXT("The traversal starts"), Character->GetMoverComponent()->GetMovementModeName(), DefaultModeNames::Flying);

		TraversalWorld.TickUntil([Character] { return !Character->IsDoingTraversal(); });
		TestEqual(ActionType.ToString() + TEXT(" ends in its own mode"),
		          Character->GetMoverComponent()->GetNextMovementModeName(), NextModeName);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
