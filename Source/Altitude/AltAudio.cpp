#include "AltAudio.h"
#include "AltDrone.h"
#include "AltPlanet.h"
#include "Altitude.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
AAltAudio::AAltAudio()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	auto Make = [this](const TCHAR* N) { UAudioComponent* C = CreateDefaultSubobject<UAudioComponent>(N); C->SetupAttachment(RootComponent); C->bAutoActivate = false; C->bIsUISound = false; return C; };
	Engine = Make(TEXT("Engine")); Wind = Make(TEXT("Wind")); Rumble = Make(TEXT("Rumble")); Hiss = Make(TEXT("Hiss"));
}
USoundBase* AAltAudio::Find(const TCHAR* N)
{
	if (TObjectPtr<USoundBase>* S = Sounds.Find(N)) return *S;
	USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/%s.%s"), N, N)); if (!S) UE_LOG(LogAlt, Warning, TEXT("Sound %s is missing"), N); return Sounds.Add(N, S);
}
void AAltAudio::BeginPlay()
{
	Super::BeginPlay(); Far = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& A = Far->Attenuation; A.bAttenuate = true; A.bSpatialize = true; A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; A.AttenuationShapeExtents = FVector(9000); A.FalloffDistance = 320000; A.dBAttenuationAtMax = -38; A.bAttenuateWithLPF = true; A.LPFRadiusMin = 15000; A.LPFRadiusMax = 250000; A.LPFFrequencyAtMax = 700;
	Rumble->AttenuationSettings = Far;
	for (auto& [C, N] : TArray<TPair<UAudioComponent*, const TCHAR*>>{ { Engine, TEXT("S_Engine") }, { Wind, TEXT("S_Wind") }, { Rumble, TEXT("S_Rumble") }, { Hiss, TEXT("S_Static") } }) { C->SetSound(Find(N)); C->SetVolumeMultiplier(0.001f); C->Play(); }
}
void AAltAudio::Play(const TCHAR* N, float V, float P) { if (USoundBase* S = Find(N)) UGameplayStatics::PlaySound2D(this, S, V, P); }
void AAltAudio::Voice(const TCHAR* N, float Every)
{
	const double Now = GetWorld()->GetTimeSeconds(); double& L = Said.FindOrAdd(N, -1000); if (Now - L < Every || Now < TalkUntil) return;
	L = Now; if (USoundBase* S = Find(N)) { TalkUntil = Now + S->GetDuration() + 0.3; UGameplayStatics::PlaySound2D(this, S, 0.9f); }
}
void AAltAudio::Tick(float Dt)
{
	Super::Tick(Dt); if (!Drone) return; const float On = bQuiet ? 0 : 1, Q = FMath::Clamp(Drone->State.Airspeed / 70, 0.0, 1.4); const bool bNose = Drone->CameraMode == EAltCamera::Nose, bDead = Drone->bCrashed;
	const double Load = Drone->Controls.Throttle * Drone->PowerAvailable; if (Drone->Gun() != bRotor) { bRotor = Drone->Gun(); Engine->SetSound(Find(bRotor ? TEXT("S_Rotor") : TEXT("S_Engine"))); Engine->Play(); } if (Drone->bNightVision != bTube) { bTube = Drone->bNightVision; if (On > 0) Play(bTube ? TEXT("S_NightOn") : TEXT("S_Click"), 0.5f); }
	Engine->SetWorldLocation(Drone->GetActorLocation()); Engine->SetPitchMultiplier(bRotor ? 0.72 + 0.62 * Load + 0.05 * Q : 0.62 + 0.75 * Load + 0.12 * Q); Engine->SetVolumeMultiplier(FMath::Max(0.001, On * (bDead ? 0 : (0.16 + 0.42 * Load) * (Drone->CameraMode == EAltCamera::Cinematic ? 0.5 : 1))));
	Wind->SetPitchMultiplier(0.75 + 0.45 * Q); Wind->SetVolumeMultiplier(FMath::Max(0.001f, On * (0.10f + 0.55f * Q * Q + 0.02f * float(Drone->Wind.Size()))));
	Hiss->SetVolumeMultiplier(FMath::Max(0.001f, On * (bNose ? 0.35f : 0.12f) * FMath::Clamp((0.45f - float(Drone->Signal.Strength)) / 0.4f, 0.f, 1.f)));
	if (Director)
	{
		if (const AAltPlanet* P = Director->Nearest()) { Rumble->SetWorldLocation(P->GetActorLocation()); if (P->TimeLeft < 9 && On > 0) Voice(TEXT("V_Incoming"), 14); } else Rumble->SetWorldLocation(Director->LastImpactM * 100);
		Rumble->SetVolumeMultiplier(FMath::Max(0.001f, On * float(Director->Rumble) * 1.6f)); Rumble->SetPitchMultiplier(0.8f + 0.25f * float(Director->Rumble));
		if (Director->LastImpactAt > HeardImpact && On > 0)
		{
			HeardImpact = Director->LastImpactAt; const FVector At = Director->LastImpactM * 100; const float Size = Director->LastImpactR, Late = FMath::Max(0.02f, float(FVector::Dist(At, Drone->GetActorLocation()) / 100 / 320)); FTimerHandle H; TWeakObjectPtr<AAltAudio> W(this);
			GetWorldTimerManager().SetTimer(H, [W, At, Size] { if (AAltAudio* A = W.Get()) if (USoundBase* S = A->Find(TEXT("S_Impact"))) UGameplayStatics::PlaySoundAtLocation(A, S, At, FMath::Clamp(0.8f + Size / 90, 0.8f, 2.2f), FMath::Clamp(1.2f - Size / 260, 0.65f, 1.2f), 0, A->Far); }, Late, false);
		}
	}
	const double Hurt = Drone->Damage.LeftWing + Drone->Damage.RightWing; if (On > 0) { if (Hurt > HurtBefore + 0.01 && !bDead) Play(TEXT("S_Scrape"), 0.8f, FMath::FRandRange(0.85f, 1.15f)); if (bDead && !bWasCrashed) Play(TEXT("S_Crash")); }
	HurtBefore = Hurt; bWasCrashed = bDead; if (On <= 0 || bDead) return;
	if (Drone->bTerrainAhead) Voice(TEXT("V_PullUp"), 4); if (Drone->State.bStalled) Voice(TEXT("V_Stall"), 4); if (Drone->Signal.Link == EAltLink::Lost) Voice(TEXT("V_SignalLost"), 15); else if (Drone->Signal.Link == EAltLink::Noisy) Voice(TEXT("V_SignalLow"), 25);
	if (Drone->Battery.Left(AltAir::TemperatureC(Drone->AltitudeM()) - Drone->ExtraColdC) < 0.2) Voice(TEXT("V_BatteryLow"), 30);
}
