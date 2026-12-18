#pragma once

#include "CoreMinimal.h"
#include "GameFramework/DamageType.h"
#include "ArcAimShots.generated.h"

class UCanvas;
DECLARE_DELEGATE_RetVal_TwoParams(bool, FArcOcclusionProbe, const FVector&, const FVector&);
class UCameraComponent;
class USceneComponent;

/** Carries the penetration tag through standard Unreal point-damage events. */
UCLASS()
class ARCAIM_API UArcAimCoverDamage : public UDamageType
{
    GENERATED_BODY()
};

UENUM(BlueprintType)
enum class EArcHit : uint8 { Miss, World, Body, Head, Legs, Shield };

/** The resolved ray and the factors that produced it, sampled on the firing tick.
 * Offset is relative to the unmodified aim. Recoil excludes random cone error and camera motion. */
USTRUCT(BlueprintType)
struct ARCAIM_API FArcAimPulse
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Pulse") FVector Origin = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") FVector Direction = FVector::ForwardVector;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") FVector2D Offset = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") FVector2D Recoil = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") FVector2D Cone = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") float Spread = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") float MovementError = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") float Stability = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") int32 Sequence = 0;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") int64 Tick = 0;
    UPROPERTY(BlueprintReadOnly, Category="Pulse") bool bFocused = false;

    FVector DirectionFor(FRotator BaseAim) const;
};

/** Final result of one round. A shield is a hit for zero damage. Piercing effects don't
 * add extra hits. Supply actual damage after armor and overkill. */
USTRUCT(BlueprintType)
struct ARCAIM_API FArcImpact
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot") EArcHit Part = EArcHit::Miss;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot") FVector End = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot") int32 Damage = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot") bool bThroughCover = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot") float DamageScale = 1.f;
    bool HitTarget() const { return Part != EArcHit::Miss && Part != EArcHit::World; }
};

USTRUCT(BlueprintType)
struct ARCAIM_API FArcShotTally
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Tally") int32 Shots = 0;
    UPROPERTY(BlueprintReadOnly, Category="Tally") int32 Hits = 0;
    UPROPERTY(BlueprintReadOnly, Category="Tally") int32 Headshots = 0;
    UPROPERTY(BlueprintReadOnly, Category="Tally") int32 Damage = 0;

    void Reset() { *this = FArcShotTally(); }
    void Record(const FArcImpact& Result);
    static int32 Percent(int32 Part, int32 Whole);
    int32 HitRate() const { return Percent(Hits, Shots); }
    int32 HeadshotRate() const { return Percent(Headshots, Hits); }
    FString Text() const;
};

USTRUCT(BlueprintType)
struct ARCAIM_API FArcShotSample
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Shot") FArcAimPulse Pulse;
    UPROPERTY(BlueprintReadOnly, Category="Shot") FArcImpact Impact;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FArcShotEvent, const FArcShotSample&, Sample);

/** For custom level geometry, feed ordered entry/exit distances (cm) of penetrable
 * surfaces. Density is cost per cm. Unclassified level geometry remains solid. */
struct ARCAIM_API FArcShotPath
{
    static constexpr double Budget = 100.;
    double Spent = 0.;
    double LastExit = 0.;
    double LastDensity = 0.;
    bool Cross(double Entry, double Exit, double Density);
    double DamageScale() const;
};

/** The cosmetic beam closes toward a fixed world endpoint, independently of the hit query. */
struct ARCAIM_API FArcTracer
{
    FVector From = FVector::ZeroVector;
    FVector To = FVector::ZeroVector;
    float Life = 0.f;
    float Duration = 0.f;
    float Delay = 0.f;
    float Intensity = 1.f;
    float Alpha = 1.f;
    FVector AimPoint = FVector::ZeroVector;
    bool bOpen = false, bNeedsMuzzle = false;
};

struct ARCAIM_API FArcTracerPool
{
    static constexpr int32 Size = 8;
    static constexpr float Span = .025f;
    static constexpr float Speed = 20000.f;
    static constexpr double BeamLength = 10000.;
    static constexpr double ForwardOffset = 10.;
    static constexpr double HalfWidth = 2.;
    FArcTracer Items[Size];
    int32 Next = 0;

    FArcTracer& Launch(const FVector& From, const FVector& To, float Stability = 0.f, int64 Tick = 0, float Delay = 0.f);
    void Advance(float Seconds);
    void Clear();
    int32 Live() const;
    static bool Segment(const FArcTracer& Tracer, float& Tail, float& Head, float& Heat);
    static FVector ProjectMuzzle(const UCameraComponent* Camera, const USceneComponent* Muzzle);
    void Draw(UCanvas* Canvas) const;
};
