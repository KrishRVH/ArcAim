#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "ArcAimMovement.h"
#include "ArcAimShots.h"
#include "ArcAimTypes.h"
#include "ArcAimComponent.generated.h"

class APlayerController;

UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class ARCAIM_API UArcAimComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr double TickSeconds = 1. / 128.;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") FArcAimProfile Profile;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") EArcFocusMode FocusMode = EArcFocusMode::Toggle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") bool bDefaultToWalk = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") bool bInvertY = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") bool bTracers = true;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") FArcMotion Motion;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") EArcStance Stance = EArcStance::Walk;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") FArcShotTally Tally;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") TArray<FArcShotSample> RecentShots;
    UPROPERTY(BlueprintAssignable, Category="Arc Aim") FArcShotEvent OnShot;
    FArcTracerPool Tracers;
    FArcSurfaceProbe SurfaceProbe;
    FArcOcclusionProbe MuzzleBlocked;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") float Sensitivity = .35f;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") int32 Ammo = 25;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") int32 Spare = 50;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") float Focus = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") float ReloadLeft = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") float Spread = .25f;
    UPROPERTY(BlueprintReadOnly, Category="Arc Aim") float MoveError = 0.f;

    UFUNCTION(BlueprintPure, Category="Arc Aim") static FArcAimProfile VandalStyle();
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void ResetAim(int32 Seed = 19);
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void ResetMovement(FVector Feet, bool bGrounded = true);
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void ApplyTag(EArcTag Type);
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector EyeLocation() const { return Motion.Eye(); }
    UFUNCTION(BlueprintPure, Category="Arc Aim") bool IsFocused() const { return bZoom; }
    // HUD only. Ammo and Spare are committed together when ReloadLeft reaches zero.
    UFUNCTION(BlueprintPure, Category="Arc Aim") void GetAmmoReadout(int32& Magazine, int32& Reserve) const;
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void ReleaseFocus();
    UFUNCTION(BlueprintPure, Category="Arc Aim") static FArcPlayerInput ReadInput(APlayerController* Controller);
    // Complete simulation. Keep the returned base rotation, never the camera rotation, for the next sample.
    UFUNCTION(BlueprintCallable, Category="Arc Aim") FRotator AdvancePlayer(float Seconds, FRotator BaseAim,
        const FArcPlayerInput& Input, TArray<FArcAimPulse>& Pulses);
    // Standalone path for hosts supplying their own actual post-collision speeds and resolved focus state.
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void AdvanceAim(float Seconds, const FArcAimFrame& Frame, TArray<FArcAimPulse>& Pulses);
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D LookDelta(FVector2D MouseCounts) const;
    // Use once per rendered frame. Only the model lags behind the rotation.
    UFUNCTION(BlueprintCallable, Category="Arc Aim") FRotator ApplyLook(FRotator BaseAim, FVector2D MouseCounts, float Seconds, bool bFocus);
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D ModelSway() const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D SightOffset() const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") float ModelFOV(float Aspect = 1.7777778f) const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D ViewOffset() const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") float HorizontalFOV(float Aspect = 1.7777778f) const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") float MaxMoveSpeed() const;
    // Optional ground response. X and Y are planar world axes in cm/s. The host resolves collision.
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D GroundVelocity(FVector2D Velocity, FVector2D Wish,
        float Seconds, bool bWalk, bool bCrouch, float CrouchAmount) const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D AimOffset() const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") FRotator CameraRotation(FRotator BaseAim) const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") FArcAimView BuildView(FRotator BaseAim, float Aspect = 1.7777778f) const;
    UFUNCTION(BlueprintCallable, Category="Arc Aim") static void PresentView(const FArcAimView& View,
        UCameraComponent* Camera, USceneComponent* Model);
    UFUNCTION(BlueprintCallable, Category="Arc Aim") bool TracePulse(FVector Origin, FRotator BaseAim,
        const FArcAimPulse& Pulse, FHitResult& Result, float Distance = 100000.f) const;

    // Standard Unreal resolver. For custom collisions, call RecordShot with the final impact instead.
    UFUNCTION(BlueprintCallable, Category="Arc Aim") FArcImpact ResolveShot(const FArcAimPulse& Pulse, FVector Muzzle, bool bApplyDamage = true);
    UFUNCTION(BlueprintPure, Category="Arc Aim") int32 DamageFor(EArcHit Part, float Health = 1.e8f) const;
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void RecordShot(const FArcAimPulse& Pulse, const FArcImpact& Impact, FVector Muzzle);
    UFUNCTION(BlueprintCallable, Category="Arc Aim") void DrawTracers(UCanvas* Canvas,
        UCameraComponent* Camera = nullptr, USceneComponent* Muzzle = nullptr);
    UFUNCTION(BlueprintPure, Category="Arc Aim") int32 HitRate() const { return Tally.HitRate(); }
    UFUNCTION(BlueprintPure, Category="Arc Aim") int32 HeadshotRate() const { return Tally.HeadshotRate(); }
    UFUNCTION(BlueprintPure, Category="Arc Aim") float Stability() const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") FVector2D CameraPop() const;
    UFUNCTION(BlueprintPure, Category="Arc Aim") float ModelKickBack() const;
protected:
    virtual void BeginPlay() override;
private:
    bool PlaceTracer(FArcTracer& Tracer, FVector Muzzle) const;
    int32 ConsumeTicks(float Seconds, int32 Limit);
    void SetZoom(bool bActive);
    void UpdateLens(float Seconds);
    void BeginReload();
    int32 ReloadRounds() const;
    void UpdateReload();
    void SimulateTick(FRotator Base, FArcAimFrame Frame, const FArcPlayerInput* Input, TArray<FArcAimPulse>& Pulses);
    void StepMovement(const FArcPlayerInput& Input, double Yaw, FArcAimFrame& Frame);
    void ResolveSurface(FVector Delta);
    void ResolveWorld(FVector Delta);
    void UpdateAccuracy(const FArcAimFrame& Frame);
    void StepRecoil();
    FArcAimPulse Fire(FRotator Base, double Interval);
    double RandomUnit();
    FRotator Turn(FRotator Base, FVector2D Counts, bool bFocus) const;
    FVector2D CountScale(FVector2D Counts, bool bFocus) const;
    void StepBody(const FArcAimFrame& Frame, float Seconds);
    struct FFollow
    {
        FVector2D Error = FVector2D::ZeroVector;
        FVector2D Velocity = FVector2D::ZeroVector;
        void Step(FVector2D Delta, float Dt, float Stiffness, float Damping);
        void Tick(FVector2D Impulse, double Stiffness, double Damping);
    };
    FFollow Fast, Slow;
    float WorldBlend = 0.f, ZoomStart = 0.f, ModelStart = 0.f, ZoomPhase = 1.f;
    float SightBlend = 0.f;
    bool bZoom = false, bRequestedFocus = false, bBufferedFocus = false;
    bool bPendingJump = false, bPendingFire = false, bPendingReload = false, bHeld = false;
    FVector2D PendingCounts = FVector2D::ZeroVector, PressCounts = FVector2D::ZeroVector;
    bool bReleaseBeforePress = false, bTriggerDown = false;
    double Remainder = 0., NextFire = 0.;
    int64 Ticks = 0, ReloadUntil = 0, ReloadDisplayTick = 0;
    double LaunchZ = 0., Apex = 0., LandingIntensity = 0., TagAge = 0., TagSpeed = 0.;
    int64 LandingTick = -1, LastRun = -1, RunStart = -1;
    bool bWasAirborne = false, bTagDrag = false;
    double Error = 0., PitchScale = 1., YawScale = 1.;
    struct FRecoilSample
    {
        double Level = 0., Bloom = 0., Chance = 0.;
        FVector2D Kick = FVector2D::ZeroVector;
    };
    FRecoilSample Start, Target, Current;
    double ShotAge = 100., Interval = 0., Recovery = 0., Bank = 0.;
    double Direction = 1., TurnLeft = 0.;
    double Sweep() const;
    uint32 SeedState = 19;
    int32 Chain = 0;
    float StridePhase = 0.f;
    FVector2D BodySway = FVector2D::ZeroVector;
    FVector Lean = FVector::ZeroVector;
    FRotator LeanRotation = FRotator::ZeroRotator;
    FVector KickNoise = FVector::ZeroVector;
    FRotator KickRotation = FRotator::ZeroRotator;
    double KickHeld = 0., ModelInterval = 0., ModelKernel = 0., ModelRecovery = 0.;
    double ModelStartLevel = 0., ModelTargetLevel = 0., ModelBank = 0.;
    void StartModelKick();
    bool bFiring = false;
};
