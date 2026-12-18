#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "ArcAimTypes.h"
#include "ArcAimRifleComponent.generated.h"

/** Local cosmetic mesh. Collision, input and shot resolution stay on the host. */
UCLASS(ClassGroup=(ArcAim), meta=(BlueprintSpawnableComponent))
class ARCAIM_API UArcAimRifleComponent : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    UArcAimRifleComponent();
    static constexpr double MuzzleX = 88.2;

    /** Apply the bundled rifle's mount offset once, before PresentView. */
    UFUNCTION(BlueprintPure, Category="Arc Aim")
    static FArcAimView FitRifle(FArcAimView View, float Focus);
};
