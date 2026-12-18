#include "ArcAimPawn.h"
#include "ArcAimComponent.h"
#include "ArcAimRifleComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"

AArcAimPawn::AArcAimPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    Aim = CreateDefaultSubobject<UArcAimComponent>(TEXT("ArcAim"));
    Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    SetRootComponent(Capsule);
    Capsule->InitCapsuleSize(Aim->Profile.Radius,Aim->Profile.HalfHeight);
    Capsule->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
    Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Capsule);
    Camera->SetRelativeLocation(FVector(0.,0.,Aim->Profile.StandEye-Aim->Profile.HalfHeight));
    Camera->bUsePawnControlRotation = false;
    ModelRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ModelRoot"));
    ModelRoot->SetupAttachment(Camera);
    Rifle = CreateDefaultSubobject<UArcAimRifleComponent>(TEXT("DefaultRifle"));
    Rifle->SetupAttachment(ModelRoot);
    Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
    Muzzle->SetupAttachment(ModelRoot);
    Muzzle->SetRelativeLocation(FVector(65.,0.,0.));
}

void AArcAimPawn::BeginPlay()
{
    Super::BeginPlay();
    TArray<USceneComponent*> Parts;
    ModelRoot->GetChildrenComponents(true,Parts);
    const bool bCustomMesh = Parts.ContainsByPredicate([this](const USceneComponent* Part)
    {
        return Part != Rifle.Get() && Part->IsA<UMeshComponent>();
    });
    bRifleMounted = bUseDefaultRifle && !bCustomMesh && Rifle->GetStaticMesh();
    Rifle->SetVisibility(bRifleMounted);
    if (bRifleMounted) Muzzle->SetRelativeLocation(FVector(UArcAimRifleComponent::MuzzleX,0.,0.));
    Capsule->SetCapsuleSize(Aim->Profile.Radius,Aim->Profile.HalfHeight);
    Aim->ResetMovement(GetActorLocation()-FVector::UpVector*Capsule->GetScaledCapsuleHalfHeight());
    if (APlayerController* PC = Cast<APlayerController>(GetController())) AddTickPrerequisiteActor(PC);
}

void AArcAimPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    SetOverlayHUD(nullptr);
    Super::EndPlay(Reason);
}

void AArcAimPawn::UnPossessed()
{
    SetOverlayHUD(nullptr);
    Super::UnPossessed();
}

void AArcAimPawn::SetOverlayHUD(AHUD* HUD)
{
    if (OverlayHUD.Get() == HUD) return;
    if (AHUD* Previous = OverlayHUD.Get())
    {
        Previous->RemovePostRenderedActor(this);
        if (bEnabledOverlays) Previous->bShowOverlays = false;
    }
    OverlayHUD = HUD;
    if (HUD)
    {
        // Actor overlays receive the per-player scene canvas. OnHUDPostRender supplies
        // a debug canvas, which can be missing from game renders and screenshots.
        bEnabledOverlays = !HUD->bShowOverlays;
        HUD->bShowOverlays = true;
        HUD->AddPostRenderedActor(this);
    }
}

void AArcAimPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController() || !PC->PlayerInput) return;
    SetOverlayHUD(PC->GetHUD());

    const double Half = Capsule->GetScaledCapsuleHalfHeight();
    const FVector Feet = GetActorLocation()-FVector::UpVector*Half;
    if (!Feet.Equals(Aim->Motion.Feet,.01)) Aim->ResetMovement(Feet,false);
    TArray<FArcAimPulse> Pulses;
    const auto Base = Aim->AdvancePlayer(DeltaSeconds,PC->GetControlRotation().GetNormalized(),Aim->ReadInput(PC),Pulses);
    PC->SetControlRotation(Base);
    SetActorLocation(Aim->Motion.Feet+FVector::UpVector*Half);
    Camera->SetWorldLocation(Aim->EyeLocation());
    int32 Width = 0, Height = 0;
    PC->GetViewportSize(Width,Height);
    FArcAimView View = Aim->BuildView(Base,Height > 0 ? float(Width)/Height : 16.f/9.f);
    if (bRifleMounted) View = UArcAimRifleComponent::FitRifle(View,Aim->Focus);
    Aim->PresentView(View,Camera,ModelRoot);
    Reticle = View.ReticleUV;
    for (const auto& Pulse : Pulses)
        Aim->ResolveShot(Pulse,FArcTracerPool::ProjectMuzzle(Camera,Muzzle),bApplyDamage);
}

FVector AArcAimPawn::GetVelocity() const { return Aim ? Aim->Motion.Velocity : FVector::ZeroVector; }
FVector AArcAimPawn::GetPawnViewLocation() const { return Camera ? Camera->GetComponentLocation() : GetActorLocation(); }

float AArcAimPawn::TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    const float Accepted = Super::TakeDamage(Damage,DamageEvent,EventInstigator,DamageCauser);
    if (bTagOnDamage && Accepted > 0.f)
    {
        const bool ThroughCover = DamageEvent.DamageTypeClass &&
            DamageEvent.DamageTypeClass->IsChildOf(UArcAimCoverDamage::StaticClass());
        Aim->ApplyTag(ThroughCover ? EArcTag::ThroughCover : EArcTag::Heavy);
    }
    return Accepted;
}

void AArcAimPawn::PostRenderFor(APlayerController* PC, UCanvas* Canvas, FVector CameraPosition, FVector CameraDir)
{
    Super::PostRenderFor(PC,Canvas,CameraPosition,CameraDir);
    AHUD* HUD = OverlayHUD.Get();
    if (!HUD || !Canvas || !PC || PC != GetController() || PC->GetHUD() != HUD) return;
    const float Scale = FMath::Max(.5f,Canvas->SizeY/900.f);
    Aim->DrawTracers(Canvas,Camera,Muzzle);
    if (!bDrawReticle) return;
    const FVector2D Center(Reticle.X*Canvas->SizeX,Reticle.Y*Canvas->SizeY);
    for (const FVector2D Direction : {FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
    {
        const auto From = Center+Direction*(3.*Scale);
        const auto To = Center+Direction*(9.*Scale);
        HUD->DrawLine(From.X,From.Y,To.X,To.Y,FLinearColor::Black,4.f*Scale);
        HUD->DrawLine(From.X,From.Y,To.X,To.Y,FLinearColor(.22f,1.f,.75f),2.f*Scale);
    }
}
