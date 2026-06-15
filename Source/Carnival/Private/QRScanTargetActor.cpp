#include "QRScanTargetActor.h"

#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

namespace
{
const TCHAR* QRTextureRelativePath = TEXT("CarnivalGameplay/Textures/qr_carnival_weapon.png");
const TCHAR* ProductPopupPanelMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");

void ConfigurePopupText(UTextRenderComponent* TextComponent, const FColor& Color, float WorldSize)
{
    if (!TextComponent)
    {
        return;
    }

    TextComponent->SetHorizontalAlignment(EHTA_Center);
    TextComponent->SetVerticalAlignment(EVRTA_TextCenter);
    TextComponent->SetTextRenderColor(Color);
    TextComponent->SetWorldSize(WorldSize);
    TextComponent->SetCastShadow(false);
}
}

AQRScanTargetActor::AQRScanTargetActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    ScanVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("ScanVolume"));
    ScanVolume->SetupAttachment(SceneRoot);
    ScanVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ScanVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
    ScanVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    ScanVolume->SetBoxExtent(ScanVolumeExtent);

    QRBillboard = CreateDefaultSubobject<UBillboardComponent>(TEXT("QRBillboard"));
    QRBillboard->SetupAttachment(SceneRoot);
    QRBillboard->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
    QRBillboard->SetRelativeScale3D(FVector(2.0f, 2.0f, 2.0f));

    ProductPopupPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProductPopupPanel"));
    ProductPopupPanel->SetupAttachment(SceneRoot);
    ProductPopupPanel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ProductPopupPanel->SetCastShadow(false);
    ProductPopupPanel->SetRelativeLocation(FVector(0.0f, -135.0f, 135.0f));
    ProductPopupPanel->SetRelativeScale3D(FVector(0.04f, 1.7f, 0.85f));

    ProductPopupTitle = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ProductPopupTitle"));
    ProductPopupTitle->SetupAttachment(SceneRoot);
    ProductPopupTitle->SetRelativeLocation(FVector(0.0f, -140.0f, 164.0f));
    ProductPopupTitle->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
    ConfigurePopupText(ProductPopupTitle, FColor(20, 210, 255), 22.0f);

    ProductPopupSubtitle = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ProductPopupSubtitle"));
    ProductPopupSubtitle->SetupAttachment(SceneRoot);
    ProductPopupSubtitle->SetRelativeLocation(FVector(0.0f, -140.0f, 134.0f));
    ProductPopupSubtitle->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
    ConfigurePopupText(ProductPopupSubtitle, FColor::White, 16.0f);

    ProductPopupBody = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ProductPopupBody"));
    ProductPopupBody->SetupAttachment(SceneRoot);
    ProductPopupBody->SetRelativeLocation(FVector(0.0f, -140.0f, 104.0f));
    ProductPopupBody->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
    ConfigurePopupText(ProductPopupBody, FColor(180, 225, 255), 11.0f);
}

void AQRScanTargetActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    ScanVolume->SetBoxExtent(ScanVolumeExtent);
    RefreshVisuals();
}

bool AQRScanTargetActor::TryScan(AActor* Scanner)
{
    if (bScanned)
    {
        return true;
    }

    bScanned = true;
    RefreshVisuals();

    return true;
}

UTexture2D* AQRScanTargetActor::ResolveQRTexture()
{
    if (GeneratedQRTexture)
    {
        return GeneratedQRTexture;
    }

    const FString TexturePath = FPaths::ProjectContentDir() / QRTextureRelativePath;
    TArray64<uint8> CompressedData;
    if (!FFileHelper::LoadFileToArray(CompressedData, *TexturePath))
    {
        return nullptr;
    }

    IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
    TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule.CreateImageWrapper(EImageFormat::PNG);
    if (!ImageWrapper.IsValid() || !ImageWrapper->SetCompressed(CompressedData.GetData(), CompressedData.Num()))
    {
        return nullptr;
    }

    TArray64<uint8> RawData;
    if (!ImageWrapper->GetRaw(ERGBFormat::BGRA, 8, RawData) || RawData.IsEmpty())
    {
        return nullptr;
    }

    GeneratedQRTexture = UTexture2D::CreateTransient(ImageWrapper->GetWidth(), ImageWrapper->GetHeight(), PF_B8G8R8A8);
    if (!GeneratedQRTexture)
    {
        return nullptr;
    }

    GeneratedQRTexture->Filter = TF_Nearest;
    GeneratedQRTexture->SRGB = true;

    FTexture2DMipMap& Mip = GeneratedQRTexture->GetPlatformData()->Mips[0];
    void* TextureData = Mip.BulkData.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(TextureData, RawData.GetData(), RawData.Num());
    Mip.BulkData.Unlock();
    GeneratedQRTexture->UpdateResource();

    return GeneratedQRTexture;
}

void AQRScanTargetActor::RefreshVisuals()
{
    if (UTexture2D* QRTexture = ResolveQRTexture())
    {
        QRBillboard->SetSprite(QRTexture);
    }

    const float Scale = bScanned ? 2.35f : 2.0f;
    QRBillboard->SetRelativeScale3D(FVector(Scale, Scale, Scale));

    RefreshProductPopup();
}

void AQRScanTargetActor::RefreshProductPopup()
{
    if (UStaticMesh* PanelMesh = LoadObject<UStaticMesh>(nullptr, ProductPopupPanelMeshPath))
    {
        ProductPopupPanel->SetStaticMesh(PanelMesh);
    }

    ProductPopupTitle->SetText(FText::FromString(ProductTitle));
    ProductPopupSubtitle->SetText(FText::FromString(ProductSubtitle));
    ProductPopupBody->SetText(FText::FromString(ProductBody));

    const bool bShowPopup = bScanned;
    ProductPopupPanel->SetVisibility(bShowPopup, true);
    ProductPopupTitle->SetVisibility(bShowPopup, true);
    ProductPopupSubtitle->SetVisibility(bShowPopup, true);
    ProductPopupBody->SetVisibility(bShowPopup, true);

    ProductPopupPanel->SetHiddenInGame(!bShowPopup, true);
    ProductPopupTitle->SetHiddenInGame(!bShowPopup, true);
    ProductPopupSubtitle->SetHiddenInGame(!bShowPopup, true);
    ProductPopupBody->SetHiddenInGame(!bShowPopup, true);
}
