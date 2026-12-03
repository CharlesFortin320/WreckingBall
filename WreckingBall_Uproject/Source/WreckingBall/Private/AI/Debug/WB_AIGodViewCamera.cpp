#include "AI/Debug/WB_AIGodViewCamera.h"

#include "AI/Debug/WB_AIDebugStyleProfile.h"
#include "Camera/CameraComponent.h"

AWB_AIGodViewCamera::AWB_AIGodViewCamera()
{
	PrimaryActorTick.bCanEverTick = false;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	Camera->bConstrainAspectRatio = false;
}

void AWB_AIGodViewCamera::Frame(const FBox& FieldBox, float Yaw, const UWB_AIDebugStyleProfile* InStyle, bool bOrthographic)
{
	// The subsystem checks the style before it enters the God View: nothing to frame without it.
	Style = const_cast<UWB_AIDebugStyleProfile*>(InStyle);
	if (!Style)
	{
		return;
	}
	ViewYaw = Yaw;
	bOrtho = bOrthographic;
	FieldCenter = FieldBox.GetCenter();
	FieldTop = FieldBox.Max.Z;

	// Size of the field across the screen (right) and along it (up), in the frame of the match camera.
	const FRotator YawRotation(0.f, Yaw, 0.f);
	const FVector Up = YawRotation.Vector();
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	float Across = 0.f;
	float Along = 0.f;
	FVector Corners[8];
	FieldBox.GetVertices(Corners);
	for (const FVector& Corner : Corners)
	{
		const FVector Local = Corner - FieldCenter;
		Across = FMath::Max(Across, FMath::Abs(static_cast<float>(FVector::DotProduct(Local, Right))) * 2.f);
		Along = FMath::Max(Along, FMath::Abs(static_cast<float>(FVector::DotProduct(Local, Up))) * 2.f);
	}
	BaseWidth = FMath::Max(Across, Along * Style->GodViewAspectRatio) * (1.f + Style->GodViewFramingMargin * 2.f);
	ResetFraming();
}

void AWB_AIGodViewCamera::ResetFraming()
{
	ZoomFactor = 1.f;
	PanOffset = FVector::ZeroVector;
	ApplyView();
}

void AWB_AIGodViewCamera::SetOrthographic(bool bOrthographic)
{
	bOrtho = bOrthographic;
	ApplyView();
}

void AWB_AIGodViewCamera::Zoom(float Notches)
{
	if (!Style)
	{
		return;
	}
	ZoomFactor = FMath::Clamp(ZoomFactor * FMath::Pow(Style->GodViewZoomStep, -Notches), Style->GodViewZoomMin, Style->GodViewZoomMax);
	ApplyView();
}

void AWB_AIGodViewCamera::Pan(const FVector2D& PixelDelta, float ViewportWidth)
{
	if (ViewportWidth <= 1.f)
	{
		return;
	}
	const FRotator YawRotation(0.f, ViewYaw, 0.f);
	const FVector Up = YawRotation.Vector();
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	const float CentimetersPerPixel = BaseWidth * ZoomFactor / ViewportWidth;
	// Drag the field: the view moves against the mouse.
	PanOffset += (-Right * PixelDelta.X + Up * PixelDelta.Y) * CentimetersPerPixel;
	ApplyView();
}

void AWB_AIGodViewCamera::ApplyView()
{
	if (!Camera || !Style)
	{
		return;
	}
	const float Width = BaseWidth * ZoomFactor;
	const FVector Center = FieldCenter + PanOffset;
	const float Height = Style->GodViewHeight;
	SetActorRotation(FRotator(-90.f, ViewYaw, 0.f));
	if (bOrtho)
	{
		Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
		Camera->SetOrthoWidth(Width);
		SetActorLocation(FVector(Center.X, Center.Y, FieldTop + Height));
	}
	else
	{
		const float FOV = Style->GodViewPerspectiveFOV;
		Camera->SetProjectionMode(ECameraProjectionMode::Perspective);
		Camera->SetFieldOfView(FOV);
		// Back off until Width fits the horizontal field of view.
		const float Distance = (Width * 0.5f) / FMath::Tan(FMath::DegreesToRadians(FOV * 0.5f));
		SetActorLocation(FVector(Center.X, Center.Y, Center.Z + Distance));
	}
}
