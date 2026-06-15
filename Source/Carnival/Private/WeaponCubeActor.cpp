#include "WeaponCubeActor.h"

#include "Components/ArrowComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "QRScanTargetActor.h"

namespace
{
const TCHAR* WeaponMeshPath = TEXT("/Game/CarnivalGameplay/Meshes/SM_pCube3.SM_pCube3");
const TCHAR* FallbackMeshPath = TEXT("/Game/MSPresets/MSTextures/MC9400substance/StaticMeshes/SM_pCube1.SM_pCube1");
const TCHAR* BeamMeshPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
}

AWeaponCubeActor::AWeaponCubeActor()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
    WeaponMesh->SetupAttachment(SceneRoot);
    WeaponMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

    PickupTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("PickupTrigger"));
    PickupTrigger->SetupAttachment(SceneRoot);
    PickupTrigger->InitSphereRadius(140.0f);
    PickupTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    PickupTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    PickupTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    PickupPrompt = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PickupPrompt"));
    PickupPrompt->SetupAttachment(SceneRoot);
    PickupPrompt->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
    PickupPrompt->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
    PickupPrompt->SetHorizontalAlignment(EHTA_Center);
    PickupPrompt->SetVerticalAlignment(EVRTA_TextCenter);
    PickupPrompt->SetText(FText::FromString(TEXT("Press E to pick up")));
    PickupPrompt->SetTextRenderColor(FColor(20, 210, 255));
    PickupPrompt->SetWorldSize(18.0f);
    PickupPrompt->SetCastShadow(false);
    PickupPrompt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PickupPrompt->SetVisibility(false);
    PickupPrompt->SetHiddenInGame(true);

    Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
    Muzzle->SetupAttachment(WeaponMesh);
    Muzzle->SetRelativeLocation(FVector(40.0f, 0.0f, 0.0f));

    LaserDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("LaserDirection"));
    LaserDirection->SetupAttachment(Muzzle);
    LaserDirection->ArrowSize = 1.25f;

    LaserBeam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LaserBeam"));
    LaserBeam->SetupAttachment(Muzzle);
    LaserBeam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LaserBeam->SetCastShadow(false);
    LaserBeam->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));

    LaserGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("LaserGlow"));
    LaserGlow->SetupAttachment(Muzzle);
    LaserGlow->SetIntensity(2500.0f);
    LaserGlow->SetAttenuationRadius(200.0f);
    LaserGlow->SetLightColor(FColor::Red);

    LaserSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("LaserSpotLight"));
    LaserSpotLight->SetupAttachment(Muzzle);
    LaserSpotLight->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
    LaserSpotLight->SetIntensity(8000.0f);
    LaserSpotLight->SetLightColor(FColor::Red);
    LaserSpotLight->SetAttenuationRadius(LaserRange);
    LaserSpotLight->SetInnerConeAngle(1.0f);
    LaserSpotLight->SetOuterConeAngle(2.5f);
}

void AWeaponCubeActor::BeginPlay()
{
    Super::BeginPlay();

    if (PickupTrigger)
    {
        PickupTrigger->OnComponentBeginOverlap.AddDynamic(this, &AWeaponCubeActor::OnPickupTriggerBeginOverlap);
        PickupTrigger->OnComponentEndOverlap.AddDynamic(this, &AWeaponCubeActor::OnPickupTriggerEndOverlap);
        PickupTrigger->SetGenerateOverlapEvents(bCanBePickedUp && !bIsPickedUp);
    }

    SetLaserEnabled(bIsPickedUp && bLaserEnabled);
    SetPickupPromptVisible(false);
}

void AWeaponCubeActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    RefreshWeaponMesh();

    if (UStaticMesh* BeamMesh = LoadObject<UStaticMesh>(nullptr, BeamMeshPath))
    {
        LaserBeam->SetStaticMesh(BeamMesh);
    }

    FVector EndPoint = Muzzle->GetComponentLocation() + Muzzle->GetForwardVector() * LaserRange;
    RefreshBeamVisual(EndPoint);
}

void AWeaponCubeActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    TryPickupFromInput();

    if (!bLaserEnabled || !bContinuousScan)
    {
        return;
    }

    FireLaserOnce();
}

void AWeaponCubeActor::SetLaserEnabled(bool bEnabled)
{
    bLaserEnabled = bEnabled;
    LaserBeam->SetVisibility(bLaserEnabled);
    LaserGlow->SetVisibility(bLaserEnabled);
    LaserSpotLight->SetVisibility(bLaserEnabled);
}

bool AWeaponCubeActor::FireLaserOnce()
{
    FHitResult HitResult;
    FVector EndPoint = FVector::ZeroVector;
    const bool bDidHit = PerformLaserTrace(HitResult, EndPoint);

    RefreshBeamVisual(EndPoint);

    bLastScanSuccessful = false;
    LastScannedPayload.Reset();

    if (!bDidHit)
    {
        return false;
    }

    if (AQRScanTargetActor* QRTarget = Cast<AQRScanTargetActor>(HitResult.GetActor()))
    {
        bLastScanSuccessful = QRTarget->TryScan(this);
        LastScannedPayload = QRTarget->GetPayload();

        if (bLastScanSuccessful)
        {
            OnQRScanned(QRTarget, LastScannedPayload);
        }
    }

    return bLastScanSuccessful;
}

bool AWeaponCubeActor::AttachToCharacter(ACharacter* Character)
{
    if (!Character || bIsPickedUp || !bCanBePickedUp)
    {
        return false;
    }

    bIsPickedUp = true;
    SetOwner(Character);

    if (PickupTrigger)
    {
        PickupTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PickupTrigger->SetGenerateOverlapEvents(false);
        PickupTrigger->SetHiddenInGame(true);
    }

    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WeaponMesh->SetGenerateOverlapEvents(false);

    USkeletalMeshComponent* CharacterMesh = Character->GetMesh();
    const bool bHasPickupSocket = CharacterMesh && CharacterMesh->DoesSocketExist(PickupSocketName);

    if (bHasPickupSocket)
    {
        AttachToComponent(
            CharacterMesh,
            FAttachmentTransformRules::SnapToTargetNotIncludingScale,
            PickupSocketName
        );
        SetActorRelativeLocation(PickupRelativeLocation);
        SetActorRelativeRotation(PickupRelativeRotation);
    }
    else if (USceneComponent* CharacterRoot = Character->GetRootComponent())
    {
        AttachToComponent(CharacterRoot, FAttachmentTransformRules::KeepRelativeTransform);
        SetActorRelativeLocation(FVector(90.0f, 0.0f, 65.0f));
        SetActorRelativeRotation(FRotator::ZeroRotator);
    }

    SetLaserEnabled(true);
    SetPickupPromptVisible(false);
    PendingPickupCharacter = nullptr;
    return true;
}

bool AWeaponCubeActor::PerformLaserTrace(FHitResult& HitResult, FVector& EndPoint)
{
    const FVector Start = Muzzle->GetComponentLocation();
    const FVector Direction = Muzzle->GetForwardVector();
    const FVector TraceEnd = Start + (Direction * LaserRange);

    TArray<AActor*> ActorsToIgnore;
    ActorsToIgnore.Add(this);

    const bool bHit = UKismetSystemLibrary::LineTraceSingle(
        this,
        Start,
        TraceEnd,
        UEngineTypes::ConvertToTraceType(ECC_Visibility),
        false,
        ActorsToIgnore,
        EDrawDebugTrace::None,
        HitResult,
        true
    );

    EndPoint = bHit ? HitResult.ImpactPoint : TraceEnd;
    return bHit;
}

void AWeaponCubeActor::OnPickupTriggerBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    if (!bCanBePickedUp || bIsPickedUp)
    {
        return;
    }

    if (ACharacter* Character = Cast<ACharacter>(OtherActor))
    {
        PendingPickupCharacter = Character;
        SetPickupPromptVisible(true);
    }
}

void AWeaponCubeActor::OnPickupTriggerEndOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex
)
{
    if (PendingPickupCharacter.Get() == OtherActor)
    {
        PendingPickupCharacter = nullptr;
        SetPickupPromptVisible(false);
    }
}

void AWeaponCubeActor::TryPickupFromInput()
{
    if (!PendingPickupCharacter || bIsPickedUp || !bCanBePickedUp)
    {
        return;
    }

    APlayerController* PlayerController = Cast<APlayerController>(PendingPickupCharacter->GetController());
    if (!PlayerController || !PlayerController->WasInputKeyJustPressed(EKeys::E))
    {
        return;
    }

    AttachToCharacter(PendingPickupCharacter.Get());
}

void AWeaponCubeActor::SetPickupPromptVisible(bool bVisible)
{
    if (!PickupPrompt)
    {
        return;
    }

    const bool bShouldShow = bVisible && bCanBePickedUp && !bIsPickedUp;
    PickupPrompt->SetVisibility(bShouldShow);
    PickupPrompt->SetHiddenInGame(!bShouldShow);
}

void AWeaponCubeActor::RefreshWeaponMesh()
{
    UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, WeaponMeshPath);
    if (!Mesh)
    {
        Mesh = LoadObject<UStaticMesh>(nullptr, FallbackMeshPath);
    }

    if (Mesh)
    {
        WeaponMesh->SetStaticMesh(Mesh);
    }
}

void AWeaponCubeActor::RefreshBeamVisual(const FVector& EndPoint)
{
    const FVector Start = Muzzle->GetComponentLocation();
    const FVector BeamVector = EndPoint - Start;
    const float BeamLength = BeamVector.Length();

    if (BeamLength <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    const FVector MidPoint = Start + (BeamVector * 0.5f);
    const FRotator BeamRotation = BeamVector.Rotation();

    LaserBeam->SetWorldLocation(MidPoint);
    LaserBeam->SetWorldRotation(BeamRotation + FRotator(0.0f, 90.0f, 0.0f));
    LaserBeam->SetWorldScale3D(FVector(BeamLength / 100.0f, BeamThickness, BeamThickness));

    LaserSpotLight->SetWorldLocation(Start);
    LaserSpotLight->SetWorldRotation(BeamRotation);
}
