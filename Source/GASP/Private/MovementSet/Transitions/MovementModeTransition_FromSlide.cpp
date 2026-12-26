#include "MovementSet/Transitions/MovementModeTransition_FromSlide.h"
#include "MoverSimulationTypes.h"
#include "MoveLibrary/MovementUtils.h"
#include "MovementSet/GASPMoverComponent.h"
#include "Types/MovementTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(MovementModeTransition_FromSlide)

FTransitionEvalResult UMovementModeTransition_FromSlide::Evaluate_Implementation(
	const FSimulationTickParams& Params) const
{
	const auto MovingComps{UMovementUtils::GetMovingComponentSet(Params.SimContext)};
	
	const auto* MoverComponent{Cast<UGASPMoverComponent>(MovingComps.MoverComponent.Get())};

	// No GASP mover means no crouch state to read, so leaving the slide is the safe outcome.
	if (!MoverComponent || Params.ProposedMove.LinearVelocity.Size2D() <= 200.f || !MoverComponent->IsCrouching())
	{
		return FTransitionEvalResult{DefaultModeNames::Walking};
	}

	return Super::Evaluate_Implementation(Params);
}
