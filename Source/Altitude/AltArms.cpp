#include "AltArms.h"
#include "AltAudio.h"
#include "AltDrone.h"
#include "AltFort.h"
#include "AltRuins.h"
#include "AltFx.h"
#include "AltPlanet.h"
#include "AltScatter.h"
#include "Altitude.h"
#include "Components/AudioComponent.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "Sound/SoundAttenuation.h"
#include "TimerManager.h"

void AltShot::Bullet(FVector& P, FVector& V, double Dt, const FVector& Wind)
{
	const FVector A = V - Wind; V += (A * A.Size() * -BulletDrag - FVector(0, 0, 9.80665)) * Dt; P += V * Dt;
}
void AltShot::Rocket(FVector& P, FVector& V, FVector& Nose, double Age, double Dt, const FVector& Aim, const FVector& Wind)
{
	const FVector To = (Aim - P).GetSafeNormal(); if (!To.IsZero() && FVector::DotProduct(To, Nose) > 0.2 && Age > 0.08)
	{
		// steer the velocity, not just the nose, so it does not swing past the mark
		const FVector Want = (To * 2 - V.GetSafeNormal()).GetSafeNormal(); const double Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Nose, Want), -1.0, 1.0)), Most = 2.2 * Dt; Nose = Angle <= Most ? Want : FQuat(FVector::CrossProduct(Nose, Want).GetSafeNormal(), Most).RotateVector(Nose);
	}
	const FVector A = V - Wind; FVector F = A * A.Size() * -RocketDrag - FVector(0, 0, 9.80665); if (Age < RocketBurn) F += Nose * RocketPush;
	// fins: the tail pulls sideways speed into line with the nose
	const FVector Side = V - Nose * FVector::DotProduct(V, Nose); F -= Side * 3.5; V += F * Dt; P += V * Dt;
}
void FAltMagazine::Step(double Dt)
{
	NextRound = FMath::Max(NextRound - Dt, -Dt); NextRocket = FMath::Max(0.0, NextRocket - Dt); Heat = FMath::Max(0.0, Heat - Dt * (bHot ? 0.42 : 0.30)); if (bHot && Heat < 0.30) bHot = false;
	if (Rockets < 8) { if ((Reload += Dt) >= ReloadTime) { Reload = 0; ++Rockets; } } else Reload = 0;
}
bool FAltMagazine::Fire()
{
	if (Rounds <= 0 || bHot || NextRound > 0) return false;
	--Rounds; NextRound += RoundGap; Side ^= 1; if ((Heat += 0.026) >= 1) { Heat = 1; bHot = true; } return true;
}
bool FAltMagazine::Launch() { if (Rockets <= 0 || NextRocket > 0) return false; --Rockets; NextRocket = RocketGap; Tube = (Tube + 1) % 8; return true; }

AAltArms::AAltArms()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Tracers = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Tracers"); Tracers->SetupAttachment(RootComponent); Tracers->SetMobility(EComponentMobility::Movable); Tracers->SetCollisionEnabled(ECollisionEnabled::NoCollision); Tracers->SetCastShadow(false); Tracers->bAffectDistanceFieldLighting = false;
	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>("MuzzleLight"); MuzzleLight->SetupAttachment(RootComponent); MuzzleLight->SetMobility(EComponentMobility::Movable); MuzzleLight->SetIntensityUnits(ELightUnits::Candelas); MuzzleLight->SetIntensity(0); MuzzleLight->SetAttenuationRadius(1800); MuzzleLight->SetLightColor(FLinearColor(1, 0.62f, 0.28f)); MuzzleLight->SetCastShadows(false);
	FireSound = CreateDefaultSubobject<UAudioComponent>("FireSound"); FireSound->SetupAttachment(RootComponent); FireSound->bAutoActivate = false;
}
void AAltArms::BeginPlay()
{
	Super::BeginPlay(); Tracers->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fort/M_Tracer.M_Tracer"))) Tracers->SetMaterial(0, M);
	for (const TCHAR* N : { TEXT("/Game/Fort/SM_Rocket.SM_Rocket"), TEXT("/Game/Fort/M_Scorch.M_Scorch"), TEXT("/Game/Fort/M_Hole.M_Hole") }) if (UObject* O = LoadObject<UObject>(nullptr, N)) Keep.Add(O);
	Near = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& A = Near->Attenuation; A.bAttenuate = true; A.bSpatialize = true; A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; A.AttenuationShapeExtents = FVector(1200); A.FalloffDistance = 90000; A.dBAttenuationAtMax = -46; A.bAttenuateWithLPF = true; A.LPFRadiusMin = 5000; A.LPFRadiusMax = 90000; A.LPFFrequencyAtMax = 900;
	for (int32 I = 0; I < 6; ++I) FireLights.Add(Lamp(FLinearColor(1, 0.40f, 0.12f), 2400));
}
UPointLightComponent* AAltArms::Lamp(const FLinearColor& C, double R)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetLightColor(C); L->SetAttenuationRadius(R); L->SetCastShadows(false); L->SetSourceRadius(20); L->RegisterComponent(); return L;
}
void AAltArms::Bind(AAltDrone* D, AAltDirector* R, AAltAudio* A)
{
	Drone = D; Director = R; Audio = A; if (Audio) FireSound->SetSound(Audio->Find(TEXT("S_Fire"))); FireSound->AttenuationSettings = Near; FireSound->SetVolumeMultiplier(0.001f); FireSound->Play();
	Forts.Reset(); for (TActorIterator<AAltFort> It(GetWorld()); It; ++It) Forts.Add(*It); Forts.Sort([](const AAltFort& L, const AAltFort& R) { return L.Plan < R.Plan; }); Ruins.Reset(); for (TActorIterator<AAltRuins> It(GetWorld()); It; ++It) Ruins.Add(*It);
}
void AAltArms::Drop(FRocket& R) { if (R.Mesh) R.Mesh->DestroyComponent(); if (R.Trail) R.Trail->Deactivate(); if (R.Light) R.Light->DestroyComponent(); }
void AAltArms::Begin()
{
	Air.Reset(); for (FRocket& R : Flying) Drop(R); Flying.Reset(); for (FFire& F : Burning) if (F.Fx) F.Fx->DestroyComponent(); Burning.Reset(); for (FFlash& F : Flashes) if (F.L) F.L->DestroyComponent(); Flashes.Reset(); for (auto& M : Marks) if (M.IsValid()) M->DestroyComponent(); Marks.Reset(); Cracked.Reset();
	Mag = FAltMagazine(); Shots = Hits = Launched = Blasts = 0; for (TActorIterator<AAltScatter> It(GetWorld()); It; ++It) It->Regrow();
	for (AAltFort* F : Forts) if (F) { F->Bind(Director ? Director->Debris : nullptr, this); F->Rebuild(); }
	for (AAltRuins* R : Ruins) if (R) { R->Bind(Director ? Director->Debris : nullptr, this); R->Rebuild(); }
}
void AAltArms::SoundAt(const TCHAR* N, const FVector& At, double Vol, double Pitch)
{
	if (!Audio || Audio->bQuiet || !Drone) return; const FVector P = At * 100; const float Late = FVector::Dist(P, Drone->GetActorLocation()) / 100 / 330; USoundBase* S = Audio->Find(N); if (!S) return; AAltAudio::Note(this, N, Vol, Late); Vol = FMath::Max(0.001, Vol * AAltAudio::Fx);
	if (Late < 0.03f) { UGameplayStatics::PlaySoundAtLocation(this, S, P, Vol, Pitch, 0, Near); return; }
	FTimerHandle H; TWeakObjectPtr<AAltArms> W(this); TWeakObjectPtr<USoundBase> Ws(S); GetWorldTimerManager().SetTimer(H, [W, Ws, P, Vol, Pitch] { if (W.IsValid() && Ws.IsValid()) UGameplayStatics::PlaySoundAtLocation(W.Get(), Ws.Get(), P, Vol, Pitch, 0, W->Near); }, Late, false);
}
void AAltArms::Mark(const TCHAR* Mat, const FHitResult& H, double Size, float Life)
{
	if (!H.GetComponent() || H.GetComponent()->IsSimulatingPhysics()) return; while (Marks.Num() > 90) { if (Marks[0].IsValid()) Marks[0]->DestroyComponent(); Marks.RemoveAt(0); }
	FRotator R = (-H.ImpactNormal).Rotation(); R.Roll = FMath::FRandRange(0.f, 360.f); UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Fort/%s.%s"), Mat, Mat));
	if (UDecalComponent* D = M ? UGameplayStatics::SpawnDecalAtLocation(this, M, FVector(FMath::Max(12.0, Size * 60), Size * 100, Size * 100), H.ImpactPoint, R, Life) : nullptr) { D->SetFadeOut(Life * 0.8f, Life * 0.2f, false); D->FadeScreenSize = 0.002f; Marks.Add(D); }
}

// Rounds leave the two barrels in turn, each carrying the drone's own speed; the drone is pushed back a little by every one.
void AAltArms::Shoot(float Dt)
{
	Mag.Step(Dt); MuzzleLight->SetIntensity(FMath::Max(0.f, MuzzleLight->Intensity - Dt * 60000)); if (!Drone || Drone->bCrashed || Drone->bReplay || Drone->bHeld || Drone->Craft != EAltCraft::Gun) return;
	const FVector Carry = Drone->State.Vel; for (int32 K = 0; Drone->bTrigger && K < 4 && Mag.Fire(); ++K)
	{
		FVector P, D; Drone->Barrel(Mag.Side, P, D); D = FMath::VRandCone(D, 0.0032); Air.Add({ P + D * AltShot::Muzzle * FMath::FRand() * Dt * 0.6, D * AltShot::Muzzle + Carry, 0, Shots % 2 == 0 }); ++Shots; Drone->Kick(Mag.Side); Drone->State.Vel -= D * 0.045; Drone->Jolt(0.085);
		if (UNiagaraComponent* N = AltFx::Burst(GetWorld(), TEXT("NS_Muzzle"), P, FVector::UpVector, 0.17)) { N->SetWorldRotation(D.Rotation()); N->AttachToComponent(Drone->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform); }
		if (UNiagaraComponent* N = AltFx::Burst(GetWorld(), TEXT("NS_Case"), P - D * 0.72, FVector::UpVector, 1)) N->SetWorldRotation((Drone->State.Rot.GetRightVector() * (Mag.Side ? 1 : -1)).Rotation());
		MuzzleLight->SetWorldLocation((P + D * 0.25) * 100); MuzzleLight->SetIntensity(bNight ? 260 : 3000); if (Audio) Audio->Play(TEXT("S_Shot"), 0.42f, FMath::FRandRange(0.95f, 1.06f));
	}
	if (Drone->bLaunch) { Drone->bLaunch = false; if (Mag.Launch())
	{
		FVector P, D; Drone->TubeEnd(Mag.Tube, P, D); FRocket R; R.P = P; R.Nose = (Drone->AimAtM - P).GetSafeNormal(); if (FVector::DotProduct(R.Nose, D) < 0.8) R.Nose = D; R.V = Carry + R.Nose * 38; R.Aim = Drone->AimAtM; ++Launched; Drone->State.Vel -= R.Nose * 0.5; Drone->Jolt(0.35);
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Cast<UStaticMesh>(Keep.Num() ? Keep[0].Get() : nullptr)); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetupAttachment(RootComponent); M->SetUsingAbsoluteLocation(true); M->RegisterComponent(); M->SetWorldLocationAndRotation(R.P * 100, R.Nose.Rotation()); R.Mesh = M; Keep.Add(M);
		R.Trail = AltFx::Attach(TEXT("NS_RocketTrail"), M, 0.16); if (R.Trail) R.Trail->SetRelativeLocation(FVector(-45, 0, 0)); R.Light = Lamp(FLinearColor(1, 0.55f, 0.22f), 3500); R.Light->SetIntensity(bNight ? 900 : 9000); Flying.Add(R); if (Audio) Audio->Play(TEXT("S_Rocket"), 0.85f, FMath::FRandRange(0.94f, 1.06f));
	} else if (Audio) Audio->Play(TEXT("S_Click"), 0.5f); }
}

void AAltArms::Strike(const FHitResult& H, const FVector& V)
{
	const FVector At = H.ImpactPoint / 100, N = H.ImpactNormal, Dir = V.GetSafeNormal(); UPrimitiveComponent* C = H.GetComponent(); ++Hits; bool bGood = false;
	for (AAltFort* F : Forts) if (F && F == H.GetActor()) { F->Hit(C, H.Item, 18, At, Dir); bGood = true; }
	for (AAltRuins* R : Ruins) if (R && R == H.GetActor() && R->Hit(C, H.Item, 18, At, Dir)) bGood = true;
	if (C && C->IsSimulatingPhysics()) { C->AddImpulseAtLocation(Dir * 9000, H.ImpactPoint); bGood = true; }
	if (bGood) LastHit = GetWorld()->GetTimeSeconds(); const double Away = Drone ? FVector::Dist(At, Drone->State.Pos) : 0; if (Away > 700) return;
	AltFx::Burst(GetWorld(), TEXT("NS_Hit"), At + N * 0.03, N, FMath::Clamp(0.22 + Away * 0.0012, 0.22, 0.7)); if (Away < 220) Mark(TEXT("M_Hole"), H, FMath::FRandRange(0.055, 0.10), 26); if (Hits % 3 == 0) SoundAt(TEXT("S_Hit"), At, 0.35, FMath::FRandRange(0.75, 1.3));
}
void AAltArms::FlyRounds(float Dt)
{
	FCollisionQueryParams Q(TEXT("Bullet"), true, Drone); TArray<FTransform> Show;
	for (int32 I = Air.Num() - 1; I >= 0; --I)
	{
		FRound& R = Air[I]; const FVector Was = R.P; for (int32 K = 0; K < 2; ++K) AltShot::Bullet(R.P, R.V, Dt / 2, Drone ? Drone->BaseWind : FVector::ZeroVector); R.Age += Dt; FHitResult H;
		if (GetWorld()->LineTraceSingleByChannel(H, Was * 100, R.P * 100, ECC_WorldDynamic, Q))
		{
			// close targets are hit within one frame, so that frame draws the round's whole path
			if (R.bTracer) { const FVector End = H.ImpactPoint / 100, D = R.V.GetSafeNormal(); const double L = FMath::Min(FVector::Dist(Was, End), 9.0); if (L > 0.5) Show.Add(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(), (End - D * L * 0.5) * 100, FVector(0.022, 0.022, L))); }
			Strike(H, R.V); Air.RemoveAtSwap(I); continue;
		}
		if (R.Age > 3 || R.P.Z < -1500) { Air.RemoveAtSwap(I); continue; }
		// a tracer is a short streak, thicker with distance so it never drops under a pixel
		if (R.bTracer) { const double Far = Drone ? FVector::Dist(R.P, Drone->State.Pos) : 100, Long = FMath::Clamp(Far * 0.35, 1.5, 8.0), Fat = FMath::Max(0.022, Far * 0.00055); Show.Add(FTransform(FRotationMatrix::MakeFromZ(R.V).ToQuat(), (R.P - R.V.GetSafeNormal() * Long * 0.5) * 100, FVector(Fat, Fat, Long))); }
	}
	Tracers->ClearInstances(); if (Show.Num()) Tracers->AddInstances(Show, false, true);
}
void AAltArms::FlyRockets(float Dt)
{
	FCollisionQueryParams Q(TEXT("Rocket"), true, Drone);
	for (int32 I = Flying.Num() - 1; I >= 0; --I)
	{
		FRocket& R = Flying[I]; const FVector Was = R.P; for (int32 K = 0; K < 4; ++K) { AltShot::Rocket(R.P, R.V, R.Nose, R.Age, Dt / 4, R.Aim, Drone ? Drone->BaseWind : FVector::ZeroVector); R.Age += Dt / 4; } FHitResult H; const bool bHit = GetWorld()->LineTraceSingleByChannel(H, Was * 100, R.P * 100, ECC_WorldDynamic, Q);
		if (bHit || R.Age > 9 || R.P.Z < -1500)
		{
			const FVector At = bHit ? H.ImpactPoint / 100 : R.P, N = bHit ? H.ImpactNormal : FVector::UpVector; AActor* A = H.GetActor(); if (bHit) Mark(TEXT("M_Scorch"), H, 3.4, 90); FRocket Gone = R; Flying.RemoveAt(I); Drop(Gone); Keep.Remove(Gone.Mesh); Blast(At, N, 6.2, A); LastHit = GetWorld()->GetTimeSeconds(); continue;
		}
		R.Mesh->SetWorldLocationAndRotation(R.P * 100, (R.Nose.ToOrientationQuat() * FRotator(0, 0, R.Age * 1400).Quaternion())); if (R.Light) { R.Light->SetWorldLocation((R.P - R.Nose * 0.8) * 100); if (R.Age > AltShot::RocketBurn) { R.Light->SetIntensity(0); if (R.Trail && R.Trail->IsActive()) R.Trail->Deactivate(); } }
	}
}

// An explosion: light, sound, burning scraps, thrown debris, broken stone, felled trees, and a shove for the drone itself.
void AAltArms::Blast(const FVector& At, const FVector& N, double R, AActor* Struck)
{
	++Blasts; UWorld* W = GetWorld(); const float Now = W->GetTimeSeconds(); AltFx::Burst(W, TEXT("NS_Blast"), At + N * 0.4, N, R * 0.62);
	if (Flashes.Num() < 5) { FFlash F; F.L = Lamp(FLinearColor(1, 0.58f, 0.26f), R * 1500); F.L->SetWorldLocation((At + N * R * 0.35) * 100); F.L->SetSourceRadius(R * 25); F.Born = Now; F.Life = 0.75f; F.Peak = (bNight ? 4200 : 110000) * R; F.L->SetIntensity(F.Peak); Flashes.Add(F); }
	SoundAt(TEXT("S_Blast"), At, 1.6, FMath::Clamp(1.25 - R * 0.05, 0.7, 1.2)); int32 Moved = 0; for (AAltFort* F : Forts) if (F) Moved += F->Blast(At, R); for (AAltRuins* X : Ruins) if (X) Moved += X->Blast(At, R);
	// loose things nearby are thrown outward
	TArray<FOverlapResult> Near_; W->OverlapMultiByObjectType(Near_, At * 100, FQuat::Identity, FCollisionObjectQueryParams(ECC_PhysicsBody), FCollisionShape::MakeSphere(R * 200)); for (const FOverlapResult& O : Near_) if (UPrimitiveComponent* C = O.GetComponent(); C && C->IsSimulatingPhysics()) { const FVector D = C->GetComponentLocation() / 100 - At; const double K = FMath::Max(0.0, 1 - D.Size() / (R * 2)); C->AddImpulse((D.GetSafeNormal() + FVector(0, 0, 0.35)) * 2100 * K * K, NAME_None, true); }
	for (TActorIterator<AAltScatter> It(W); It; ++It) if (It->ActorHasTag("Tree") && Director) It->Fell(At, R * 1.15, Director->Debris, this);
	const bool bRock = Struck && Struck->ActorHasTag("Mountain"); if (bRock && Director && Director->Debris) Director->Debris->Chips(At, N, 16, 24);
	// small floating rocks and incoming moons crack after enough hits
	if (Director && Struck)
	{
		if (Struck->ActorHasTag("Shard")) { double& Took = Cracked.FindOrAdd(Struck); if ((Took += R) > 14 + 40 * Struck->GetActorScale3D().X) Director->BreakShard(Struck, FVector::ZeroVector, At); }
		if (AAltPlanet* P = Cast<AAltPlanet>(Struck)) { double& Took = Cracked.FindOrAdd(Struck); if ((Took += R) > P->RadiusM * 0.9) Director->BreakPlanet(P, At); }
	}
	if (Drone && !Drone->bCrashed) { const FVector D = Drone->State.Pos - At; const double Far = D.Size(); Drone->Jolt(FMath::Clamp(2.0 * R / FMath::Max(Far, R), 0.0, 1.6)); if (Far < R * 3) Drone->Push(D.GetSafeNormal() * 11 * FMath::Square(1 - Far / (R * 3)), FMath::VRand() * 1.2 * (1 - Far / (R * 3))); if (Far < R * 1.25) Drone->Hurt(0.75 * FMath::Square(1 - Far / (R * 1.25)), D); }
	// burning scraps land around the crater; timber always catches
	FCollisionQueryParams Q(TEXT("Scrap"), true, Drone); const int32 Want = R > 7 ? 4 : FMath::RandRange(1, 3); for (int32 I = 0, Made = 0; I < 9 && Made < Want; ++I)
	{
		const FVector D = (N * 0.4 + FMath::VRand() + FVector(0, 0, -0.35)).GetSafeNormal(); FHitResult H; const FVector From = At + N * 0.5; if (W->LineTraceSingleByChannel(H, From * 100, (From + D * R * 1.5) * 100, ECC_WorldDynamic, Q) && (H.ImpactNormal.Z > 0.35 || H.GetComponent() && H.GetActor() && H.GetActor()->ActorHasTag("Fort") && Cast<AAltFort>(H.GetActor())->Timber(H.GetComponent()))) { Ignite(H.ImpactPoint / 100, FMath::FRandRange(0.35, 0.95), FMath::FRandRange(12.f, 26.f)); ++Made; }
	}
	UE_LOG(LogAlt, Display, TEXT("Blast %.1f m at (%.0f %.0f %.0f), %d fort parts moved, %d fires"), R, At.X, At.Y, At.Z, Moved, Burning.Num());
}
void AAltArms::Ignite(const FVector& At, double Size, float Secs, USceneComponent* On)
{
	if (Burning.Num() >= 20) { int32 Old = INDEX_NONE; for (int32 I = 0; I < Burning.Num(); ++I) if (Burning[I].Die < 1e5 && (Old == INDEX_NONE || Burning[I].Die < Burning[Old].Die)) Old = I; if (Old == INDEX_NONE) return; if (Burning[Old].Fx) Burning[Old].Fx->Deactivate(); Burning.RemoveAt(Old); }
	for (const FFire& F : Burning) if (!On && !F.On.IsValid() && FVector::Dist(F.At, At) < (F.Size + Size) * 0.45) return;
	FFire F; F.At = At; F.Size = Size; F.Die = Secs > 1e5 ? 1e9 : GetWorld()->GetTimeSeconds() + Secs; F.On = On; F.Fx = On ? AltFx::Attach(TEXT("NS_Fire"), On, Size) : AltFx::Burst(GetWorld(), TEXT("NS_Fire"), At, FVector::UpVector, Size); Burning.Add(F);
}
void AAltArms::TendFires(float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector Here = Drone ? Drone->State.Pos : FVector::ZeroVector; const bool bTick = (BurnClock += Dt) > 0.4f; if (bTick) BurnClock = 0; TArray<TPair<double, int32>> Order;
	for (int32 I = Burning.Num() - 1; I >= 0; --I)
	{
		FFire& F = Burning[I]; if (F.On.IsValid()) F.At = F.On->GetComponentLocation() / 100; if (Now > F.Die) { if (F.Fx) F.Fx->Deactivate(); Burning.RemoveAt(I); continue; }
		if (bTick && F.Die < 1e8) for (AAltFort* Ft : Forts) if (Ft) Ft->Burn(F.At, F.Size + 0.5, 3.2); // braziers are safe where they stand
	}
	// The nearest fire throws shadows. A shadow is only cheap while its light stays put, so a fire keeps its lamp until another is clearly nearer.
	auto Kept = [this](const FVector& At) { for (int32 K = 0; K < 2; ++K) if (FVector::DistSquared(At, ShadeAt[K]) < 0.04) return K; return -1; };
	for (int32 I = 0; I < Burning.Num(); ++I) Order.Emplace(FVector::Dist(Burning[I].At, Here) / Burning[I].Size * (Kept(Burning[I].At) >= 0 ? 0.7 : 1), I); Order.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
	if (Order.Num() > 1 && (Kept(Burning[Order[0].Value].At) == 1 || Kept(Burning[Order[1].Value].At) == 0)) Order.Swap(0, 1);
	for (int32 I = 0; I < FireLights.Num(); ++I)
	{
		UPointLightComponent* L = FireLights[I]; if (!Order.IsValidIndex(I)) { L->SetIntensity(0); continue; } const FFire& F = Burning[Order[I].Value]; const double T = Now * 7 + F.At.X * 3.1; const float Fl = 0.80f + 0.20f * FMath::PerlinNoise1D(T) + 0.12f * FMath::PerlinNoise1D(T * 2.7);
		const bool bShade = I < 1 && bNight && !F.On.IsValid(); /* each shadowed fire costs 1.5 ms */ if (I < 2) ShadeAt[I] = F.At;
		const FVector Spot = (F.At + FVector(bShade ? 0 : 0.12 * FMath::PerlinNoise1D(T * 0.9), bShade ? 0 : 0.12 * FMath::PerlinNoise1D(T * 1.1 + 9), F.Size * 1.5)) * 100; if (!L->GetComponentLocation().Equals(Spot, 0.1)) L->SetWorldLocation(Spot); if (const float Reach = Drone && Drone->bIndoors ? 1200 : 2400; L->AttenuationRadius != Reach) L->SetAttenuationRadius(Reach); L->SetIntensity((bNight ? 420 : 2200) * FMath::Square(F.Size + 0.45) * Fl * FMath::Clamp((F.Die - Now) / 3, 0.f, 1.f)); if (L->CastShadows != bShade) L->SetCastShadows(bShade);
	}
	if (Order.Num()) { const FFire& F = Burning[Order[0].Value]; FireSound->SetWorldLocation(F.At * 100); } FireSound->SetVolumeMultiplier(FMath::Max(0.001f, Audio && !Audio->bQuiet && Order.Num() ? 0.9f * AAltAudio::Fx : 0.f));
	for (int32 I = Flashes.Num() - 1; I >= 0; --I) { FFlash& F = Flashes[I]; const float A = (Now - F.Born) / F.Life; if (A >= 1) { F.L->DestroyComponent(); Flashes.RemoveAt(I); } else F.L->SetIntensity(F.Peak * FMath::Pow(1 - A, 3.f)); }
}
void AAltArms::Tick(float Dt) { Super::Tick(Dt); Dt = FMath::Min(Dt, 0.1f); Shoot(Dt); FlyRounds(Dt); FlyRockets(Dt); TendFires(Dt); }
