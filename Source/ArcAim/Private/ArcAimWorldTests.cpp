#include "ArcAimTestDriver.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "ArcAimPawn.h"
#include "ArcAimRifleComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"

namespace ArcAimTests
{
    // No host project map, game mode, input context or assets.
    struct FRoom
    {
        TStrongObjectPtr<UWorld> World;
        AArcAimPawn* Pawn;

        explicit FRoom(FName Name)
            : World(UWorld::CreateWorld(EWorldType::Game,false,Name,nullptr,false))
            , Pawn(World.IsValid() ? World->SpawnActor<AArcAimPawn>() : nullptr)
        {
            if (Pawn) Pawn->SetActorLocation(FVector(0.,0.,98.));
        }

        ~FRoom() { if (World.IsValid()) World->DestroyWorld(false); }

        UBoxComponent* Box(FVector Center, FVector Extent)
        {
            AActor* Actor = World->SpawnActor<AActor>();
            auto* Body = NewObject<UBoxComponent>(Actor);
            Actor->SetRootComponent(Body);
            Body->InitBoxExtent(Extent);
            Body->SetWorldLocation(Center);
            Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Body->SetCollisionResponseToAllChannels(ECR_Block);
            Body->RegisterComponent();
            return Body;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcRifleTest, "ArcAim.Integration.DefaultRifle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcRifleTest::RunTest(const FString&)
{
    ArcAimTests::FRoom Room(TEXT("ArcAimRifle"));
    auto* P = Room.Pawn;
    if (!TestNotNull(TEXT("spawn"),P)) return false;
    const UStaticMesh* Mesh = P->Rifle->GetStaticMesh();
    if (!TestNotNull(TEXT("bundled mesh is loaded"),Mesh)) return false;
    TestTrue(TEXT("default mount"),P->bUseDefaultRifle && P->Rifle->GetAttachParent()==P->ModelRoot);
    TestEqual(TEXT("does not participate in traces"),P->Rifle->GetCollisionEnabled(),ECollisionEnabled::NoCollision);
    TestTrue(TEXT("muzzle at barrel tip"),FMath::IsNearlyEqual(Mesh->GetBoundingBox().Max.X,UArcAimRifleComponent::MuzzleX,.01));
    TestTrue(TEXT("material slots"),Mesh->GetStaticMaterials().Num()>=5);
    for (const auto& Slot : Mesh->GetStaticMaterials())
        TestTrue(TEXT("material is self contained"),Slot.MaterialInterface && Slot.MaterialInterface->GetPathName().StartsWith(TEXT("/ArcAim/")));
    const auto Base = P->Aim->BuildView(FRotator::ZeroRotator,16.f/9.f);
    const auto Hip = UArcAimRifleComponent::FitRifle(Base,0.f);
    TestTrue(TEXT("hip mount"),Hip.ModelPosition.Equals({26.9,13.2,-9.5},.01));
    TestTrue(TEXT("mount does not move reticle"),Hip.ReticleUV.Equals(Base.ReticleUV));
    P->DispatchBeginPlay();
    TestTrue(TEXT("rifle visible"),P->Rifle->IsVisible());
    TestTrue(TEXT("aligned muzzle"),P->Muzzle->GetRelativeLocation().Equals({88.2,0.,0.},.01));
    auto* Other = Room.World->SpawnActor<AArcAimPawn>(FVector(400.,0.,98.),FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("second pawn"),Other)) return false;
    auto* Custom = NewObject<UStaticMeshComponent>(Other);
    Custom->SetupAttachment(Other->ModelRoot);
    Custom->RegisterComponent();
    Other->Muzzle->SetRelativeLocation(FVector(42.,0.,0.));
    Other->DispatchBeginPlay();
    TestFalse(TEXT("custom mesh replaces rifle"),Other->Rifle->IsVisible());
    TestTrue(TEXT("preserves custom muzzle"),Other->Muzzle->GetRelativeLocation().Equals({42.,0.,0.}));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcEngineCollision, "ArcAim.Integration.EngineCollision",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcEngineCollision::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FRoom Room(TEXT("ArcAimCollision"));
    if (!TestNotNull(TEXT("optional pawn"),Room.Pawn)) return false;
    auto* P = Room.Pawn;
    FDriver D(P->Aim);
    TestEqual(TEXT("unscaled capsule"),P->Capsule->GetScaledCapsuleHalfHeight(),98.f);
    TestTrue(TEXT("eye from capsule"),P->GetPawnViewLocation().Equals({0.,0.,175.}));
    TestTrue(TEXT("muzzle follows first-person anchor"),P->Muzzle->GetAttachParent()==P->ModelRoot);
    Room.Box({0.,0.,-10.},{1800.,1800.,10.});
    Room.Box({300.,0.,200.},{10.,1200.,200.});
    Room.Box({0.,0.,260.},{200.,200.,10.});
    D.Input.bJumpPressed = true;
    D.Until(20);
    TestTrue(TEXT("blocked jump descends below 250 cm ceiling"),
        D.Aim->Motion.Feet.Z > 30. && D.Aim->Motion.Feet.Z < 54.5 && P->GetVelocity().Z < 0.);
    D.Until(128);
    TestTrue(TEXT("back on engine floor"),D.Aim->Motion.bGrounded);
    Near(*this,D.Tick,TEXT("standing height"),D.Aim->Motion.Feet.Z,0.,.25);
    D.Input.Move.X = 1.;
    D.Until(248);
    Near(*this,D.Tick,TEXT("wall contact"),D.Aim->Motion.Feet.X,248.,.35);
    Near(*this,D.Tick,TEXT("blocked speed"),P->GetVelocity().X,0.,.01);
    Near(*this,D.Tick,TEXT("accuracy uses blocked speed"),D.Aim->MoveError,0.);
    D.Input.Move.Y = 1.;
    double AlongWall = 0.;
    while (D.Tick < 340)
    {
        D.Step();
        AlongWall += P->GetVelocity().Y/128.;
    }
    Near(*this,D.Tick,TEXT("no drag from contact padding"),D.Aim->Motion.Feet.Y,AlongWall,.01);
    TestTrue(TEXT("slide keeps tangential movement"),
        D.Aim->Motion.Feet.Y > 120. && D.Aim->Motion.Feet.X < 249. && D.Aim->Motion.bGrounded);

    // At the other end of the room a low stair is followed by a ledge taller than the step cap.
    Room.Box({0.,-480.,12.},{500.,100.,12.});
    Room.Box({0.,-640.,52.},{500.,60.,52.});
    D.Aim->ResetMovement({0.,-240.,0.});
    D.Input.Move = {0.,-1.};
    D.Until(468);
    Near(*this,D.Tick,TEXT("24 cm stair"),D.Aim->Motion.Feet.Z,24.,.35);
    Near(*this,D.Tick,TEXT("80 cm wall beyond stair"),D.Aim->Motion.Feet.Y,-538.,.35);
    TestTrue(TEXT("stair supported"),D.Aim->Motion.bGrounded);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcSurfaceProbeTest, "ArcAim.Integration.SurfaceProbe",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcSurfaceProbeTest::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Aim->SurfaceProbe.BindLambda([](const FVector& Feet)
    {
        FArcSurface S;
        S.Floor = Feet.X >= 70. && Feet.Y < 160. ? 40. : -60.;
        S.Ceiling = Feet.Y < 50. ? 275. : 600.;
        S.bBlocked = Feet.X > 140.;
        return S;
    });
    D.Aim->ResetMovement({80.,0.,40.});
    D.Input.bJumpPressed = true;
    D.Step();
    double Highest = 0.;
    while (D.Tick < 60)
    {
        D.Step();
        Highest = FMath::Max(Highest,D.Aim->Motion.Feet.Z);
    }
    Near(*this,60,TEXT("custom ceiling"),Highest,79.);
    TestTrue(TEXT("ceiling cancels ascent"),D.Aim->Motion.bGrounded);
    D.Input.Move = {1.,0.};
    D.Until(130);
    TestTrue(TEXT("custom wall"),D.Aim->Motion.Feet.X <= 140. && D.Aim->Motion.Feet.X > 135.);
    Near(*this,130,TEXT("blocked speed"),D.Aim->Motion.Velocity.X,0.);
    D.Input.Move = {1.,1.};
    bool Fell = false;
    for (int32 I=0; I<200; ++I)
    {
        D.Step();
        Fell |= D.Aim->Motion.Velocity.Z < 0. && !D.Aim->Motion.bGrounded;
    }
    TestTrue(TEXT("step down beyond 45 cm free falls"),Fell);
    Near(*this,D.Tick,TEXT("lower floor"),D.Aim->Motion.Feet.Z,-60.);
    TestTrue(TEXT("custom slide"),D.Aim->Motion.Feet.Y > 200. && D.Aim->Motion.Feet.X <= 140.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcHitscanAndCover, "ArcAim.Integration.HitscanAndCover",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcHitscanAndCover::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FRoom Room(TEXT("ArcAimShots"));
    if (!TestNotNull(TEXT("shot pawn"),Room.Pawn)) return false;
    FDriver D(Room.Pawn->Aim);
    auto* Target = Room.Box({950.,0.,175.},{50.,70.,40.});
    Target->GetOwner()->Tags.Add(TEXT("ArcAim.Target"));
    auto* Cover = Room.Box({350.,0.,175.},{50.,70.,40.});
    FArcAimPulse P;
    P.Origin = D.Aim->EyeLocation();
    P.Direction = FVector::ForwardVector;
    const FVector Muzzle(60.,10.,162.);
    FHitResult Hit;
    TestTrue(TEXT("trace without bookkeeping"),D.Aim->TracePulse(P.Origin,FRotator::ZeroRotator,P,Hit));
    TestEqual(TEXT("first blocking component"),Hit.GetComponent(),static_cast<UPrimitiveComponent*>(Cover));
    TestEqual(TEXT("plain trace creates no statistics"),D.Aim->Tally.Shots,0);
    auto Shoot = [&]()
    {
        ++P.Tick;
        return D.Aim->ResolveShot(P,Muzzle,false);
    };
    auto I = Shoot();
    TestEqual(TEXT("ordinary geometry is solid"),I.Part,EArcHit::World);
    Near(*this,1,TEXT("first wall"),I.End.X,300.,.01);
    Cover->ComponentTags.Add(TEXT("ArcAim.Light"));
    I = Shoot();
    TestEqual(TEXT("behind light cover"),I.Part,EArcHit::Body);
    TestEqual(TEXT("100 cm of light cover"),I.Damage,24);
    TestTrue(TEXT("penetration telemetry"),I.bThroughCover && FMath::IsNearlyEqual(I.DamageScale,.6f));
    Near(*this,2,TEXT("first target face"),I.End.X,900.,.01);
    Cover->ComponentTags.Reset();
    Cover->ComponentTags.Add(TEXT("ArcAim.Dense"));
    TestEqual(TEXT("complete budget stops the shot"),Shoot().Part,EArcHit::World);
    Cover->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Target->ComponentTags.Add(TEXT("ArcAim.Legs"));
    TestEqual(TEXT("leg tag"),Shoot().Damage,34);
    Target->ComponentTags.Reset();
    Target->ComponentTags.Add(TEXT("ArcAim.Head"));
    I = Shoot();
    TestEqual(TEXT("head tag"),I.Damage,160);
    TestTrue(TEXT("tracer shares resolved endpoint"),D.Aim->Tracers.Items[4].To.Equals(I.End));
    Target->ComponentTags.Add(TEXT("ArcAim.Shield"));
    TestEqual(TEXT("shield takes priority"),Shoot().Part,EArcHit::Shield);
    Target->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TestEqual(TEXT("open shot"),Shoot().Part,EArcHit::Miss);
    TestEqual(TEXT("shots"),D.Aim->Tally.Shots,7);
    TestEqual(TEXT("including shield"),D.Aim->Tally.Hits,4);
    TestEqual(TEXT("one head hit"),D.Aim->Tally.Headshots,1);
    TestEqual(TEXT("actual potential after cover"),D.Aim->Tally.Damage,218);
    TestEqual(TEXT("rounded hit rate"),D.Aim->HitRate(),57);
    TestEqual(TEXT("heads per hit"),D.Aim->HeadshotRate(),25);
    // A world obstruction between the muzzle and its 10 cm forward adjustment only hides the beam.
    Room.Box({65.,10.,162.},{1.,4.,4.});
    const int32 Before = D.Aim->Tracers.Live();
    TestEqual(TEXT("eye ray remains clear"),Shoot().Part,EArcHit::Miss);
    TestEqual(TEXT("no beam through obstruction"),D.Aim->Tracers.Live(),Before);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcPointDamage, "ArcAim.Integration.PointDamage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcPointDamage::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FRoom Room(TEXT("ArcAimDamage"));
    if (!TestNotNull(TEXT("shooter"),Room.Pawn)) return false;
    // APawn accepts damage only in a world with an authority game mode.
    Room.World->SetGameInstance(NewObject<UGameInstance>(GEngine));
    Room.World->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
    if (!TestTrue(TEXT("authority game mode"),Room.World->SetGameMode(FURL()))) return false;
    auto* Target = Room.World->SpawnActor<AArcAimPawn>(FVector(900.,0.,98.),FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("target"),Target)) return false;
    auto* Cover = Room.Box({300.,0.,98.},{50.,60.,80.});
    Cover->ComponentTags.Add(TEXT("ArcAim.Light"));
    FArcAimPulse Pulse;
    Pulse.Origin = FVector(0.,0.,98.);
    Pulse.Tick = 1;
    auto* Aim = Room.Pawn->Aim.Get();
    auto Result = Aim->ResolveShot(Pulse,Pulse.Origin);
    TestEqual(TEXT("covered point damage"),Result.Damage,24);
    TestEqual(TEXT("covered hit tag"),Target->Aim->Motion.Tag,EArcTag::ThroughCover);
    Target->Aim->ApplyTag(EArcTag::None);
    Cover->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Result = Aim->ResolveShot(Pulse,Pulse.Origin);
    TestEqual(TEXT("replaying the same pulse returns the same impact"),Result.Damage,24);
    TestEqual(TEXT("no repeated damage event"),Target->Aim->Motion.Tag,EArcTag::None);
    Pulse.Tick = 2;
    Result = Aim->ResolveShot(Pulse,Pulse.Origin);
    TestEqual(TEXT("direct hit"),Result.Damage,40);
    TestEqual(TEXT("direct tag"),Target->Aim->Motion.Tag,EArcTag::Heavy);
    TestEqual(TEXT("one tally per pulse"),Aim->Tally.Damage,64);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcStockPawn, "ArcAim.Integration.StockPawn",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcStockPawn::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FRoom Room(TEXT("ArcAimLocalPlayer"));
    auto* Pawn = Room.Pawn;
    if (!TestNotNull(TEXT("pawn"),Pawn)) return false;
    auto* PC = Room.World->SpawnActor<APlayerController>();
    if (!TestNotNull(TEXT("local player controller"),PC)) return false;
    Room.Box({0.,0.,-10.},{1800.,1800.,10.});
    Room.Box({920.,0.,175.},{20.,70.,40.})->GetOwner()->Tags.Add(TEXT("ArcAim.Target"));
    PC->SetAsLocalPlayerController();
    PC->PlayerInput = NewObject<UPlayerInput>(PC);
    PC->Possess(Pawn);
    // This isolated world has no ULocalPlayer or net connection for a ClientSetHUD RPC.
    FActorSpawnParameters SpawnInfo;
    SpawnInfo.Owner = PC;
    PC->MyHUD = Room.World->SpawnActor<AHUD>(SpawnInfo);
    AHUD* HUD = PC->GetHUD();
    if (!TestNotNull(TEXT("standard HUD"),HUD)) return false;
    HUD->bShowOverlays = false;
    Pawn->Aim->ResetAim();
    const auto Key = [PC](FKey K, EInputEvent Event)
    {
        PC->PlayerInput->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            K,Event,FPlatformTime::Cycles64()));
    };
    const auto Frame = [PC,Pawn]()
    {
        PC->PlayerInput->ProcessInputStack({},1.f/128,false);
        Pawn->Tick(1.f/128);
    };
    Key(EKeys::W,IE_Pressed);
    Key(EKeys::RightMouseButton,IE_Pressed);
    Key(EKeys::LeftMouseButton,IE_Pressed);
    Frame();
    TestTrue(TEXT("possessed"),Pawn->IsLocallyControlled());
    TestTrue(TEXT("tracer and sight registered on the scene canvas"),
        HUD->bShowOverlays && HUD->PostRenderedActors.Contains(Pawn));
    TestEqual(TEXT("automatic resolution"),Pawn->Aim->Tally.Hits,1);
    TestEqual(TEXT("standard feedback"),Pawn->Aim->Tracers.Live(),1);
    TestEqual(TEXT("magazine after tap"),Pawn->Aim->Ammo,24);
    Key(EKeys::RightMouseButton,IE_Released);
    Key(EKeys::LeftMouseButton,IE_Released);
    for (int32 I=1; I<100; ++I) Frame();
    Near(*this,100,TEXT("focused pawn position"),Pawn->GetActorLocation().X,260.19410587);
    Near(*this,100,TEXT("stock camera FOV"),Pawn->Camera->FieldOfView,82.4);
    TestTrue(TEXT("stock camera eye"),Pawn->GetPawnViewLocation().Equals(Pawn->Aim->EyeLocation()));
    TestTrue(TEXT("base control rotation"),PC->GetControlRotation().IsNearlyZero());
    Key(EKeys::W,IE_Released);
    Key(EKeys::SpaceBar,IE_Pressed);
    Frame();
    TestTrue(TEXT("jump input"),Pawn->GetVelocity().Z>665. && !Pawn->Aim->Motion.bGrounded);
    PC->UnPossess();
    TestFalse(TEXT("no stale overlay"),HUD->PostRenderedActors.Contains(Pawn));
    TestFalse(TEXT("restore prior HUD setting"),bool(HUD->bShowOverlays));
    HUD->bShowOverlays = true;
    PC->Possess(Pawn);
    Frame();
    TestTrue(TEXT("overlay reattached"),HUD->PostRenderedActors.Contains(Pawn));
    PC->UnPossess();
    TestTrue(TEXT("preserve enabled overlays"),bool(HUD->bShowOverlays));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcSlopes, "ArcAim.Integration.Slopes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcSlopes::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FRoom Room(TEXT("ArcAimSlopes"));
    if (!TestNotNull(TEXT("slope pawn"),Room.Pawn)) return false;
    auto* Ramp = Room.Box({0.,0.,0.},{800.,300.,10.});
    FDriver D(Room.Pawn->Aim);
    const double R = D.Aim->Profile.Radius;
    for (const int32 Angle : {25,60})
    {
        Ramp->SetWorldRotation(FRotator(double(Angle),0.,0.));
        D.Aim->ResetMovement({0.,0.,150.},false);
        D.Until(D.Tick+90);
        const auto& M = D.Aim->Motion;
        const double Distance = FVector::DotProduct(M.Feet+FVector::UpVector*R,Ramp->GetUpVector());
        Near(*this,D.Tick,TEXT("capsule stays outside ramp"),Distance,10.+R,.4);
        if (Angle == 25)
        {
            TestTrue(TEXT("walkable face supports player"),M.bGrounded);
            D.Input.Move.X = 1.;
            D.Until(D.Tick+50);
            TestTrue(TEXT("travels uphill"),M.bGrounded && M.Feet.Z > 65.);
            D.Input = {};
        }
        else
        {
            TestFalse(TEXT("steep face does not support standing"),M.bGrounded);
            TestTrue(TEXT("slides down without tunneling"),M.Feet.X < -100.);
        }
    }
    return true;
}
#endif
