#include "ArcAimRifleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

UArcAimRifleComponent::UArcAimRifleComponent()
{
    SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
    SetOnlyOwnerSee(true);
    SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);

    // The editor can still open a source checkout while rebuilding the artwork.
    static const TCHAR* Package = TEXT("/ArcAim/Rifle/SM_ArcRifle");
    if (FPackageName::DoesPackageExist(Package))
    {
        static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/ArcAim/Rifle/SM_ArcRifle.SM_ArcRifle"));
        if (Mesh.Succeeded()) SetStaticMesh(Mesh.Object);
    }
}

FArcAimView UArcAimRifleComponent::FitRifle(FArcAimView View, float Focus)
{
    // Keep tuning, camera response and hit rays independent of the mesh pivot.
    const double T = FMath::SmoothStep(0.,1.,double(Focus));
    View.ModelPosition += FMath::Lerp(FVector(10.9,-1.3,.15),FVector(5.9,0.,-1.49),T);
    View.ModelRotation += FMath::Lerp(FRotator(-.908,3.312,1.5),FRotator(-.763,0.,0.),T);
    return View;
}
