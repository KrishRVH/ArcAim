#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ArcAimPawn.generated.h"

class AHUD;
class UArcAimComponent;
class UArcAimRifleComponent;
class UCameraComponent;
class UCanvas;
class UCapsuleComponent;

/** Optional local player. Set as Default Pawn Class, or add the component to a custom pawn.
 * Includes a cosmetic rifle. A project mesh under ModelRoot takes priority. */
UCLASS(Blueprintable)
class ARCAIM_API AArcAimPawn : public APawn
{
    GENERATED_BODY()
public:
    AArcAimPawn();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arc Aim") TObjectPtr<UCapsuleComponent> Capsule;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arc Aim") TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arc Aim") TObjectPtr<USceneComponent> ModelRoot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arc Aim") TObjectPtr<UArcAimRifleComponent> Rifle;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Arc Aim") bool bUseDefaultRifle = true;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arc Aim") TObjectPtr<USceneComponent> Muzzle;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arc Aim") TObjectPtr<UArcAimComponent> Aim;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") bool bDrawReticle = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") bool bApplyDamage = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arc Aim") bool bTagOnDamage = true;

    virtual void Tick(float DeltaSeconds) override;
    virtual void UnPossessed() override;
    virtual void PostRenderFor(APlayerController* PC, UCanvas* Canvas, FVector CameraPosition, FVector CameraDir) override;
    virtual FVector GetVelocity() const override;
    virtual FVector GetPawnViewLocation() const override;
    virtual float TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void SetOverlayHUD(AHUD* HUD);
    TWeakObjectPtr<AHUD> OverlayHUD;
    bool bEnabledOverlays = false;
    bool bRifleMounted = false;
    FVector2D Reticle = FVector2D(.5,.5);
};
