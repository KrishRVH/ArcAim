#include "ArcAimShots.h"
#include "ArcAimComponent.h"
#include "ArcAimCurves.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"

FVector FArcAimPulse::DirectionFor(FRotator BaseAim) const
{
    // Offset-only pulses from older callers are still accepted.
    if (!Tick && Recoil.IsZero() && Cone.IsZero())
        return FRotator(BaseAim.Pitch+Offset.Y,BaseAim.Yaw+Offset.X,0.).Vector();
    const FVector Axis = FRotator(BaseAim.Pitch+Recoil.Y,BaseAim.Yaw+Recoil.X,0.).Vector();
    const FVector Reference = FMath::Abs(Axis.Z) < .99 ? FVector::UpVector : FVector::RightVector;
    const FVector Right = FVector::CrossProduct(Reference,Axis).GetSafeNormal();
    const FVector Down = FVector::CrossProduct(Right,Axis);
    return (Axis + Right*Cone.X + Down*Cone.Y).GetSafeNormal();
}

bool UArcAimComponent::TracePulse(FVector Origin, FRotator BaseAim, const FArcAimPulse& Pulse,
    FHitResult& Result, float Distance) const
{
    Result = FHitResult();
    if (!GetWorld() || !(Distance > 0.f)) return false;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(ArcAim),true,GetOwner());
    return GetWorld()->LineTraceSingleByChannel(Result, Origin, Origin + Pulse.DirectionFor(BaseAim)*Distance,
        ECC_Visibility, Params);
}

namespace ArcAim
{
    static const FArcShotSample* Recorded(const TArray<FArcShotSample>& History, int64 Tick)
    {
        if (Tick <= 0) return nullptr;
        return History.FindByPredicate([Tick](const FArcShotSample& Entry){ return Entry.Pulse.Tick == Tick; });
    }

    static EArcHit Classify(const FHitResult& Hit)
    {
        const auto* Part = Hit.GetComponent();
        const AActor* Actor = Hit.GetActor();
        if (!Part || !Actor) return EArcHit::World;
        if (Part->ComponentHasTag(TEXT("ArcAim.Shield"))) return EArcHit::Shield;
        if (Part->ComponentHasTag(TEXT("ArcAim.Head")) || Hit.BoneName == TEXT("head")) return EArcHit::Head;
        if (Part->ComponentHasTag(TEXT("ArcAim.Legs"))) return EArcHit::Legs;
        return Actor->IsA<APawn>() || Actor->ActorHasTag(TEXT("ArcAim.Target")) ? EArcHit::Body : EArcHit::World;
    }

    static double CoverDensity(const UPrimitiveComponent* Part)
    {
        if (!Part) return -1.;
        if (Part->ComponentHasTag(TEXT("ArcAim.Glass"))) return .2;
        if (Part->ComponentHasTag(TEXT("ArcAim.Light"))) return .25;
        if (Part->ComponentHasTag(TEXT("ArcAim.Medium"))) return .333;
        if (Part->ComponentHasTag(TEXT("ArcAim.Dense"))) return 1.;
        if (Part->ComponentHasTag(TEXT("ArcAim.Heavy"))) return 2.;
        return -1.;
    }
}

FArcImpact UArcAimComponent::ResolveShot(const FArcAimPulse& Pulse, FVector Muzzle, bool bApplyDamage)
{
    if (const auto* Previous = ArcAim::Recorded(RecentShots,Pulse.Tick)) return Previous->Impact;
    FArcImpact Impact;
    UWorld* World = GetWorld();
    const FVector End = Pulse.Origin + Pulse.Direction*Profile.TraceDistance;
    Impact.End = End;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ArcAimShot),true,GetOwner());
    FArcShotPath Path;
    FHitResult Hit;
    while (World && World->LineTraceSingleByChannel(Hit,Pulse.Origin,End,ECC_Visibility,Params))
    {
        UPrimitiveComponent* Part = Hit.GetComponent();
        const double Density = ArcAim::CoverDensity(Part);
        // Penetration is opt-in per convex component. An unknown surface always stops a shot.
        FHitResult Exit;
        if (Density >= 0. && Part->LineTraceComponent(Exit,End,Pulse.Origin,Params) &&
            Path.Cross(Hit.Distance,FVector::Dist(Pulse.Origin,Exit.ImpactPoint),Density))
        {
            Params.AddIgnoredComponent(Part);
            continue;
        }
        Impact.End = Hit.ImpactPoint;
        Impact.Part = ArcAim::Classify(Hit);
        Impact.bThroughCover = Path.LastExit > 0.;
        Impact.DamageScale = float(Path.DamageScale());
        const float Requested = DamageFor(Impact.Part)*Impact.DamageScale;
        Impact.Damage = FMath::RoundToInt(Requested);
        if (bApplyDamage && Requested > 0.f)
        {
            const APawn* OwnerPawn = Cast<APawn>(GetOwner());
            const float Accepted = UGameplayStatics::ApplyPointDamage(Hit.GetActor(),Requested,Pulse.Direction,
                Hit,OwnerPawn ? OwnerPawn->GetController() : nullptr,GetOwner(),
                Impact.bThroughCover ? UArcAimCoverDamage::StaticClass() : UDamageType::StaticClass());
            Impact.Damage = FMath::Clamp(FMath::RoundToInt(Accepted),0,Impact.Damage);
        }
        break;
    }
    if (Impact.Part == EArcHit::Miss) Impact.bThroughCover = Path.LastExit > 0.;
    RecordShot(Pulse,Impact,Muzzle);
    return Impact;
}

int32 UArcAimComponent::DamageFor(EArcHit Part, float Health) const
{
    const int32 Damage = Part == EArcHit::Head ? Profile.HeadDamage : Part == EArcHit::Legs ?
        Profile.LegDamage : Part == EArcHit::Body ? Profile.BodyDamage : 0;
    return FMath::Clamp(FMath::CeilToInt(Health),0,FMath::Max(0,Damage));
}

bool FArcShotPath::Cross(double Entry, double Exit, double Density)
{
    if (Entry < LastExit || Exit <= Entry || Density < 0. || !FMath::IsFinite(Exit)) return false;
    const double Cost = (LastDensity > 0. ? (Entry-LastExit)*LastDensity : 0.) + (Exit-Entry)*Density;
    if (!(Spent+Cost < Budget)) return false;
    Spent += Cost;
    LastExit = Exit;
    LastDensity = Density;
    return true;
}

double FArcShotPath::DamageScale() const
{
    const double Used = Spent*100./Budget;
    if (Used <= 1.) return ArcAim::Hermite(Used,0.,1.,1.,.9,-.013783688,0.);
    if (Used <= 25.) return FMath::Lerp(.9,.6,(Used-1.)/24.);
    if (Used <= 50.) return FMath::Lerp(.6,.5,(Used-25.)/25.);
    if (Used <= 99.) return FMath::Lerp(.5,.3,(Used-50.)/49.);
    return ArcAim::Hermite(Used,99.,100.,.3,0.,.0062231096,0.);
}

void FArcShotTally::Record(const FArcImpact& Result)
{
    ++Shots;
    if (!Result.HitTarget()) return;
    ++Hits;
    if (Result.Part == EArcHit::Head) ++Headshots;
    if (Result.Part != EArcHit::Shield) Damage += FMath::Max(0,Result.Damage);
}

int32 FArcShotTally::Percent(int32 Part, int32 Whole)
{
    if (Whole <= 0 || Part <= 0) return 0;
    if (Part >= Whole) return 100;
    return FMath::Clamp(FMath::RoundToInt(100.*Part/Whole),1,99);
}

FString FArcShotTally::Text() const
{
    return FString::Printf(TEXT("Hit rate  %d%%  (%d of %d shots)      /      Headshots  %d%% of hits  (%d)      /      %d damage"),
        HitRate(),Hits,Shots,HeadshotRate(),Headshots,Damage);
}

void UArcAimComponent::RecordShot(const FArcAimPulse& Pulse, const FArcImpact& Impact, FVector Muzzle)
{
    // A Vandal emits at most one pulse per tick. Tick zero also supports externally resolved rays.
    if (ArcAim::Recorded(RecentShots,Pulse.Tick)) return;
    FArcShotSample Sample;
    Sample.Pulse = Pulse;
    Sample.Impact = Impact;
    if (!Impact.HitTarget() || Impact.Part == EArcHit::Shield) Sample.Impact.Damage = 0;
    else Sample.Impact.Damage = FMath::Max(0,Impact.Damage);
    Tally.Record(Sample.Impact);
    const int32 Limit = FMath::Clamp(Profile.Capacity,1,128);
    if (RecentShots.Num() >= Limit) RecentShots.RemoveAt(0,RecentShots.Num()-Limit+1,EAllowShrinking::No);
    RecentShots.Add(Sample);

    if (bTracers)
    {
        const bool bMiss = Impact.Part == EArcHit::Miss;
        const FVector End = bMiss ? Pulse.Origin+Pulse.Direction*FArcTracerPool::BeamLength : Impact.End;
        const float Delay = Pulse.Tick > 0 && Pulse.Tick == Ticks ? float((1.-Remainder)*TickSeconds) : 0.f;
        auto& T = Tracers.Launch(Muzzle,End,Pulse.Stability,Pulse.Tick,Delay);
        T.AimPoint = End;
        T.bOpen = bMiss;
        T.bNeedsMuzzle = Pulse.Tick > 0;
        PlaceTracer(T,Muzzle);
    }
    OnShot.Broadcast(Sample);
}
