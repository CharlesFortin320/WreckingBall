#include "Match/FieldLayout/WB_FieldLayout.h"

#include "Components/ArrowComponent.h"
#include "Components/SplineComponent.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "Debug/WB_DebugTextTags.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Logging/MessageLog.h"
#include "Match/FieldLayout/WB_FieldLayoutPreviewComponent.h"
#include "Match/FieldLayout/WB_FieldLayoutProfile.h"
#include "Match/Roster/WB_TeamSpawnPoint.h"
#include "Match/WB_TeamGoalComponent.h"
#include "Match/WB_TeamLibrary.h"
#include "Match/WB_TeamZoneComponent.h"
#include "Misc/UObjectToken.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBFieldLayout, Log, All);

TArray<TWeakObjectPtr<AWB_FieldLayout>> AWB_FieldLayout::Registry;

namespace WBFieldLayout
{
	/** Points sampled per spline segment for the band cache (technical: precision of the boundary). */
	constexpr int32 SamplesPerSegment = 16;
	/** Refresh period of the in-game debug text (technical cadence). */
	constexpr float DebugRefreshInterval = 0.1f;
	/** Tolerance in cm of the validation (touching boxes, spline reaching the NavMesh end). */
	constexpr double Tolerance = 1.0;

	double DistanceToPolyline(const FVector2D& P, const TArray<FVector2D>& Points)
	{
		double Best = TNumericLimits<double>::Max();
		for (int32 i = 0; i + 1 < Points.Num(); ++i)
		{
			const FVector2D A = Points[i];
			const FVector2D AB = Points[i + 1] - A;
			const double LenSq = AB.SizeSquared();
			const double T = LenSq > UE_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / LenSq, 0.0, 1.0) : 0.0;
			Best = FMath::Min(Best, FVector2D::Distance(P, A + AB * T));
		}
		return Points.Num() == 1 ? FVector2D::Distance(P, Points[0]) : Best;
	}

}

/** Friend access for the console variable callback. */
struct FWB_FieldLayoutDebug
{
	static void Apply() { AWB_FieldLayout::OnDebugChanged(); }
};

#if !UE_BUILD_SHIPPING
namespace WBFieldLayout
{
	TAutoConsoleVariable<bool> CVarFieldLayoutDebug(
		TEXT("WB.FieldLayout.Debug"),
		false,
		TEXT("Debug: true shows the field layout in game (band ribbons on the floor, band and zone above every character). Set from WB Tools > Level > Field Layout."),
		FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*) { FWB_FieldLayoutDebug::Apply(); }),
		ECVF_Cheat);
}
#endif

AWB_FieldLayout::AWB_FieldLayout()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	UpperArrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("UpperArrow"));
	if (UpperArrow)
	{
		UpperArrow->SetupAttachment(Root);
		UpperArrow->ArrowSize = 4.f;
		UpperArrow->ArrowColor = FColor::Yellow;
		UpperArrow->bIsScreenSizeScaled = true;
	}

	UpperBoundary = CreateDefaultSubobject<USplineComponent>(TEXT("UpperBoundary"));
	UpperBoundary->SetupAttachment(Root);
	UpperBoundary->ClearSplinePoints(false);
	UpperBoundary->AddSplinePoint(FVector(350.f, -1600.f, 0.f), ESplineCoordinateSpace::Local, false);
	UpperBoundary->AddSplinePoint(FVector(350.f, 1600.f, 0.f), ESplineCoordinateSpace::Local, true);

	LowerBoundary = CreateDefaultSubobject<USplineComponent>(TEXT("LowerBoundary"));
	LowerBoundary->SetupAttachment(Root);
	LowerBoundary->ClearSplinePoints(false);
	LowerBoundary->AddSplinePoint(FVector(-350.f, -1600.f, 0.f), ESplineCoordinateSpace::Local, false);
	LowerBoundary->AddSplinePoint(FVector(-350.f, 1600.f, 0.f), ESplineCoordinateSpace::Local, true);

	auto SetupZone = [this](UWB_TeamZoneComponent* Zone, float AlongOffset)
	{
		Zone->SetupAttachment(Root);
		Zone->SetRelativeLocation(FVector(0.f, AlongOffset, 300.f));
		Zone->InitBoxExtent(FVector(1100.f, 800.f, 300.f));
		// Overlap with characters only, never blocks: reports entries and exits without a tick.
		Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Zone->SetCollisionObjectType(ECC_WorldDynamic);
		Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
		Zone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		Zone->SetGenerateOverlapEvents(true);
		Zone->TeamIndex = -1;
	};
	ZoneSideA = CreateDefaultSubobject<UWB_TeamZoneComponent>(TEXT("ZoneSideA"));
	SetupZone(ZoneSideA, -1000.f);
	ZoneSideB = CreateDefaultSubobject<UWB_TeamZoneComponent>(TEXT("ZoneSideB"));
	SetupZone(ZoneSideB, 1000.f);

	Preview = CreateDefaultSubobject<UWB_FieldLayoutPreviewComponent>(TEXT("Preview"));
	Preview->SetupAttachment(Root);
}

// ---- Lifetime ----

void AWB_FieldLayout::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshLayout();
}

void AWB_FieldLayout::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	const UWorld* World = GetWorld();
	if (World && World->IsGameWorld())
	{
		ZoneSideA->OnComponentBeginOverlap.AddUniqueDynamic(this, &AWB_FieldLayout::HandleZoneOverlap);
		ZoneSideA->OnComponentEndOverlap.AddUniqueDynamic(this, &AWB_FieldLayout::HandleZoneEndOverlap);
		ZoneSideB->OnComponentBeginOverlap.AddUniqueDynamic(this, &AWB_FieldLayout::HandleZoneOverlap);
		ZoneSideB->OnComponentEndOverlap.AddUniqueDynamic(this, &AWB_FieldLayout::HandleZoneEndOverlap);
	}
}

void AWB_FieldLayout::BeginPlay()
{
	Super::BeginPlay();
	RefreshLayout();
	HasProfile(TEXT("BeginPlay"));
	ApplyDebugState();
}

void AWB_FieldLayout::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DebugTimer);
	}
	CharacterBoxes.Reset();
	DebugBands.Reset();
	Super::EndPlay(EndPlayReason);
}

void AWB_FieldLayout::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	Registry.AddUnique(this);
}

void AWB_FieldLayout::PostUnregisterAllComponents()
{
	Registry.RemoveAll([this](const TWeakObjectPtr<AWB_FieldLayout>& Layout) { return !Layout.IsValid() || Layout.Get() == this; });
	Super::PostUnregisterAllComponents();
}

AWB_FieldLayout* AWB_FieldLayout::GetFieldLayout(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (const TWeakObjectPtr<AWB_FieldLayout>& Layout : Registry)
	{
		if (Layout.IsValid() && Layout->GetWorld() == World)
		{
			return Layout.Get();
		}
	}
	return nullptr;
}

void AWB_FieldLayout::RefreshLayout()
{
	RebuildBoundary(UpperBoundary, UpperPoints);
	RebuildBoundary(LowerBoundary, LowerPoints);
	ResolveZoneTeams();
	if (Preview)
	{
		Preview->SetVisibility(bShowPreview || IsDebugEnabled());
		Preview->UpdateBounds();
		Preview->MarkRenderStateDirty();
	}
}

bool AWB_FieldLayout::HasProfile(const TCHAR* Caller) const
{
	if (Profile)
	{
		return true;
	}
	if (!bWarnedNoProfile)
	{
		bWarnedNoProfile = true;
		UE_LOG(LogWBFieldLayout, Warning, TEXT("%s (%s): no Profile (DA_FieldLayout_Default expected on BP_FieldLayout). Band queries return None."), *GetName(), Caller);
	}
	return false;
}

// ---- Field frame ----

FVector AWB_FieldLayout::GetUpperDirection() const
{
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	return Forward.IsNearlyZero() ? FVector::ForwardVector : Forward;
}

FVector AWB_FieldLayout::GetAlongDirection() const
{
	return FVector::CrossProduct(FVector::UpVector, GetUpperDirection());
}

FVector2D AWB_FieldLayout::ToField(const FVector& WorldLocation) const
{
	const FVector Delta = WorldLocation - GetActorLocation();
	return FVector2D(FVector::DotProduct(Delta, GetAlongDirection()), FVector::DotProduct(Delta, GetUpperDirection()));
}

FVector AWB_FieldLayout::FromField(const FVector2D& FieldLocation, double Z) const
{
	FVector World = GetActorLocation() + GetAlongDirection() * FieldLocation.X + GetUpperDirection() * FieldLocation.Y;
	World.Z = Z;
	return World;
}

void AWB_FieldLayout::RebuildBoundary(const USplineComponent* Spline, TArray<FVector2D>& OutPoints) const
{
	OutPoints.Reset();
	if (!Spline)
	{
		return;
	}
	const int32 NumPoints = Spline->GetNumberOfSplinePoints();
	if (NumPoints < 2)
	{
		return;
	}
	for (int32 Segment = 0; Segment + 1 < NumPoints; ++Segment)
	{
		for (int32 Sample = 0; Sample < WBFieldLayout::SamplesPerSegment; ++Sample)
		{
			const float Key = Segment + static_cast<float>(Sample) / WBFieldLayout::SamplesPerSegment;
			OutPoints.Add(ToField(Spline->GetLocationAtSplineInputKey(Key, ESplineCoordinateSpace::World)));
		}
	}
	OutPoints.Add(ToField(Spline->GetLocationAtSplineInputKey(NumPoints - 1, ESplineCoordinateSpace::World)));
}

bool AWB_FieldLayout::GetBoundaryAt(bool bUpper, double Along, double& OutY) const
{
	const TArray<FVector2D>& Points = bUpper ? UpperPoints : LowerPoints;
	if (Points.Num() < 2)
	{
		return false;
	}
	for (int32 i = 0; i + 1 < Points.Num(); ++i)
	{
		const FVector2D& A = Points[i];
		const FVector2D& B = Points[i + 1];
		const double MinX = FMath::Min(A.X, B.X);
		const double MaxX = FMath::Max(A.X, B.X);
		if (Along >= MinX && Along <= MaxX)
		{
			const double Span = B.X - A.X;
			OutY = FMath::Abs(Span) > UE_SMALL_NUMBER ? FMath::Lerp(A.Y, B.Y, (Along - A.X) / Span) : A.Y;
			return true;
		}
	}
	// Beyond the ends: keep the height of the nearest end.
	const FVector2D& First = Points[0];
	const FVector2D& Last = Points.Last();
	OutY = FMath::Abs(Along - First.X) < FMath::Abs(Along - Last.X) ? First.Y : Last.Y;
	return true;
}

void AWB_FieldLayout::GetZoneFieldRect(const UWB_TeamZoneComponent* Zone, FVector2D& OutAlongRange, FVector2D& OutAcrossRange) const
{
	const FVector2D Center = ToField(Zone->GetComponentLocation());
	const FVector Extent = Zone->GetScaledBoxExtent();
	const FVector AxisX = Zone->GetForwardVector();
	const FVector AxisY = Zone->GetRightVector();
	const FVector Along = GetAlongDirection();
	const FVector Up = GetUpperDirection();
	const double HalfAlong = FMath::Abs(Extent.X * FVector::DotProduct(AxisX, Along)) + FMath::Abs(Extent.Y * FVector::DotProduct(AxisY, Along));
	const double HalfAcross = FMath::Abs(Extent.X * FVector::DotProduct(AxisX, Up)) + FMath::Abs(Extent.Y * FVector::DotProduct(AxisY, Up));
	OutAlongRange = FVector2D(Center.X - HalfAlong, Center.X + HalfAlong);
	OutAcrossRange = FVector2D(Center.Y - HalfAcross, Center.Y + HalfAcross);
}

bool AWB_FieldLayout::GetFieldAlongRange(double& OutMin, double& OutMax) const
{
	bool bAny = false;
	for (const UWB_TeamZoneComponent* Zone : { ZoneSideA.Get(), ZoneSideB.Get() })
	{
		if (!Zone)
		{
			continue;
		}
		FVector2D AlongRange, AcrossRange;
		GetZoneFieldRect(Zone, AlongRange, AcrossRange);
		OutMin = bAny ? FMath::Min(OutMin, AlongRange.X) : AlongRange.X;
		OutMax = bAny ? FMath::Max(OutMax, AlongRange.Y) : AlongRange.Y;
		bAny = true;
	}
	return bAny;
}

bool AWB_FieldLayout::GetFieldEdgesAt(double Along, double& OutUpperEdge, double& OutLowerEdge) const
{
	struct FRect { FVector2D AlongRange; FVector2D AcrossRange; };
	TArray<FRect, TInlineAllocator<2>> Rects;
	for (const UWB_TeamZoneComponent* Zone : { ZoneSideA.Get(), ZoneSideB.Get() })
	{
		if (Zone)
		{
			FRect& Rect = Rects.AddDefaulted_GetRef();
			GetZoneFieldRect(Zone, Rect.AlongRange, Rect.AcrossRange);
		}
	}
	if (Rects.IsEmpty())
	{
		return false;
	}

	bool bInside = false;
	const FRect* Before = nullptr;
	const FRect* After = nullptr;
	for (const FRect& Rect : Rects)
	{
		if (Along >= Rect.AlongRange.X && Along <= Rect.AlongRange.Y)
		{
			OutUpperEdge = bInside ? FMath::Max(OutUpperEdge, Rect.AcrossRange.Y) : Rect.AcrossRange.Y;
			OutLowerEdge = bInside ? FMath::Min(OutLowerEdge, Rect.AcrossRange.X) : Rect.AcrossRange.X;
			bInside = true;
		}
		else if (Rect.AlongRange.Y < Along && (!Before || Rect.AlongRange.Y > Before->AlongRange.Y))
		{
			Before = &Rect;
		}
		else if (Rect.AlongRange.X > Along && (!After || Rect.AlongRange.X < After->AlongRange.X))
		{
			After = &Rect;
		}
	}
	if (bInside)
	{
		return true;
	}
	if (Before && After)
	{
		// Neutral space: straight line from the side of one box to the side of the other.
		const double Gap = After->AlongRange.X - Before->AlongRange.Y;
		const double Alpha = Gap > UE_SMALL_NUMBER ? (Along - Before->AlongRange.Y) / Gap : 0.0;
		OutUpperEdge = FMath::Lerp(Before->AcrossRange.Y, After->AcrossRange.Y, Alpha);
		OutLowerEdge = FMath::Lerp(Before->AcrossRange.X, After->AcrossRange.X, Alpha);
		return true;
	}
	const FRect* Nearest = Before ? Before : After;
	OutUpperEdge = Nearest->AcrossRange.Y;
	OutLowerEdge = Nearest->AcrossRange.X;
	return true;
}

// ---- Zones ----

void AWB_FieldLayout::ResolveZoneTeams()
{
	const TArray<UWB_TeamGoalComponent*> Goals = UWB_TeamGoalComponent::GetAllGoals(this);
	auto Resolve = [&Goals](UWB_TeamZoneComponent* Zone, TWeakObjectPtr<UWB_TeamGoalComponent>& OutGoal)
	{
		OutGoal.Reset();
		if (!Zone)
		{
			return;
		}
		UWB_TeamGoalComponent* Best = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (UWB_TeamGoalComponent* Goal : Goals)
		{
			if (!Goal)
			{
				continue;
			}
			const FVector GoalLocation = Goal->GetComponentLocation();
			// A goal inside the box always wins; otherwise the nearest goal.
			const double Distance = Zone->IsLocationInside(GoalLocation) ? -1.0 : FVector::Dist2D(GoalLocation, Zone->GetComponentLocation());
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Goal;
			}
		}
		OutGoal = Best;
		Zone->TeamIndex = Best ? Best->DefendingTeamIndex : -1;
	};
	Resolve(ZoneSideA, GoalSideA);
	Resolve(ZoneSideB, GoalSideB);
}

UWB_TeamGoalComponent* AWB_FieldLayout::GetZoneGoal(const UWB_TeamZoneComponent* Zone) const
{
	if (Zone && Zone == ZoneSideA)
	{
		return GoalSideA.Get();
	}
	if (Zone && Zone == ZoneSideB)
	{
		return GoalSideB.Get();
	}
	return nullptr;
}

EWB_FieldZone AWB_FieldLayout::GetZoneOfBox(const UWB_TeamZoneComponent* Zone, int32 TeamIndex) const
{
	if (!Zone || TeamIndex < 0 || Zone->TeamIndex < 0)
	{
		return EWB_FieldZone::Neutral;
	}
	return Zone->TeamIndex == TeamIndex ? EWB_FieldZone::Allied : EWB_FieldZone::Enemy;
}

EWB_FieldZone AWB_FieldLayout::GetZoneAt(FVector Location, int32 TeamIndex) const
{
	if (ZoneSideA && ZoneSideA->IsLocationInside(Location))
	{
		return GetZoneOfBox(ZoneSideA, TeamIndex);
	}
	if (ZoneSideB && ZoneSideB->IsLocationInside(Location))
	{
		return GetZoneOfBox(ZoneSideB, TeamIndex);
	}
	return EWB_FieldZone::Neutral;
}

UWB_TeamZoneComponent* AWB_FieldLayout::GetTeamZone(int32 TeamIndex) const
{
	if (TeamIndex < 0)
	{
		return nullptr;
	}
	if (ZoneSideA && ZoneSideA->TeamIndex == TeamIndex)
	{
		return ZoneSideA;
	}
	if (ZoneSideB && ZoneSideB->TeamIndex == TeamIndex)
	{
		return ZoneSideB;
	}
	return nullptr;
}

void AWB_FieldLayout::HandleZoneOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	UpdateCharacterZone(OtherActor);
}

void AWB_FieldLayout::HandleZoneEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UpdateCharacterZone(OtherActor);
}

void AWB_FieldLayout::UpdateCharacterZone(AActor* OtherActor)
{
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character)
	{
		return;
	}
	const bool bInA = ZoneSideA->IsOverlappingActor(Character);
	const bool bInB = ZoneSideB->IsOverlappingActor(Character);
	int32 Box = -1;
	if (bInA && bInB)
	{
		Box = ZoneSideA->IsLocationInside(Character->GetActorLocation()) ? 0 : 1;
	}
	else if (bInA || bInB)
	{
		Box = bInA ? 0 : 1;
	}

	const int32* Known = CharacterBoxes.Find(Character);
	const int32 PreviousBox = Known ? *Known : -1;
	if (Known && PreviousBox == Box)
	{
		return;
	}
	CharacterBoxes.Add(Character, Box);
	if (!Known && Box < 0)
	{
		return;
	}

	const UWB_TeamZoneComponent* NewZone = Box == 0 ? ZoneSideA.Get() : (Box == 1 ? ZoneSideB.Get() : nullptr);
	const UWB_TeamZoneComponent* OldZone = PreviousBox == 0 ? ZoneSideA.Get() : (PreviousBox == 1 ? ZoneSideB.Get() : nullptr);
	const int32 TeamIndex = UWB_TeamLibrary::GetTeamOf(Character);
	OnCharacterZoneChanged.Broadcast(Character, GetZoneOfBox(NewZone, TeamIndex), GetZoneOfBox(OldZone, TeamIndex), NewZone ? NewZone->TeamIndex : -1);
}

// ---- Bands ----

EWB_FieldBand AWB_FieldLayout::GetBandAt(FVector Location, EWB_FieldBand PreviousBand) const
{
	if (!HasProfile(TEXT("GetBandAt")))
	{
		return EWB_FieldBand::None;
	}
	const FVector2D P = ToField(Location);
	double UpperY = 0.0;
	double LowerY = 0.0;
	if (!GetBoundaryAt(true, P.X, UpperY) || !GetBoundaryAt(false, P.X, LowerY))
	{
		return EWB_FieldBand::None;
	}
	const EWB_FieldBand Raw = P.Y > UpperY ? EWB_FieldBand::Upper : (P.Y < LowerY ? EWB_FieldBand::Lower : EWB_FieldBand::Center);
	if (PreviousBand == EWB_FieldBand::None || PreviousBand == Raw)
	{
		return Raw;
	}

	const double Margin = Profile->BandThresholdMargin;
	auto IsOneOf = [](EWB_FieldBand Band, EWB_FieldBand A, EWB_FieldBand B) { return Band == A || Band == B; };
	if (IsOneOf(PreviousBand, EWB_FieldBand::Upper, EWB_FieldBand::Center) && IsOneOf(Raw, EWB_FieldBand::Upper, EWB_FieldBand::Center)
		&& WBFieldLayout::DistanceToPolyline(P, UpperPoints) <= Margin)
	{
		return PreviousBand;
	}
	if (IsOneOf(PreviousBand, EWB_FieldBand::Center, EWB_FieldBand::Lower) && IsOneOf(Raw, EWB_FieldBand::Center, EWB_FieldBand::Lower)
		&& WBFieldLayout::DistanceToPolyline(P, LowerPoints) <= Margin)
	{
		return PreviousBand;
	}
	return Raw;
}

float AWB_FieldLayout::GetDistanceToBoundary(FVector Location, bool& bNearestIsUpper) const
{
	bNearestIsUpper = true;
	const FVector2D P = ToField(Location);
	double UpperY = 0.0;
	double LowerY = 0.0;
	if (!GetBoundaryAt(true, P.X, UpperY) || !GetBoundaryAt(false, P.X, LowerY))
	{
		return 0.f;
	}
	const double ToUpper = WBFieldLayout::DistanceToPolyline(P, UpperPoints);
	const double ToLower = WBFieldLayout::DistanceToPolyline(P, LowerPoints);
	bNearestIsUpper = ToUpper <= ToLower;
	const double Distance = bNearestIsUpper ? ToUpper : ToLower;
	const double BoundaryY = bNearestIsUpper ? UpperY : LowerY;
	return static_cast<float>(P.Y >= BoundaryY ? Distance : -Distance);
}

FVector AWB_FieldLayout::GetBandCenterPoint(EWB_FieldBand Band, FVector AlongLocation) const
{
	const FVector2D P = ToField(AlongLocation);
	double UpperY = 0.0, LowerY = 0.0, UpperEdge = 0.0, LowerEdge = 0.0;
	if (Band == EWB_FieldBand::None || !GetBoundaryAt(true, P.X, UpperY) || !GetBoundaryAt(false, P.X, LowerY) || !GetFieldEdgesAt(P.X, UpperEdge, LowerEdge))
	{
		return AlongLocation;
	}
	double Y = 0.5 * (UpperY + LowerY);
	if (Band == EWB_FieldBand::Upper)
	{
		Y = 0.5 * (UpperY + UpperEdge);
	}
	else if (Band == EWB_FieldBand::Lower)
	{
		Y = 0.5 * (LowerY + LowerEdge);
	}
	return FromField(FVector2D(P.X, Y), AlongLocation.Z);
}

// ---- Debug ----

bool AWB_FieldLayout::IsDebugEnabled()
{
#if !UE_BUILD_SHIPPING
	return WBFieldLayout::CVarFieldLayoutDebug.GetValueOnGameThread();
#else
	return false;
#endif
}

void AWB_FieldLayout::OnDebugChanged()
{
	for (const TWeakObjectPtr<AWB_FieldLayout>& Layout : Registry)
	{
		if (Layout.IsValid())
		{
			Layout->ApplyDebugState();
		}
	}
}

void AWB_FieldLayout::ApplyDebugState()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || !Preview)
	{
		return;
	}
	const bool bDebug = IsDebugEnabled();
	Preview->SetVisibility(bDebug);
	Preview->SetHiddenInGame(!bDebug);
	if (bDebug && Profile)
	{
		if (!World->GetTimerManager().IsTimerActive(DebugTimer))
		{
			World->GetTimerManager().SetTimer(DebugTimer, FTimerDelegate::CreateUObject(this, &AWB_FieldLayout::DrawDebugTick), WBFieldLayout::DebugRefreshInterval, true);
		}
	}
	else
	{
		World->GetTimerManager().ClearTimer(DebugTimer);
		DebugBands.Reset();
	}
}

void AWB_FieldLayout::DrawDebugTick()
{
	UWorld* World = GetWorld();
	if (!World || !Profile)
	{
		return;
	}
	for (TActorIterator<ACharacter> It(World); It; ++It)
	{
		ACharacter* Character = *It;
		const FVector Location = Character->GetActorLocation();
		const EWB_FieldBand* Known = DebugBands.Find(Character);
		const EWB_FieldBand Band = GetBandAt(Location, Known ? *Known : EWB_FieldBand::None);
		DebugBands.Add(Character, Band);
		const EWB_FieldZone Zone = GetZoneAt(Location, UWB_TeamLibrary::GetTeamOf(Character));

		FLinearColor Color = Band == EWB_FieldBand::Upper ? Profile->UpperBandColor : (Band == EWB_FieldBand::Lower ? Profile->LowerBandColor : Profile->CenterBandColor);
		Color.A = 1.f;
		const FString Text = FString::Printf(TEXT("%s / %s"), *Profile->GetBandLabel(Band), *Profile->GetZoneLabel(Zone));
		// Slightly longer than the refresh period so the text never blinks.
		UWB_DebugTextSubsystem::DrawChannelText(this, WBTags::Debug_Overhead_Band, Character, FVector(0.f, 0.f, Profile->DebugTextHeight), Text, Color, WBFieldLayout::DebugRefreshInterval * 1.5f);
	}
}

// ---- Validation ----

void AWB_FieldLayout::CollectIssues(TArray<FWB_FieldLayoutIssue>& OutIssues) const
{
	OutIssues.Reset();
	auto Add = [&OutIssues](bool bIsError, const AActor* Actor, const FString& Message)
	{
		FWB_FieldLayoutIssue& Issue = OutIssues.AddDefaulted_GetRef();
		Issue.bIsError = bIsError;
		Issue.Actor = const_cast<AActor*>(Actor);
		Issue.Message = Message;
	};
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// The caches follow the current splines and boxes.
	const_cast<AWB_FieldLayout*>(this)->RefreshLayout();

	if (!Profile)
	{
		Add(true, this, TEXT("No Profile: set DA_FieldLayout_Default on the field layout."));
	}
	const double MinWidth = Profile ? Profile->MinBandWidth : 0.0;

	// One layout per map.
	for (TActorIterator<AWB_FieldLayout> It(World); It; ++It)
	{
		if (*It != this)
		{
			Add(true, *It, FString::Printf(TEXT("Another field layout in the map (%s): keep only one."), *It->GetActorNameOrLabel()));
		}
	}

	// Boundaries: enough points, one way along the field.
	bool bSplinesValid = true;
	for (const bool bUpper : { true, false })
	{
		const TCHAR* Name = bUpper ? TEXT("UpperBoundary") : TEXT("LowerBoundary");
		const TArray<FVector2D>& Points = GetBoundaryPoints(bUpper);
		if (Points.Num() < 2)
		{
			Add(true, this, FString::Printf(TEXT("%s needs at least 2 points."), Name));
			bSplinesValid = false;
			continue;
		}
		int32 Direction = 0;
		for (int32 i = 0; i + 1 < Points.Num(); ++i)
		{
			const double Step = Points[i + 1].X - Points[i].X;
			if (FMath::Abs(Step) < WBFieldLayout::Tolerance)
			{
				continue;
			}
			const int32 StepDirection = Step > 0.0 ? 1 : -1;
			if (Direction != 0 && StepDirection != Direction)
			{
				Add(true, this, FString::Printf(TEXT("%s doubles back along the field: it must go from one end to the other without turning back."), Name));
				bSplinesValid = false;
				break;
			}
			Direction = StepDirection;
		}
	}

	// Zones: a goal each, two different goals, two different teams, no overlap, a neutral space.
	const UWB_TeamGoalComponent* GoalA = GoalSideA.Get();
	const UWB_TeamGoalComponent* GoalB = GoalSideB.Get();
	if (!GoalA || !GoalB)
	{
		Add(true, this, TEXT("A zone box has no goal: put a goal (BP_GoalPost_01) in the map, inside or near each box."));
	}
	else if (GoalA == GoalB)
	{
		Add(true, GoalA->GetOwner(), TEXT("Both zone boxes take the same goal: move each box over the half of the field of its own goal."));
	}
	else if (ZoneSideA->TeamIndex < 0 || ZoneSideB->TeamIndex < 0 || ZoneSideA->TeamIndex == ZoneSideB->TeamIndex)
	{
		Add(true, GoalA->GetOwner(), FString::Printf(TEXT("The goals of the zone boxes defend teams %d and %d: they must be two different teams (Is Red Team on the goals)."),
			ZoneSideA->TeamIndex, ZoneSideB->TeamIndex));
	}

	FVector2D AlongA, AcrossA, AlongB, AcrossB;
	GetZoneFieldRect(ZoneSideA, AlongA, AcrossA);
	GetZoneFieldRect(ZoneSideB, AlongB, AcrossB);
	const double AlongOverlap = FMath::Min(AlongA.Y, AlongB.Y) - FMath::Max(AlongA.X, AlongB.X);
	const double AcrossOverlap = FMath::Min(AcrossA.Y, AcrossB.Y) - FMath::Max(AcrossA.X, AcrossB.X);
	if (AlongOverlap > WBFieldLayout::Tolerance && AcrossOverlap > WBFieldLayout::Tolerance)
	{
		Add(true, this, FString::Printf(TEXT("The two zone boxes overlap by %.0f cm along the field."), AlongOverlap));
	}
	else if (AlongOverlap > -WBFieldLayout::Tolerance)
	{
		Add(false, this, TEXT("No neutral space between the two zone boxes: leave a gap between them (bots keep their mode there)."));
	}

	// The boundaries reach both ends of the NavMesh along the field.
	bool bHasNavBounds = false;
	double NavMin = 0.0, NavMax = 0.0;
	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
	{
		const FBox Bounds = It->GetComponentsBoundingBox(true);
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			const FVector Point((Corner & 1) ? Bounds.Max.X : Bounds.Min.X, (Corner & 2) ? Bounds.Max.Y : Bounds.Min.Y, 0.0);
			const double Along = ToField(Point).X;
			NavMin = bHasNavBounds ? FMath::Min(NavMin, Along) : Along;
			NavMax = bHasNavBounds ? FMath::Max(NavMax, Along) : Along;
			bHasNavBounds = true;
		}
	}
	if (!bHasNavBounds)
	{
		Add(false, this, TEXT("No NavMeshBoundsVolume in the map: the reach of the boundaries is not checked."));
	}
	else if (bSplinesValid)
	{
		for (const bool bUpper : { true, false })
		{
			const TArray<FVector2D>& Points = GetBoundaryPoints(bUpper);
			const double Min = FMath::Min(Points[0].X, Points.Last().X);
			const double Max = FMath::Max(Points[0].X, Points.Last().X);
			if (Min > NavMin + WBFieldLayout::Tolerance || Max < NavMax - WBFieldLayout::Tolerance)
			{
				Add(true, this, FString::Printf(TEXT("%s does not reach both ends of the NavMesh along the field (missing %.0f cm and %.0f cm): extend its end points."),
					bUpper ? TEXT("UpperBoundary") : TEXT("LowerBoundary"), FMath::Max(0.0, Min - NavMin), FMath::Max(0.0, NavMax - Max)));
			}
		}
	}

	// Band widths, sampled along the field.
	double FieldMin = 0.0, FieldMax = 0.0;
	if (bSplinesValid && GetFieldAlongRange(FieldMin, FieldMax))
	{
		const double Step = FMath::Max(25.0, MinWidth * 0.5);
		double MinUpper = TNumericLimits<double>::Max(), MinCenter = MinUpper, MinLower = MinUpper;
		for (double Along = FieldMin; Along <= FieldMax + UE_SMALL_NUMBER; Along += Step)
		{
			double UpperY = 0.0, LowerY = 0.0, UpperEdge = 0.0, LowerEdge = 0.0;
			GetBoundaryAt(true, Along, UpperY);
			GetBoundaryAt(false, Along, LowerY);
			GetFieldEdgesAt(Along, UpperEdge, LowerEdge);
			MinUpper = FMath::Min(MinUpper, UpperEdge - UpperY);
			MinCenter = FMath::Min(MinCenter, UpperY - LowerY);
			MinLower = FMath::Min(MinLower, LowerY - LowerEdge);
		}
		if (MinCenter < 0.0)
		{
			Add(true, this, TEXT("The boundaries cross: UpperBoundary must stay above LowerBoundary (toward the arrow) everywhere."));
		}
		else if (MinCenter < MinWidth)
		{
			Add(true, this, FString::Printf(TEXT("The Center band is only %.0f cm wide somewhere (MinBandWidth %.0f cm)."), MinCenter, MinWidth));
		}
		if (MinUpper < MinWidth)
		{
			Add(true, this, FString::Printf(TEXT("The Upper band is only %.0f cm wide somewhere, up to the side of the zone boxes (MinBandWidth %.0f cm)."), MinUpper, MinWidth));
		}
		if (MinLower < MinWidth)
		{
			Add(true, this, FString::Printf(TEXT("The Lower band is only %.0f cm wide somewhere, down to the side of the zone boxes (MinBandWidth %.0f cm)."), MinLower, MinWidth));
		}

		// Team spawn points inside the field (warning only).
		for (TActorIterator<AWB_TeamSpawnPoint> It(World); It; ++It)
		{
			const FVector2D P = ToField(It->GetActorLocation());
			double UpperEdge = 0.0, LowerEdge = 0.0;
			GetFieldEdgesAt(P.X, UpperEdge, LowerEdge);
			if (P.X < FieldMin || P.X > FieldMax || P.Y > UpperEdge || P.Y < LowerEdge)
			{
				Add(false, *It, FString::Printf(TEXT("Team spawn point %s is outside the field layout (outside the bands)."), *It->GetActorNameOrLabel()));
			}
		}
	}

	// Old zones (BP_TeamZone): the layout carries the zones now.
	for (TObjectIterator<UWB_TeamZoneComponent> It; It; ++It)
	{
		const UWB_TeamZoneComponent* Zone = *It;
		const AActor* ZoneOwner = Zone->GetOwner();
		if (IsValid(Zone) && Zone->IsRegistered() && Zone->GetWorld() == World && IsValid(ZoneOwner) && !ZoneOwner->IsA<AWB_FieldLayout>() && !Zone->IsTemplate())
		{
			Add(false, ZoneOwner, FString::Printf(TEXT("%s is an old team zone: the field layout carries the zones now. Delete it, or the Goalkeeper may read it instead."), *ZoneOwner->GetActorNameOrLabel()));
		}
	}
}

#if WITH_EDITOR
void AWB_FieldLayout::CheckForErrors()
{
	Super::CheckForErrors();
	TArray<FWB_FieldLayoutIssue> Issues;
	CollectIssues(Issues);
	FMessageLog MapCheck("MapCheck");
	for (const FWB_FieldLayoutIssue& Issue : Issues)
	{
		TSharedRef<FTokenizedMessage> Message = Issue.bIsError ? MapCheck.Error() : MapCheck.Warning();
		Message->AddToken(FUObjectToken::Create(Issue.Actor ? static_cast<const UObject*>(Issue.Actor.Get()) : this));
		Message->AddToken(FTextToken::Create(FText::FromString(Issue.Message)));
	}
}
#endif

void AWB_FieldLayout::Validate()
{
#if WITH_EDITOR
	FMessageLog MapCheck("MapCheck");
	MapCheck.NewPage(FText::FromString(TEXT("Field Layout")));
	CheckForErrors();
	TArray<FWB_FieldLayoutIssue> Issues;
	CollectIssues(Issues);
	if (Issues.IsEmpty())
	{
		MapCheck.Info()->AddToken(FUObjectToken::Create(this))->AddToken(FTextToken::Create(FText::FromString(TEXT("Field layout OK: no problem found."))));
	}
	MapCheck.Open(EMessageSeverity::Info, true);
#endif
}
