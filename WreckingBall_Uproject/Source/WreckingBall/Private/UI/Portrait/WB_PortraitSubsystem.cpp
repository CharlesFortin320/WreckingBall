#include "UI/Portrait/WB_PortraitSubsystem.h"

#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "Match/WB_TeamDefinitionData.h"
#include "Match/WB_TeamLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Session/WB_GameState_Base.h"
#include "Session/WB_PlayerState.h"
#include "UI/Kit/WB_UIPalette.h"
#include "UI/Portrait/WB_PortraitStudioProfile.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_PortraitSubsystem)

DEFINE_LOG_CATEGORY_STATIC(LogWBPortrait, Log, All);

namespace WBPortrait
{
	/** Frames between dressing the subject and the capture: the render state of the mesh, pose and lights must reach the renderer first. */
	constexpr int32 FramesBeforeCapture = 2;

	UTexture2D* MakeTexture(const TArray<FColor>& Pixels, int32 Size)
	{
		UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
		if (!Texture || Pixels.Num() != Size * Size)
		{
			return nullptr;
		}
		Texture->SRGB = true;
		Texture->LODGroup = TEXTUREGROUP_UI;
		Texture->NeverStream = true;
		void* Data = Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Data, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
		Texture->GetPlatformData()->Mips[0].BulkData.Unlock();
		Texture->UpdateResource();
		return Texture;
	}
}

void UWB_PortraitSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UWB_ImageCacheSubsystem>();
	Super::Initialize(Collection);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UWB_PortraitSubsystem::Tick));
}

void UWB_PortraitSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	if (AWB_PortraitStudio_Base* OldStudio = Studio.Get())
	{
		OldStudio->Destroy();
	}
	Queue.Reset();
	Watched.Reset();
	Super::Deinitialize();
}

UWB_PortraitSubsystem* UWB_PortraitSubsystem::GetPortraitSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UWB_PortraitSubsystem>() : nullptr;
}

const UWB_PortraitStudioProfile* UWB_PortraitSubsystem::GetProfile() const
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const UWB_PortraitStudioProfile* Profile = Settings ? Settings->PortraitStudio.LoadSynchronous() : nullptr;
	if (!Profile)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBPortrait, Warning, TEXT("No portrait studio: set Project Settings > Game > Wrecking Ball UI > Portrait Studio (DA_PortraitStudio_Default). No portrait is made."));
		}
	}
	return Profile;
}

FWB_ImageKey UWB_PortraitSubsystem::GetPortraitKey(const APlayerState* Player, bool bFacingRight) const
{
	FWB_ImageKey Key;
	const UWB_PortraitStudioProfile* Profile = GetProfile();
	if (!Player || !Profile)
	{
		return Key;
	}
	Key.Kind = Profile->ImageKind;
	const FUniqueNetIdRepl& NetId = Player->GetUniqueId();
	if (Player->IsABot())
	{
		Key.Owner = TEXT("Bot:") + Player->GetPlayerName();
	}
	else if (NetId.IsValid())
	{
		Key.Owner = NetId.ToString();
	}
	else
	{
		Key.Owner = FString::Printf(TEXT("Player:%d"), Player->GetPlayerId());
	}
	Key.Variant = bFacingRight ? FName(TEXT("Right")) : FName(TEXT("Left"));
	return Key;
}

bool UWB_PortraitSubsystem::BuildSubject(const APlayerState* Player, bool bFacingRight, FWB_PortraitSubject& OutSubject, int32& OutHash) const
{
	const UWB_PortraitStudioProfile* Profile = GetProfile();
	if (!Player || !Profile)
	{
		return false;
	}
	const ACharacter* Character = Profile->CharacterClass ? Profile->CharacterClass->GetDefaultObject<ACharacter>() : nullptr;
	const USkeletalMeshComponent* CharacterMesh = Character ? Character->GetMesh() : nullptr;
	if (!CharacterMesh || !CharacterMesh->GetSkeletalMeshAsset())
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBPortrait, Warning, TEXT("%s: Character Class has no skeletal mesh. No portrait is made."), *Profile->GetName());
		}
		return false;
	}

	const AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
	OutSubject = FWB_PortraitSubject();
	OutSubject.Look = WBPlayer ? WBPlayer->GetLook() : FWB_PlayerLook();
	OutSubject.TeamIndex = WBPlayer ? WBPlayer->GetTeam() : -1;
	OutSubject.Mesh = CharacterMesh->GetSkeletalMeshAsset();
	for (int32 Slot = 0; Slot < CharacterMesh->GetNumMaterials(); ++Slot)
	{
		OutSubject.Materials.Add(CharacterMesh->GetMaterial(Slot));
	}
	FWB_TeamDefinition Team;
	if (OutSubject.TeamIndex >= 0 && UWB_TeamLibrary::GetTeamDefinition(Player, OutSubject.TeamIndex, Team) && Team.TeamMaterial
		&& OutSubject.Materials.IsValidIndex(Profile->TeamMaterialSlot))
	{
		OutSubject.Materials[Profile->TeamMaterialSlot] = Team.TeamMaterial;
	}
	OutSubject.PoseAnimation = Profile->PoseAnimation;
	OutSubject.PoseTime = Profile->PoseTime;
	OutSubject.Yaw = bFacingRight ? Profile->FacingRightYaw : Profile->FacingLeftYaw;

	// Everything the image is made from: same hash = the cached image is still right.
	uint32 Hash = GetTypeHash(OutSubject.Look.Version);
	for (const FGameplayTag& Piece : OutSubject.Look.Pieces)
	{
		Hash = HashCombine(Hash, GetTypeHash(Piece));
	}
	Hash = HashCombine(Hash, GetTypeHash(OutSubject.Mesh->GetPathName()));
	for (const UMaterialInterface* Material : OutSubject.Materials)
	{
		Hash = HashCombine(Hash, GetTypeHash(Material ? Material->GetPathName() : FString()));
	}
	Hash = HashCombine(Hash, GetTypeHash(OutSubject.PoseAnimation ? OutSubject.PoseAnimation->GetPathName() : FString()));
	Hash = HashCombine(Hash, GetTypeHash(OutSubject.PoseTime));
	Hash = HashCombine(Hash, GetTypeHash(OutSubject.Yaw));
	Hash = HashCombine(Hash, GetTypeHash(Profile->ImageSize));
	Hash = HashCombine(Hash, GetTypeHash(Profile->Supersample));
	Hash = HashCombine(Hash, GetTypeHash(Profile->StudioVersion));
	Hash = HashCombine(Hash, GetTypeHash(Profile->StudioClass ? Profile->StudioClass->GetPathName() : FString()));
	OutHash = int32(Hash);
	return true;
}

UTexture* UWB_PortraitSubsystem::RequestPlayerPortrait(APlayerState* Player, bool bFacingRight)
{
	UWB_ImageCacheSubsystem* Cache = GetGameInstance()->GetSubsystem<UWB_ImageCacheSubsystem>();
	FWB_PortraitSubject Subject;
	int32 Hash = 0;
	if (!Player || !Cache || !BuildSubject(Player, bFacingRight, Subject, Hash))
	{
		return nullptr;
	}
	Watch(Player, bFacingRight);
	int32 CachedHash = 0;
	UTexture* Image = Cache->FindImage(GetPortraitKey(Player, bFacingRight), CachedHash);
	if (!Image || CachedHash != Hash)
	{
		QueueJob(Player, bFacingRight, /*bRecapture=*/false, 0.0);
	}
	return Image;
}

void UWB_PortraitSubsystem::RefreshAllPortraits()
{
	for (const FWatchedPortrait& Portrait : Watched)
	{
		if (APlayerState* Player = Portrait.Player.Get())
		{
			QueueJob(Player, Portrait.bFacingRight, /*bRecapture=*/true, 0.0);
		}
	}
}

void UWB_PortraitSubsystem::QueueJob(APlayerState* Player, bool bFacingRight, bool bRecapture, double Delay)
{
	for (const FPortraitJob& Job : Queue)
	{
		if (Job.Player == Player && Job.bFacingRight == bFacingRight && Job.bRecapture == bRecapture)
		{
			return;
		}
	}
	FPortraitJob& Job = Queue.AddDefaulted_GetRef();
	Job.Player = Player;
	Job.bFacingRight = bFacingRight;
	Job.bRecapture = bRecapture;
	Job.NotBefore = FPlatformTime::Seconds() + Delay;
}

void UWB_PortraitSubsystem::Watch(APlayerState* Player, bool bFacingRight)
{
	const bool bKnown = Watched.ContainsByPredicate([Player, bFacingRight](const FWatchedPortrait& Portrait)
	{
		return Portrait.Player == Player && Portrait.bFacingRight == bFacingRight;
	});
	if (!bKnown)
	{
		Watched.Add({ Player, bFacingRight });
	}
	if (AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player))
	{
		if (!BoundPlayers.Contains(WBPlayer))
		{
			BoundPlayers.Add(WBPlayer);
			WBPlayer->OnLookChanged.AddUniqueDynamic(this, &UWB_PortraitSubsystem::HandleLookChanged);
			WBPlayer->OnTeamChanged.AddUniqueDynamic(this, &UWB_PortraitSubsystem::HandleTeamChanged);
		}
	}
	const UWorld* World = Player ? Player->GetWorld() : nullptr;
	AWB_GameState_Base* GameState = World ? World->GetGameState<AWB_GameState_Base>() : nullptr;
	if (GameState && BoundGameState.Get() != GameState)
	{
		BoundGameState = GameState;
		GameState->OnTeamColorsChanged.AddUniqueDynamic(this, &UWB_PortraitSubsystem::HandleTeamColorsChanged);
	}
}

void UWB_PortraitSubsystem::RefreshWatched()
{
	UWB_ImageCacheSubsystem* Cache = GetGameInstance()->GetSubsystem<UWB_ImageCacheSubsystem>();
	Watched.RemoveAll([](const FWatchedPortrait& Portrait) { return !Portrait.Player.IsValid(); });
	for (const FWatchedPortrait& Portrait : Watched)
	{
		APlayerState* Player = Portrait.Player.Get();
		FWB_PortraitSubject Subject;
		int32 Hash = 0;
		if (Cache && BuildSubject(Player, Portrait.bFacingRight, Subject, Hash) && !Cache->HasCurrentImage(GetPortraitKey(Player, Portrait.bFacingRight), Hash))
		{
			QueueJob(Player, Portrait.bFacingRight, /*bRecapture=*/false, 0.0);
		}
	}
}

void UWB_PortraitSubsystem::HandleLookChanged(const FWB_PlayerLook& NewLook)
{
	RefreshWatched();
}

void UWB_PortraitSubsystem::HandleTeamChanged(int32 NewTeamIndex)
{
	RefreshWatched();
}

void UWB_PortraitSubsystem::HandleTeamColorsChanged()
{
	RefreshWatched();
}

AWB_PortraitStudio_Base* UWB_PortraitSubsystem::GetStudio(UWorld* World)
{
	AWB_PortraitStudio_Base* Current = Studio.Get();
	if (Current && Current->GetWorld() == World)
	{
		return Current;
	}
	const UWB_PortraitStudioProfile* Profile = GetProfile();
	if (!World || World->bIsTearingDown || !Profile)
	{
		return nullptr;
	}
	if (!Profile->StudioClass)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBPortrait, Warning, TEXT("%s: Studio Class is empty. No portrait is made."), *Profile->GetName());
		}
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	Current = World->SpawnActor<AWB_PortraitStudio_Base>(Profile->StudioClass, FTransform(Profile->StudioLocation), Params);
	Studio = Current;
	return Current;
}

bool UWB_PortraitSubsystem::Tick(float DeltaTime)
{
	UWB_ImageCacheSubsystem* Cache = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWB_ImageCacheSubsystem>() : nullptr;
	const UWB_PortraitStudioProfile* Profile = Cache ? GetProfile() : nullptr;
	if (!Profile)
	{
		return true;
	}

	// A subject is dressed: capture it once its render state reached the renderer.
	if (CurrentFrames >= 0)
	{
		if (++CurrentFrames < WBPortrait::FramesBeforeCapture)
		{
			return true;
		}
		CurrentFrames = -1;
		APlayerState* Player = CurrentJob.Player.Get();
		AWB_PortraitStudio_Base* CurrentStudio = Studio.Get();
		if (!Player || !CurrentStudio)
		{
			return true;
		}
		TArray<FColor> Pixels;
		const bool bCaptured = CurrentStudio->CaptureImage(Profile->ImageSize, Profile->Supersample, Pixels);
		CurrentStudio->EndCapture();
		UTexture2D* Image = bCaptured ? WBPortrait::MakeTexture(Pixels, FMath::Clamp(Profile->ImageSize, 16, 1024)) : nullptr;
		if (!Image)
		{
			UE_LOG(LogWBPortrait, Warning, TEXT("The portrait of %s could not be captured."), *Player->GetPlayerName());
			return true;
		}
		Cache->StoreImage(GetPortraitKey(Player, CurrentJob.bFacingRight), CurrentHash, Image);
		OnPortraitReady.Broadcast(Player, CurrentJob.bFacingRight, Image);
		if (!CurrentJob.bRecapture && Profile->RecaptureDelay > 0.f)
		{
			QueueJob(Player, CurrentJob.bFacingRight, /*bRecapture=*/true, Profile->RecaptureDelay);
		}
		return true;
	}

	// Next job whose time has come.
	const double Now = FPlatformTime::Seconds();
	for (int32 Index = 0; Index < Queue.Num(); ++Index)
	{
		const FPortraitJob Job = Queue[Index];
		APlayerState* Player = Job.Player.Get();
		if (!Player)
		{
			Queue.RemoveAt(Index--);
			continue;
		}
		if (Job.NotBefore > Now)
		{
			continue;
		}
		Queue.RemoveAt(Index--);
		FWB_PortraitSubject Subject;
		int32 Hash = 0;
		if (!BuildSubject(Player, Job.bFacingRight, Subject, Hash))
		{
			continue;
		}
		if (!Job.bRecapture && Cache->HasCurrentImage(GetPortraitKey(Player, Job.bFacingRight), Hash))
		{
			continue;
		}
		UWorld* World = Player->GetWorld();
		if (!World || World->GetNetMode() == NM_DedicatedServer)
		{
			continue;
		}
		AWB_PortraitStudio_Base* CurrentStudio = GetStudio(World);
		if (!CurrentStudio)
		{
			continue;
		}
		CurrentStudio->DressSubject(Subject);
		CurrentJob = Job;
		CurrentHash = Hash;
		CurrentFrames = 0;
		break;
	}
	return true;
}
