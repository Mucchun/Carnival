#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponCubeActor.generated.h"

class AQRScanTargetActor;
class ACharacter;
class UArrowComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class USceneComponent;
class USphereComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class CARNIVAL_API AWeaponCubeActor : public AActor
{
    GENERATED_BODY()

public:
    AWeaponCubeActor();

    virtual void Tick(float DeltaTime) override;
    virtual void OnConstruction(const FTransform& Transform) override;

    UFUNCTION(BlueprintCallable, Category = "Laser Weapon")
    void SetLaserEnabled(bool bEnabled);

    UFUNCTION(BlueprintCallable, Category = "Laser Weapon")
    bool FireLaserOnce();

    UFUNCTION(BlueprintPure, Category = "Laser Weapon")
    bool WasLastScanSuccessful() const
    {
        return bLastScanSuccessful;
    }

    UFUNCTION(BlueprintPure, Category = "Laser Weapon")
    FString GetLastScannedPayload() const
    {
        return LastScannedPayload;
    }

    UFUNCTION(BlueprintCallable, Category = "Laser Weapon|Pickup")
    bool AttachToCharacter(ACharacter* Character);

    UFUNCTION(BlueprintPure, Category = "Laser Weapon|Pickup")
    bool IsPickedUp() const
    {
        return bIsPickedUp;
    }

    UFUNCTION(BlueprintImplementableEvent, Category = "Laser Weapon")
    void OnQRScanned(AQRScanTargetActor* Target, const FString& Payload);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> WeaponMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> PickupTrigger;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UTextRenderComponent> PickupPrompt;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> Muzzle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UArrowComponent> LaserDirection;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> LaserBeam;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UPointLightComponent> LaserGlow;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USpotLightComponent> LaserSpotLight;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon")
    bool bLaserEnabled = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon")
    bool bContinuousScan = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon")
    float LaserRange = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon")
    float BeamThickness = 0.08f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Laser Weapon")
    bool bLastScanSuccessful = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Laser Weapon")
    FString LastScannedPayload;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon|Pickup")
    bool bCanBePickedUp = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Laser Weapon|Pickup")
    bool bIsPickedUp = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon|Pickup")
    FName PickupSocketName = TEXT("hand_r");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon|Pickup")
    FVector PickupRelativeLocation = FVector(12.0f, 4.0f, -4.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser Weapon|Pickup")
    FRotator PickupRelativeRotation = FRotator(0.0f, 90.0f, 0.0f);

private:
    UFUNCTION()
    void OnPickupTriggerBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    UFUNCTION()
    void OnPickupTriggerEndOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex
    );

    UPROPERTY(Transient)
    TObjectPtr<ACharacter> PendingPickupCharacter;

    void TryPickupFromInput();
    void SetPickupPromptVisible(bool bVisible);
    void RefreshWeaponMesh();
    void RefreshBeamVisual(const FVector& EndPoint);
    bool PerformLaserTrace(FHitResult& HitResult, FVector& EndPoint);
};
