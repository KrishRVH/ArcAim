#include "ArcAimTestDriver.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcBeamTiming, "ArcAim.Shots.BeamTiming",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcBeamTiming::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FArcTracerPool Pool;
    const FVector Start(0.,0.,175.);
    const float Intensity[] = {1.f,.1f,.02f,.02f,1.f,.1f};
    const double Alpha[] = {.85470416,.87792238,.94344107,.96173209,.82003775,.81359874};
    for (int32 I=0; I<6; ++I)
    {
        const auto& Beam = Pool.Launch(Start,Start+FVector(10000.,0.,0.),float(I)+.25f,I+1);
        Near(*this,I+1,TEXT("cycle by floor of stability"),Beam.Intensity,Intensity[I]);
        Near(*this,I+1,TEXT("per-shot brightness"),Beam.Alpha,Alpha[I],.000001);
        Near(*this,I+1,TEXT("far streak span"),Beam.Duration,.025);
    }
    Pool.Clear();
    float Tail, Head, Heat;
    auto& Short = Pool.Launch(Start,Start+FVector(100.,0.,0.),0.f,1,1.f/128);
    Near(*this,1,TEXT("200 m/s at close range"),Short.Duration,.005);
    TestFalse(TEXT("one tick delay"),Pool.Segment(Short,Tail,Head,Heat));
    Pool.Advance(1.f/256);
    TestFalse(TEXT("not born at half tick"),Pool.Segment(Short,Tail,Head,Heat));
    Pool.Advance(1.f/256);
    TestTrue(TEXT("first visible frame"),Pool.Segment(Short,Tail,Head,Heat) && Tail==0.f && Head==1.f);
    Pool.Advance(.0025f);
    TestTrue(TEXT("close streak shortens"),Pool.Segment(Short,Tail,Head,Heat));
    Near(*this,2,TEXT("tail reaches halfway"),Tail,.5);
    Near(*this,2,TEXT("lifetime color fraction"),Heat,.99583333);
    Pool.Advance(.0025f);
    TestEqual(TEXT("close beam gone"),Pool.Live(),0);
    const auto& Far = Pool.Launch(Start,Start+FVector(2000.,0.,0.));
    Pool.Advance(1.f/60);
    TestTrue(TEXT("second visible frame"),Pool.Segment(Far,Tail,Head,Heat));
    Near(*this,3,TEXT("far streak closes in 25 ms"),Tail,2./3.);
    Pool.Advance(1.f/60);
    TestEqual(TEXT("no ghost beam"),Pool.Live(),0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcWorldEndpoints, "ArcAim.Shots.WorldEndpoints",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcWorldEndpoints::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Input.bFirePressed = true;
    D.Base = D.Aim->AdvancePlayer(1.5f/128,D.Base,D.Input,D.Shots);
    if (!TestEqual(TEXT("one shot"),D.Shots.Num(),1)) return false;
    const FVector Muzzle(72.,11.,161.);
    const FArcAimPulse Pulse = D.Shots[0];
    const auto Impact = D.Aim->ResolveShot(Pulse,Muzzle,false);
    TestEqual(TEXT("worldless shot"),Impact.Part,EArcHit::Miss);
    const auto& Beam = D.Aim->Tracers.Items[0];
    Near(*this,1,TEXT("fractional tick to birth"),Beam.Delay,.5/128.,.000001);
    Near(*this,1,TEXT("muzzle adjustment"),FVector::Dist(Beam.From,Muzzle),10.);
    Near(*this,1,TEXT("open length"),FVector::Dist(Beam.To,Beam.From),10000.);
    TestTrue(TEXT("muzzle converges on eye ray"),(Beam.To-Beam.From).GetSafeNormal().Equals(
        (Pulse.Origin+Pulse.Direction*10000.-Muzzle).GetSafeNormal(),.000001));
    const FVector End = Beam.To;
    D.Input = {};
    D.Input.MouseCounts = {1500.,300.};
    D.Base = D.Aim->AdvancePlayer(.5f/128,D.Base,D.Input,D.Shots);
    TestTrue(TEXT("birth at next tick"),Beam.Delay==0.f && Beam.Life==Beam.Duration);
    TestTrue(TEXT("fixed endpoint"),Beam.To.Equals(End));
    D.Aim->Tracers.Clear();
    D.Aim->MuzzleBlocked.BindLambda([](const FVector& A, const FVector& B){ return FVector::Dist(A,B)>5.; });
    FArcImpact Hit;
    Hit.Part = EArcHit::Head;
    Hit.End = {500.,0.,177.};
    Hit.Damage = 97;
    FArcAimPulse External;
    D.Aim->RecordShot(External,Hit,Muzzle);
    TestEqual(TEXT("blocked muzzle"),D.Aim->Tracers.Live(),0);
    TestEqual(TEXT("hitscan damage unaffected by blocked cosmetic"),D.Aim->Tally.Damage,97);
    D.Aim->MuzzleBlocked.Unbind();
    Hit.End = Muzzle+FVector(3.,0.,0.);
    D.Aim->RecordShot(External,Hit,Muzzle);
    TestEqual(TEXT("no reversed beam behind the muzzle"),D.Aim->Tracers.Live(),0);

    auto* Camera = NewObject<UCameraComponent>();
    auto* Socket = NewObject<USceneComponent>();
    Camera->SetWorldLocationAndRotation(FVector(15.,25.,300.),FRotator(15.,75.,0.));
    Camera->SetEnableFirstPersonScale(true);
    Camera->SetFirstPersonScale(.5f);
    const auto View = D.Aim->BuildView(Camera->GetComponentRotation());
    D.Aim->PresentView(View,Camera,nullptr);
    const auto Transform = Camera->GetComponentTransform();
    Socket->SetWorldLocation(Transform.TransformPositionNoScale({80.,14.,-9.}));
    const FVector Local = Transform.InverseTransformPositionNoScale(FArcTracerPool::ProjectMuzzle(Camera,Socket));
    Near(*this,1,TEXT("first person scale"),Local.X,40.);
    Near(*this,1,TEXT("separate projection"),Local.Y/Local.X/FMath::Tan(FMath::DegreesToRadians(51.5)),
        14./80./FMath::Tan(FMath::DegreesToRadians(35.)),.000001);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcHistoryAndDamage, "ArcAim.Shots.HistoryAndDamage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcHistoryAndDamage::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    auto* Aim = D.Aim;
    Aim->bTracers = false;
    TestEqual(TEXT("no divide by zero"),Aim->HitRate(),0);
    TestEqual(TEXT("empty headshot denominator"),Aim->HeadshotRate(),0);
    TestEqual(TEXT("body"),Aim->DamageFor(EArcHit::Body),40);
    TestEqual(TEXT("head"),Aim->DamageFor(EArcHit::Head),160);
    TestEqual(TEXT("legs"),Aim->DamageFor(EArcHit::Legs),34);
    TestEqual(TEXT("no overkill"),Aim->DamageFor(EArcHit::Head,85),85);
    TestEqual(TEXT("no negative health"),Aim->DamageFor(EArcHit::Head,-10),0);
    FArcAimPulse Pulse;
    FArcImpact I;
    I.End = {3000.,0.,170.};
    I.Damage = 85;
    const auto Record = [&](int32 Tick, EArcHit Part)
    {
        Pulse.Tick = Tick;
        I.Part = Part;
        Aim->RecordShot(Pulse,I,FVector::ZeroVector);
    };
    Record(1,EArcHit::Head);
    Record(2,EArcHit::Shield);
    Record(3,EArcHit::World);
    Record(1,EArcHit::Head);
    TestEqual(TEXT("one resolution per firing tick"),Aim->Tally.Shots,3);
    TestEqual(TEXT("two hits including shield"),Aim->Tally.Hits,2);
    TestEqual(TEXT("actual damage only"),Aim->Tally.Damage,85);
    TestEqual(TEXT("rounded hits"),Aim->HitRate(),67);
    TestEqual(TEXT("heads per hit"),Aim->HeadshotRate(),50);
    if (!TestEqual(TEXT("unique samples"),Aim->RecentShots.Num(),3)) return false;
    TestEqual(TEXT("shield protected"),Aim->RecentShots[1].Impact.Damage,0);
    TestEqual(TEXT("world damage ignored"),Aim->RecentShots[2].Impact.Damage,0);
    for (int32 Tick=4; Tick<=50; ++Tick) Record(Tick,EArcHit::Miss);
    TestEqual(TEXT("magazine history"),Aim->RecentShots.Num(),25);
    TestEqual(TEXT("evicted oldest"),Aim->RecentShots[0].Pulse.Tick,int64(26));
    TestEqual(TEXT("cumulative tally survives eviction"),Aim->Tally.Shots,50);
    TestEqual(TEXT("feedback optional"),Aim->Tracers.Live(),0);
    Aim->ResetAim();
    TestTrue(TEXT("new round"),Aim->RecentShots.IsEmpty() && Aim->Tally.Shots==0 && Aim->Tally.Damage==0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcMaterialBudget, "ArcAim.Shots.MaterialBudget",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcMaterialBudget::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FArcShotPath Path;
    Near(*this,1,TEXT("full damage"),Path.DamageScale(),1.);
    TestTrue(TEXT("light cover"),Path.Cross(100.,200.,.25));
    Near(*this,2,TEXT("25 spent"),Path.DamageScale(),.6);
    TestTrue(TEXT("gap charges previous density"),Path.Cross(240.,255.,1.));
    Near(*this,3,TEXT("50 spent"),Path.Spent,50.);
    Near(*this,3,TEXT("50 remaining"),Path.DamageScale(),.5);
    TestFalse(TEXT("overlapping entry rejected"),Path.Cross(254.,256.,.1));
    TestFalse(TEXT("negative thickness rejected"),Path.Cross(256.,254.,1.));
    TestFalse(TEXT("stop at exhausted budget"),Path.Cross(255.,305.,1.));
    Near(*this,4,TEXT("failed crossing unchanged"),Path.Spent,50.);
    TestTrue(TEXT("last thin surface"),Path.Cross(255.,304.,1.));
    Near(*this,5,TEXT("99 spent"),Path.DamageScale(),.3);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcTrainingReserve, "ArcAim.Shots.TrainingReserve",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcTrainingReserve::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Aim->Profile.bTrainingReserve = true;
    D.Input.bFireHeld = true;
    D.Until(317);
    D.Input.bFireHeld = false;
    D.Until(637);
    TestEqual(TEXT("training magazine"),D.Aim->Ammo,25);
    TestEqual(TEXT("trainer keeps reserve display"),D.Aim->Spare,50);
    return true;
}
#endif
