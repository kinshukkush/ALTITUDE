#include "AltPlanet.h"
#include "AltScatter.h"
#include "AltDrone.h"
#include "Altitude.h"
#include "AltFx.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NiagaraComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/StrongObjectPtr.h"

double AltFair::DangerRadius(double R) { return 2.2 * R + 60; }
double AltFair::EscapeTime(double Dist, double Danger, double Speed) { return FMath::Max(0.0, Danger - Dist) / FMath::Max(Speed, 15.0); }
double AltFair::ApproachTime(double Dist, double Danger, double Speed, double Difficulty)
{
	const double React = FMath::Lerp(6.0, 3.0, FMath::Clamp(Difficulty, 0.0, 1.0)); // time to notice and decide
	return FMath::Max(FMath::Lerp(17.0, 9.0, FMath::Clamp(Difficulty, 0.0, 1.0)), EscapeTime(Dist, Danger, Speed) * 1.5 + React);
}

// Meshes stay loaded for the whole session, so nothing is read from disk at the moment of an impact.
static FString Root = TEXT("World2"); static bool bThird = false; // the third level shares the meshes of the second and has rock materials of its own
FString AltWorldRoot(const UObject* Near) { if (const UWorld* W = Near ? Near->GetWorld() : nullptr) { Root = W->GetMapName().EndsWith(TEXT("L_Archipelago")) ? TEXT("World") : TEXT("World2"); bThird = W->GetMapName().EndsWith(TEXT("L_Archipelago3")); } return Root; }
static UStaticMesh* WorldMesh(const FString& N)
{
	static TMap<FString, TStrongObjectPtr<UStaticMesh>> Held; if (const auto* M = Held.Find(Root + N)) return M->Get();
	return Held.Add(Root + N, TStrongObjectPtr<UStaticMesh>(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/%s/Import/%s/StaticMeshes/%s.%s"), *Root, *N, *N, *N)))).Get();
}
// Remembered after the first use, and rock of the third level is looked up there first. Asking the disk again at an impact, even for something that is not there, stops the picture.
static UMaterialInterface* WorldMat(const FString& N)
{
	static TMap<FString, TStrongObjectPtr<UMaterialInterface>> Held; const FString Key = (bThird ? TEXT("3") : TEXT("")) + Root + N; if (const auto* M = Held.Find(Key)) return M->Get();
	const bool bOwn = bThird && !N.StartsWith(TEXT("MI_Planet")) && !N.StartsWith(TEXT("MI_Concrete")); UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/%s/%s.%s"), bOwn ? TEXT("World3") : *Root, *N, *N));
	return Held.Add(Key, TStrongObjectPtr<UMaterialInterface>(M)).Get();
}

// ---------------------------------------------------------------- planet
AAltPlanet::AAltPlanet()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh"); RootComponent = Mesh; Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName("BlockAllDynamic");
}

void AAltPlanet::Launch(const FVector& From, const FVector& At, const FVector& N, double R, double Seconds, int32 K)
{
	RadiusM = R; AimM = At; AimNormal = N; Total = TimeLeft = Seconds; Kind = K % 2 ? TEXT("SM_Planet_B") : TEXT("SM_Planet_A"); VelMs = (At - From) / Seconds;
	Mesh->SetStaticMesh(WorldMesh(Kind)); if (UMaterialInterface* M = WorldMat(K % 3 == 1 ? TEXT("MI_Planet_Red") : TEXT("MI_Planet"))) Mesh->SetMaterial(0, M);
	SetActorLocationAndRotation(From * 100, FRotator(K * 47, K * 91, K * 13)); SetActorScale3D(FVector(R / 50)); FRandomStream Rs(K * 733 + 5);
	const double S = 160 / FMath::Max(R, 12.0) + 2; Spin = FRotator(Rs.FRandRange(-S, S), Rs.FRandRange(-S, S), Rs.FRandRange(-S, S));
	Trail = AltFx::Attach(TEXT("NS_Trail"), Mesh, R);
}

void AAltPlanet::Tick(float Dt)
{
	Super::Tick(Dt); TimeLeft -= Dt;
	SetActorLocationAndRotation(GetActorLocation() + VelMs * 100 * Dt, GetActorQuat() * (Spin * Dt).Quaternion());
}

// ---------------------------------------------------------------- debris
AAltDebris::AAltDebris() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); }

UStaticMesh* AAltDebris::MeshOf(const FString& N) { if (TObjectPtr<UStaticMesh>* M = Cache.Find(N)) return *M; return Cache.Add(N, WorldMesh(N)); }

// Piece names and centres, written by Tools/Art/mountains.py and shipped in Content/World/Pieces.
const TArray<TPair<FString, FVector>>& AAltDebris::SetOf(const FString& Name)
{
	if (const auto* S = Sets.Find(Name)) return *S;
	TArray<TPair<FString, FVector>>& Out = Sets.Add(Name); FString Text; TSharedPtr<FJsonObject> J;
	if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / Root / TEXT("Pieces") / Name + TEXT(".json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J)
		for (const auto& [K, V] : J->Values) { const auto& A = V->AsArray(); Out.Emplace(FString(K), FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber())); }
	if (Out.IsEmpty()) UE_LOG(LogAlt, Error, TEXT("No broken pieces for %s"), *Name);
	return Out;
}

void AAltDebris::Preload()
{
	AltWorldRoot(this);
	int32 N = 0; for (const TCHAR* Set : { TEXT("SM_Planet_A_Bits"), TEXT("SM_Planet_B_Bits"), TEXT("SM_Mtn_Shard_Bits"), TEXT("SM_Mtn_ShardB_Bits"), TEXT("SM_Mtn_ShardC_Bits"), TEXT("SM_Mtn_ShardD_Bits"), TEXT("SM_Mtn_Spire_Peak") }) if (Root == TEXT("World2") || !(FString(Set).Contains(TEXT("ShardC")) || FString(Set).Contains(TEXT("ShardD")))) for (const auto& [Name, At] : SetOf(Set)) N += MeshOf(Name) != nullptr;
	for (const TCHAR* M : { TEXT("SM_Rock_A"), TEXT("SM_Rock_B"), TEXT("SM_Rock_C"), TEXT("SM_Planet_A"), TEXT("SM_Planet_B") }) N += MeshOf(M) != nullptr;
	for (const TCHAR* M : { TEXT("MI_Planet"), TEXT("MI_Planet_Red"), TEXT("MI_Mountain"), TEXT("MI_Debris") }) WorldMat(M); if (bThird) for (const TCHAR* M : { TEXT("MI_Mountain_Shard0"), TEXT("MI_Mountain_Shard1"), TEXT("MI_Mountain_Shard2"), TEXT("MI_Mountain_Spire") }) WorldMat(M);
	UE_LOG(LogAlt, Display, TEXT("Rock pieces ready: %d"), N);
}

UStaticMeshComponent* AAltDebris::Add(UStaticMesh* M, const FTransform& T, const FVector& Vel, const FVector& SpinDeg, float Life, bool bSolid)
{
	if (!M) return nullptr;
	while (Bits.Num() >= MaxBits) { if (Bits[0].C) { Keep.RemoveSwap(Bits[0].C); Bits[0].C->DestroyComponent(); } Bits.RemoveAt(0); }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->SetupAttachment(RootComponent);
	C->SetWorldTransform(T); C->SetCollisionProfileName("PhysicsActor"); C->SetCollisionResponseToChannel(ECC_PhysicsBody, bSolid ? ECR_Block : ECR_Ignore); C->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block); if (M->GetBounds().SphereRadius * T.GetScale3D().GetAbsMax() > 250) C->SetCollisionResponseToChannel(ALT_CLIFF, ECR_Ignore);
	C->bReceivesDecals = false; C->RegisterComponent(); C->SetSimulatePhysics(true); C->SetLinearDamping(0.03f); C->SetAngularDamping(0.05f); C->SetPhysicsLinearVelocity(Vel * 100); C->SetPhysicsAngularVelocityInDegrees(SpinDeg);
	Keep.Add(C); Bits.Add({ C, float(GetWorld()->GetTimeSeconds()) + Life, float(T.GetScale3D().X) }); return C;
}

int32 AAltDebris::Shatter(const FString& Set, const FTransform& W, const FVector& Vel, const FVector& FromM, double Push, const FString& Mat, float Life)
{
	UMaterialInterface* M = WorldMat(Mat); int32 Made = 0;
	for (const auto& [Name, Centre] : SetOf(Set))
	{
		const FVector At = W.TransformPosition(Centre * 100), Away = (At / 100 - FromM); const double D = FMath::Max(Away.Size(), 1.0);
		const FVector V = Vel + Away / D * Push * FMath::FRandRange(0.5, 1.2) / (1 + D / 220) + FMath::VRand() * Push * 0.18;
		if (UStaticMeshComponent* C = Add(MeshOf(Name), FTransform(W.GetRotation(), At, W.GetScale3D()), V, FMath::VRand() * FMath::FRandRange(4.0, 40.0), Life * FMath::FRandRange(0.8, 1.2), true)) { if (M) C->SetMaterial(0, M); ++Made; }
	}
	return Made;
}

void AAltDebris::Throw(const FVector& At, const FVector& N, double R, int32 Count, const FVector& KeepClear, float Life)
{
	static const TCHAR* Kinds[] = { TEXT("SM_Rock_A"), TEXT("SM_Rock_B"), TEXT("SM_Rock_C") };
	for (int32 I = 0; I < Count; ++I)
	{
		FVector Dir = (N * 0.7 + FMath::VRand()).GetSafeNormal(); if (FVector::DotProduct(Dir, N) < 0.1) Dir = (Dir + N).GetSafeNormal();
		// leave the pilot a way out: no boulder is thrown inside a 25 degree cone toward the escape side
		if (!KeepClear.IsZero() && FVector::DotProduct(Dir, KeepClear) > 0.906) Dir = (Dir - KeepClear * 1.2).GetSafeNormal();
		const double Size = FMath::Clamp(R * 0.02 * FMath::Pow(FMath::FRandRange(0.05, 1.0), -0.7), 0.6, R * 0.22);
		if (UStaticMeshComponent* C = Add(MeshOf(Kinds[I % 3]), FTransform(FMath::VRand().ToOrientationQuat(), (At + N * (Size + 3) + Dir * R * FMath::FRandRange(0.3, 0.9)) * 100, FVector(Size)), Dir * FMath::FRandRange(18.0, 62.0) * FMath::Clamp(R / 40, 0.6, 1.8), FMath::VRand() * 220, Life * FMath::FRandRange(0.6, 1.1), false)) { if (Size > R * 0.10) AltFx::Attach(TEXT("NS_Trail"), C, Size * 0.8); }
	}
}

void AAltDebris::Remove(UStaticMeshComponent* C) { if (!C) return; Keep.RemoveSwap(C); Bits.RemoveAll([C](const FBit& B) { return B.C == C; }); C->DestroyComponent(); }

void AAltDebris::Chips(const FVector& At, const FVector& N, int32 Count, double Speed)
{
	static const TCHAR* Kinds[] = { TEXT("SM_Rock_A"), TEXT("SM_Rock_B"), TEXT("SM_Rock_C") };
	for (int32 I = 0; I < Count; ++I) { const FVector Dir = (N * 0.9 + FMath::VRand()).GetSafeNormal(); Add(MeshOf(Kinds[I % 3]), FTransform(FMath::VRand().ToOrientationQuat(), (At + N * 0.6 + Dir * 0.5) * 100, FVector(FMath::FRandRange(0.07, 0.34))), Dir * Speed * FMath::FRandRange(0.15, 0.7), FMath::VRand() * 500, 9, false); }
}

void AAltDebris::Tick(float Dt)
{
	Super::Tick(Dt); const float Now = GetWorld()->GetTimeSeconds();
	for (int32 I = Bits.Num() - 1; I >= 0; --I)
	{
		FBit& B = Bits[I]; if (!B.C) { Bits.RemoveAt(I); continue; }
		// pieces drop into the cloud sea and are cleared once out of sight
		if (Now > B.Die || B.C->GetComponentLocation().Z < -170000) { Keep.RemoveSwap(B.C); B.C->DestroyComponent(); Bits.RemoveAt(I); }
	}
}

// ---------------------------------------------------------------- director
AAltDirector::AAltDirector() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); }
void AAltDirector::BeginPlay() { Super::BeginPlay(); Debris = GetWorld()->SpawnActor<AAltDebris>(); Debris->Preload(); AltFx::Preload(); }
void AAltDirector::Begin(AAltDrone* D, double Start, bool bRand) { Clear(); Drone = D; Difficulty = Start; bRandom = bRand; Clock = 0; NextIn = 10; Impacts = Survived = ShotDown = 0; }

void AAltDirector::Clear()
{
	for (AAltPlanet* P : Planets) if (P) P->Destroy();
	Planets.Empty(); Waves.Empty(); Rumble = 0; LastImpactAt = -100;
	for (AActor* A : Hidden) if (A) { A->SetActorHiddenInGame(false); A->SetActorEnableCollision(true); }
	Hidden.Empty(); if (Debris) Debris->Destroy(); if (GetWorld()) { Debris = GetWorld()->SpawnActor<AAltDebris>(); Debris->Preload(); }
}

const AAltPlanet* AAltDirector::Nearest(double* Out) const
{
	const AAltPlanet* Best = nullptr; double T = 1e9;
	for (const AAltPlanet* P : Planets) if (P && P->TimeLeft < T) { T = P->TimeLeft; Best = P; }
	if (Out) *Out = T; return Best;
}

bool AAltDirector::PickTarget(FVector& At, FVector& N, AActor*& Rock) const
{
	const FVector Here = Drone->State.Pos, Ahead = Here + Drone->State.Vel * 9; FCollisionQueryParams Q(TEXT("Aim"), false, Drone); FHitResult H;
	for (int32 K = 0; K < 24; ++K)
	{
		const FVector To = Ahead + FVector(FMath::FRandRange(-900.0, 900.0), FMath::FRandRange(-900.0, 900.0), 900);
		if (!GetWorld()->LineTraceSingleByChannel(H, To * 100, (To - FVector(0, 0, 1600)) * 100, ECC_WorldStatic, Q) || !H.GetActor() || !H.GetActor()->ActorHasTag("Mountain")) continue;
		if (FVector::Dist(H.ImpactPoint / 100, Here) < 160) continue;
		At = H.ImpactPoint / 100; N = H.ImpactNormal; Rock = H.GetActor(); return true;
	}
	return false;
}

AAltPlanet* AAltDirector::Send(const FVector& At, const FVector& N, AActor* Target, double R, double Seconds)
{
	const double A = FMath::FRandRange(0.0, 2.0 * PI), Speed = FMath::FRandRange(55.0, 95.0); const FVector Side(FMath::Cos(A), FMath::Sin(A), 0), In = (N * 0.5 + Side * 0.8 + FVector(0, 0, 0.75)).GetSafeNormal();
	AAltPlanet* P = GetWorld()->SpawnActor<AAltPlanet>(); P->Struck = Target; const FVector End = At + N * R * 0.55;
	P->Launch(End + In * Speed * Seconds, End, N, R, Seconds, ++Impacts); Planets.Add(P);
	UE_LOG(LogAlt, Display, TEXT("Planet %d: radius %.0f m, lands in %.1f s on %s, %.0f m from the drone"), Impacts, R, Seconds, *GetNameSafe(Target), Drone ? FVector::Dist(At, Drone->State.Pos) : 0.0);
	return P;
}

void AAltDirector::Impact(AAltPlanet* P)
{
	const FVector At = P->AimM, N = P->AimNormal; const double R = P->RadiusM; const FVector Clear = Drone ? (Drone->State.Pos - At).GetSafeNormal() : FVector::ZeroVector; const float Now = GetWorld()->GetTimeSeconds();
	Debris->Shatter(P->Kind + TEXT("_Bits"), P->GetActorTransform(), P->VelMs * -0.10 + N * 7, At - N * R * 0.3, FMath::Clamp(R * 0.45, 12.0, 34.0), P->Mesh->GetMaterial(0) ? P->Mesh->GetMaterial(0)->GetName() : TEXT("MI_Planet"), 34);
	Debris->Throw(At, N, R, FMath::Clamp(int32(16 + R * 0.35), 16, 48), Clear, 20);
	// the small floating rocks are weak: a big enough strike breaks the whole island
	AActor* Rock = P->Struck.Get(); if (Rock && R > 22 * Rock->GetActorScale3D().X) BreakShard(Rock, P->VelMs * 0.12, At);
	AltFx::Burst(GetWorld(), TEXT("NS_Impact"), At + N * R * 0.2, N, R); AltFx::Burst(GetWorld(), TEXT("NS_Sparks"), At + N * R * 0.3, N, R);
	Waves.Add({ At, R * 0.5, 1, R, false }); LastImpactM = At; LastImpactAt = Now; LastImpactR = R; ++Survived;
	UE_LOG(LogAlt, Display, TEXT("Impact: radius %.0f m on %s, %d pieces live"), R, *GetNameSafe(Rock), Debris->Live());
	P->Destroy();
}

bool AAltDirector::BreakShard(AActor* Rock, const FVector& Vel, const FVector& At)
{
	UStaticMeshComponent* RM = Rock ? Rock->FindComponentByClass<UStaticMeshComponent>() : nullptr; const FString N = RM && RM->GetStaticMesh() ? RM->GetStaticMesh()->GetName() : FString(); if (!N.StartsWith(TEXT("SM_Mtn_Shard")) || Rock->ActorHasTag("Home") || Rock->IsHidden()) return false;
	Debris->Shatter(N + TEXT("_Bits"), Rock->GetActorTransform(), Vel, At, 22, bThird && RM->GetMaterial(0) ? RM->GetMaterial(0)->GetName() : FString(TEXT("MI_Mountain")), 40); Rock->SetActorHiddenInGame(true); Rock->SetActorEnableCollision(false); Hidden.Add(Rock); return true;
}
// Shot down before it lands.
void AAltDirector::BreakPlanet(AAltPlanet* P, const FVector& At)
{
	if (!P || !Planets.Contains(P)) return; const FVector C = P->GetActorLocation() / 100; Debris->Shatter(P->Kind + TEXT("_Bits"), P->GetActorTransform(), P->VelMs * 0.7, At, FMath::Clamp(P->RadiusM * 0.5, 12.0, 34.0), P->Mesh->GetMaterial(0) ? P->Mesh->GetMaterial(0)->GetName() : TEXT("MI_Planet"), 34);
	AltFx::Burst(GetWorld(), TEXT("NS_Impact"), C, FVector::UpVector, P->RadiusM); LastImpactM = C; LastImpactAt = GetWorld()->GetTimeSeconds(); LastImpactR = P->RadiusM; ++Survived; ++ShotDown; UE_LOG(LogAlt, Display, TEXT("Moon of %.0f m shot down"), P->RadiusM); Planets.Remove(P); P->Destroy();
}

void AAltDirector::CollapsePeak(AActor* Mountain)
{
	const FTransform T = Mountain->GetActorTransform(); TArray<AActor*> Peaks; Mountain->GetAttachedActors(Peaks);
	for (AActor* A : Peaks) if (A->ActorHasTag("Peak")) { A->SetActorHiddenInGame(true); A->SetActorEnableCollision(false); Hidden.Add(A); }
	Debris->Shatter(TEXT("SM_Mtn_Spire_Peak"), T, FVector(0, 0, -2), T.GetLocation() / 100 + FVector(0, 0, 160), 9, bThird ? TEXT("MI_Mountain_Spire") : TEXT("MI_Mountain"), 60);
	const FVector At = T.TransformPosition(FVector(0, 0, 23000)) / 100; AltFx::Burst(GetWorld(), TEXT("NS_Impact"), At, FVector::UpVector, 150); Waves.Add({ At, 60, 0.7, 120, false }); LastImpactM = At; LastImpactAt = GetWorld()->GetTimeSeconds(); LastImpactR = 130;
}

// The pressure front spreads at the speed of sound in cold air and pushes the aircraft once as it passes.
void AAltDirector::Shock(float Dt)
{
	for (int32 I = Waves.Num() - 1; I >= 0; --I)
	{
		FWave& W = Waves[I]; W.R += 320 * Dt; const double D = Drone ? FVector::Dist(Drone->State.Pos, W.AtM) : 1e9;
		if (!W.bHit && D < W.R) { W.bHit = true; const double Push = FMath::Min(16.0, W.Strength * 13 * FMath::Pow(W.PlanetR * 1.6 / FMath::Max(D, W.PlanetR), 1.35)); if (Push > 0.4) Drone->Push((Drone->State.Pos - W.AtM).GetSafeNormal() * Push, FVector(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-0.3, 0.4), FMath::FRandRange(-0.3, 0.3)) * Push * 0.13); UE_LOG(LogAlt, Display, TEXT("Shockwave reached the drone at %.0f m, push %.1f m/s"), D, Push); }
		if (W.R > 6000) Waves.RemoveAt(I);
	}
}

void AAltDirector::Tick(float Dt)
{
	Super::Tick(Dt); if (!Drone) return;
	Clock += Dt; Shock(Dt); double Near = 0;
	for (int32 I = Planets.Num() - 1; I >= 0; --I)
	{
		AAltPlanet* P = Planets[I]; if (!P) { Planets.RemoveAt(I); continue; }
		const double D = FVector::Dist(P->GetActorLocation() / 100, Drone->State.Pos); Near = FMath::Max(Near, FMath::Clamp(P->RadiusM * 7 / FMath::Max(D, 1.0), 0.0, 1.0));
		if (P->TimeLeft <= 0) { Planets.RemoveAt(I); Impact(P); }
	}
	const double Since = GetWorld()->GetTimeSeconds() - LastImpactAt, DI = FVector::Dist(LastImpactM, Drone->State.Pos); if (Since < 7) Near = FMath::Max(Near, FMath::Exp(-Since * 0.5) * FMath::Clamp(LastImpactR * 9 / FMath::Max(DI, 1.0), 0.0, 1.0));
	Rumble = FMath::FInterpTo(Rumble, Near, Dt, 3);
	if (!bRandom || Drone->bCrashed) return;
	Difficulty = FMath::Min(1.0, Difficulty + Dt / 420); // reaches full after seven minutes
	if ((NextIn -= Dt) > 0 || Planets.Num() >= (Difficulty > 0.6 ? 3 : 2)) return;
	FVector At, N; AActor* Rock = nullptr; NextIn = 2; if (!PickTarget(At, N, Rock)) return;
	const double R = FMath::Lerp(10.0, 95.0, FMath::Pow(FMath::FRand(), 1.6)) * FMath::Lerp(0.8, 1.55, Difficulty), Danger = AltFair::DangerRadius(R);
	Send(At, N, Rock, FMath::Clamp(R, 10.0, 150.0), AltFair::ApproachTime(FVector::Dist(At, Drone->State.Pos), Danger, FMath::Max(Drone->State.Airspeed, 25.0), Difficulty)); NextIn = FMath::Lerp(20.0, 7.0, Difficulty) * FMath::FRandRange(0.8, 1.25);
}
