#pragma once

#include "CoreMinimal.h"
#include "ArcAimTypes.generated.h"

// All angles are degrees, X yaw and Y pitch. Distances are cm. Times are seconds.
USTRUCT(BlueprintType)
struct ARCAIM_API FArcAimProfile
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float HorizontalFOV = 103.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float PitchLimit = 89.9f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float ZoomInHoldFraction = .60f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float ModelLag = .75f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float StepMotion = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") FVector HipPosition = FVector(16,14.5,-9.65);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") FRotator HipRotation = FRotator(.45,-1.65,-1.5);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") FVector FocusPosition = FVector(20,0,-7.55);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") FRotator FocusRotation = FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float ModelKick = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float ModelFOV = 70.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float FocusModelFOV = 55.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float DegreesPerCount = .07f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float Zoom = 1.25f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float ZoomSeconds = .15f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float UnzoomSeconds = .1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="View") float FocusSensitivity = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") float Rate = 9.75f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") float FocusRate = 8.775f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") float ReloadSeconds = 2.5f;
    // AimPro displays the incoming magazine before the action finishes.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0")) float ReloadDisplaySeconds = 1.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") int32 Capacity = 25;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") int32 Reserve = 50;
    // Training sessions refill the magazine while keeping the displayed reserve unchanged.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") bool bTrainingReserve = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") bool bAutomatic = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float BaseSpread = .25f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float FocusSpread = .1575f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float MaxSpread = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float FocusMaxSpread = 1.02f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float CrouchScale = .85f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float WalkingError = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float RunningError = 6.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float CrouchedError = .8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spread") float AirError = 10.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float MoveSpeed = 540.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float FocusMoveScale = .76f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float AccurateSpeedFraction = .275f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float RunThreshold = .601f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float WalkScale = .60f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float CrouchSpeedScale = .35f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float LandingSeconds = .225f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float LandingError = .7f; // fraction of airborne error
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float StandEye = 175.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float CrouchEye = 135.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float CrouchSeconds = .275f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float Radius = 42.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float HalfHeight = 98.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float StepHeight = 45.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float JumpHeight = 115.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float JumpSeconds = .675f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float AirControl = .45f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float AirSpeedLimit = 75.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement") float LandSlowSeconds = .5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing") bool bAutoReload = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage") int32 HeadDamage = 160;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage") int32 BodyDamage = 40;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage") int32 LegDamage = 34;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage") float TraceDistance = 100000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float ResetSeconds = .375f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float VerticalScale = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float HorizontalScale = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float FocusKickScale = .7f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float ViewFollow = .5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float FocusViewFollow = .5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float FocusSightFollow = .8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") int32 ProtectedCount = 6;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float SwitchChance = .1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recoil") float SwitchSeconds = .6f;
};

USTRUCT(BlueprintType)
struct ARCAIM_API FArcAimFrame
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") bool bTrigger = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") bool bFocus = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") bool bReload = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") bool bCrouched = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") bool bAirborne = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") float GroundSpeed = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") float StrafeSpeed = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") float ForwardSpeed = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame") float VerticalSpeed = 0.f;
};

USTRUCT(BlueprintType)
struct ARCAIM_API FArcAimView
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="View") FRotator Rotation = FRotator::ZeroRotator;
    UPROPERTY(BlueprintReadOnly, Category="View") float WorldFOV = 103.f;
    UPROPERTY(BlueprintReadOnly, Category="View") float ModelFOV = 70.f;
    UPROPERTY(BlueprintReadOnly, Category="View") FVector ModelPosition = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="View") FRotator ModelRotation = FRotator::ZeroRotator;
    // Angular errors before mesh-specific pose blending. Useful for custom animation rigs.
    UPROPERTY(BlueprintReadOnly, Category="View") FVector2D PrimaryLag = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="View") FVector2D SecondaryLag = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="View") FVector2D ReticleUV = FVector2D(.5,.5);
};
