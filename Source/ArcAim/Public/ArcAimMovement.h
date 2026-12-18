#pragma once

#include "CoreMinimal.h"
#include "ArcAimMovement.generated.h"

UENUM(BlueprintType)
enum class EArcFocusMode : uint8 { Toggle, Hold };

UENUM(BlueprintType)
enum class EArcTag : uint8 { None, Heavy, Distant, ThroughCover };

UENUM(BlueprintType)
enum class EArcStance : uint8 { Walk, Run, Air, Crouch };

/** One render sample. Move is local forward/right. Counts are raw, positive right/up.
 * Pressed inputs are edges, retained even on frames shorter than a simulation tick. */
USTRUCT(BlueprintType)
struct ARCAIM_API FArcPlayerInput
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FVector2D Move = FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FVector2D MouseCounts = FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bWalk = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bCrouch = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bJumpPressed = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bFocusHeld = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bFocusPressed = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bFireHeld = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bFirePressed = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") bool bReloadPressed = false;
};

/** Feet and velocity are in world space, cm and cm/s. Eye height is relative to Feet. */
USTRUCT(BlueprintType)
struct ARCAIM_API FArcMotion
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Movement") FVector Feet = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Movement") FVector Velocity = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Movement") double EyeHeight = 175.;
    UPROPERTY(BlueprintReadOnly, Category="Movement") double CrouchAmount = 0.;
    UPROPERTY(BlueprintReadOnly, Category="Movement") bool bGrounded = true;
    UPROPERTY(BlueprintReadOnly, Category="Movement") double LandingScale = 1.;
    UPROPERTY(BlueprintReadOnly, Category="Movement") double TagScale = 1.;
    UPROPERTY(BlueprintReadOnly, Category="Movement") EArcTag Tag = EArcTag::None;
    FVector Eye() const { return Feet + FVector(0.,0.,EyeHeight); }
};

/** Optional height-field adapter. Sample the footprint at the proposed world XY.
 * Return world-space heights. Use bBlocked for walls, map limits and solid columns.
 * Leave the delegate unbound for Unreal capsule sweeps (flat floor in a worldless simulation). */
struct ARCAIM_API FArcSurface
{
    double Floor = 0.;
    double Ceiling = TNumericLimits<double>::Max();
    bool bBlocked = false;
};
DECLARE_DELEGATE_RetVal_OneParam(FArcSurface, FArcSurfaceProbe, const FVector&);
