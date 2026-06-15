#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QRScanTargetActor.generated.h"

class UBillboardComponent;
class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UTexture2D;

UCLASS(Blueprintable)
class CARNIVAL_API AQRScanTargetActor : public AActor
{
    GENERATED_BODY()

public:
    AQRScanTargetActor();

    virtual void OnConstruction(const FTransform& Transform) override;

    UFUNCTION(BlueprintCallable, Category = "QR Scan")
    bool TryScan(AActor* Scanner);

    UFUNCTION(BlueprintPure, Category = "QR Scan")
    bool IsScanned() const
    {
        return bScanned;
    }

    UFUNCTION(BlueprintPure, Category = "QR Scan")
    FString GetPayload() const
    {
        return Payload;
    }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> ScanVolume;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBillboardComponent> QRBillboard;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> ProductPopupPanel;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UTextRenderComponent> ProductPopupTitle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UTextRenderComponent> ProductPopupSubtitle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UTextRenderComponent> ProductPopupBody;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QR Scan")
    FString Payload = TEXT("https://github.com/Mucchun/Carnival");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QR Scan")
    bool bScanned = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QR Scan")
    FVector ScanVolumeExtent = FVector(50.0f, 12.0f, 50.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QR Scan|Popup")
    FString ProductTitle = TEXT("PS30 Device");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QR Scan|Popup")
    FString ProductSubtitle = TEXT("Zebra Technologies");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QR Scan|Popup")
    FString ProductBody = TEXT("Scan complete: product information unlocked.");

private:
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> GeneratedQRTexture;

    UTexture2D* ResolveQRTexture();
    void RefreshVisuals();
    void RefreshProductPopup();
};
