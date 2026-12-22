#include "UI/Portrait/WB_PortraitStudio_Base.h"

#include "Animation/AnimationAsset.h"
#include "Components/LightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInterface.h"
#include "TextureResource.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_PortraitStudio_Base)

AWB_PortraitStudio_Base::AWB_PortraitStudio_Base()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	SubjectPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SubjectPivot"));
	SubjectPivot->SetupAttachment(Root);

	Subject = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Subject"));
	Subject->SetupAttachment(SubjectPivot);
	Subject->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Subject->SetGenerateOverlapEvents(false);
	Subject->bVisibleInSceneCaptureOnly = true;
	Subject->bReceivesDecals = false;
	Subject->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	// Lit only by the studio lights (channel 2), never by the sun of the map.
	Subject->LightingChannels.bChannel0 = false;
	Subject->LightingChannels.bChannel2 = true;

	Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Capture"));
	Capture->SetupAttachment(Root);
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Capture->FOVAngle = 20.f;
	// The map fog and sky are not part of the studio.
	Capture->ShowFlags.SetAtmosphere(false);
	Capture->ShowFlags.SetFog(false);
	Capture->ShowFlags.SetVolumetricFog(false);
	// Default look of the studio, editable on the Capture component of the Blueprint: fixed exposure, no motion blur, no bloom.
	Capture->PostProcessBlendWeight = 1.f;
	Capture->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Capture->PostProcessSettings.AutoExposureMethod = AEM_Manual;
	Capture->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Capture->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
	Capture->PostProcessSettings.bOverride_AutoExposureBias = true;
	Capture->PostProcessSettings.AutoExposureBias = 0.f;
	Capture->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Capture->PostProcessSettings.MotionBlurAmount = 0.f;
	Capture->PostProcessSettings.bOverride_BloomIntensity = true;
	Capture->PostProcessSettings.BloomIntensity = 0.f;
}

void AWB_PortraitStudio_Base::BeginPlay()
{
	Super::BeginPlay();
	SetStudioActive(false);
}

void AWB_PortraitStudio_Base::SetStudioActive(bool bActive)
{
	ForEachComponent<ULightComponent>(false, [bActive](ULightComponent* Light)
	{
		// Studio lights light only the subject.
		Light->SetLightingChannels(false, false, true);
		Light->SetVisibility(bActive);
	});
	for (UPrimitiveComponent* Primitive : GetSubjectPrimitives())
	{
		Primitive->SetVisibility(bActive);
	}
}

TArray<UPrimitiveComponent*> AWB_PortraitStudio_Base::GetSubjectPrimitives() const
{
	TArray<UPrimitiveComponent*> Primitives;
	if (Subject)
	{
		Primitives.Add(Subject);
		TArray<USceneComponent*> SubjectChildren;
		Subject->GetChildrenComponents(/*bIncludeAllDescendants=*/true, SubjectChildren);
		for (USceneComponent* Child : SubjectChildren)
		{
			if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Child))
			{
				Primitives.Add(Primitive);
			}
		}
	}
	return Primitives;
}

void AWB_PortraitStudio_Base::DressSubject(const FWB_PortraitSubject& InSubject)
{
	Subject->SetSkeletalMeshAsset(InSubject.Mesh);
	for (int32 Slot = 0; Slot < InSubject.Materials.Num(); ++Slot)
	{
		Subject->SetMaterial(Slot, InSubject.Materials[Slot]);
	}
	if (InSubject.PoseAnimation)
	{
		Subject->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Subject->PlayAnimation(InSubject.PoseAnimation, /*bLooping=*/false);
		Subject->SetPosition(InSubject.PoseTime, /*bFireNotifies=*/false);
		Subject->Stop();
	}
	Subject->TickAnimation(0.f, false);
	Subject->RefreshBoneTransforms();
	Subject->PrestreamTextures(2.f, /*bPrioritizeCharacterTextures=*/true);
	SubjectPivot->SetRelativeRotation(FRotator(0.f, InSubject.Yaw, 0.f));

	OnSubjectDressed(InSubject);

	// Lighting channels of the pieces added by the Blueprint follow the subject.
	for (UPrimitiveComponent* Primitive : GetSubjectPrimitives())
	{
		Primitive->bVisibleInSceneCaptureOnly = true;
		Primitive->SetLightingChannels(false, false, true);
	}
	Capture->ClearShowOnlyComponents();
	for (UPrimitiveComponent* Primitive : GetSubjectPrimitives())
	{
		Capture->ShowOnlyComponent(Primitive);
	}
	SetStudioActive(true);
}

void AWB_PortraitStudio_Base::EndCapture()
{
	SetStudioActive(false);
}

bool AWB_PortraitStudio_Base::CaptureImage(int32 Size, int32 Supersample, TArray<FColor>& OutPixels)
{
	OutPixels.Reset();
	Size = FMath::Clamp(Size, 16, 1024);
	Supersample = FMath::Clamp(Supersample, 1, 4);
	const int32 RenderSize = Size * Supersample;

	auto MakeTarget = [this, RenderSize](TObjectPtr<UTextureRenderTarget2D>& Target, ETextureRenderTargetFormat Format)
	{
		if (!Target || Target->SizeX != RenderSize)
		{
			Target = NewObject<UTextureRenderTarget2D>(this);
			Target->RenderTargetFormat = Format;
			Target->ClearColor = FLinearColor::Transparent;
			Target->InitAutoFormat(RenderSize, RenderSize);
			Target->UpdateResourceImmediate(true);
		}
	};
	MakeTarget(ColorTarget, RTF_RGBA8_SRGB);
	MakeTarget(MaskTarget, RTF_RGBA16f);

	// Pass 1: final color (tonemapped). Pass 2: scene color, whose alpha is the inverse coverage of the subject.
	TArray<FColor> Color;
	TArray<FLinearColor> Mask;
	Capture->TextureTarget = ColorTarget;
	Capture->CaptureSource = SCS_FinalColorLDR;
	Capture->CaptureScene();
	ColorTarget->GameThread_GetRenderTargetResource()->ReadPixels(Color);
	Capture->TextureTarget = MaskTarget;
	Capture->CaptureSource = SCS_SceneColorHDR;
	Capture->CaptureScene();
	MaskTarget->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Mask);
	Capture->TextureTarget = nullptr;

	const int32 Count = RenderSize * RenderSize;
	if (Color.Num() != Count || Mask.Num() != Count)
	{
		return false;
	}

	// Average the color weighted by coverage, then divide by the coverage (straight alpha).
	OutPixels.SetNumUninitialized(Size * Size);
	const float Samples = float(Supersample * Supersample);
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			FLinearColor Sum(0.f, 0.f, 0.f, 0.f);
			for (int32 SY = 0; SY < Supersample; ++SY)
			{
				for (int32 SX = 0; SX < Supersample; ++SX)
				{
					const int32 Index = (Y * Supersample + SY) * RenderSize + (X * Supersample + SX);
					const float Coverage = FMath::Clamp(1.f - Mask[Index].A, 0.f, 1.f);
					const FColor& C = Color[Index];
					Sum.R += C.R * Coverage;
					Sum.G += C.G * Coverage;
					Sum.B += C.B * Coverage;
					Sum.A += Coverage;
				}
			}
			const float Alpha = Sum.A / Samples;
			const float Divide = Sum.A > UE_KINDA_SMALL_NUMBER ? 1.f / Sum.A : 0.f;
			OutPixels[Y * Size + X] = FColor(
				uint8(FMath::Clamp(FMath::RoundToInt(Sum.R * Divide), 0, 255)),
				uint8(FMath::Clamp(FMath::RoundToInt(Sum.G * Divide), 0, 255)),
				uint8(FMath::Clamp(FMath::RoundToInt(Sum.B * Divide), 0, 255)),
				uint8(FMath::Clamp(FMath::RoundToInt(Alpha * 255.f), 0, 255)));
		}
	}
	return true;
}
