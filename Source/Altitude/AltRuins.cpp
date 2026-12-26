#include "AltRuins.h"
#include "AltArms.h"
#include "AltFx.h"
#include "AltPlanet.h"
#include "Altitude.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

AAltRuins::AAltRuins() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); RootComponent->SetMobility(EComponentMobility::Static); Tags.Add("Ruins"); Door = CreateDefaultSubobject<UStaticMeshComponent>("Door"); Door->SetupAttachment(RootComponent); Door->SetMobility(EComponentMobility::Movable); Door->SetCollisionEnabled(ECollisionEnabled::NoCollision); Door->SetCastShadow(false); Door->bAffectDistanceFieldLighting = false; Door->SetVisibility(false); }
void AAltRuins::Daylight(bool bOn) { if (Door->IsVisible() != bOn) Door->SetVisibility(bOn); }

void AAltRuins::AddSet(UStaticMesh* Mesh, const TArray<UMaterialInterface*>& Look, const TArray<FTransform>& At, float Hp, bool bSolid, bool bShadow)
{
	FAltRuinSet S; S.Mesh = Mesh; for (UMaterialInterface* M : Look) S.Look.Add(M); S.At = At; S.Hp = Hp; S.bSolid = bSolid; S.bShadow = bShadow; Sets.Add(S);
}
void AAltRuins::BeginPlay()
{
	Super::BeginPlay(); int32 N = 0; for (const TCHAR* R : { TEXT("SM_Rubble_A"), TEXT("SM_Rubble_B"), TEXT("SM_Rubble_C") }) Rubble.Add(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Fort/%s.%s"), R, R)));
	for (const FAltRuinSet& S : Sets)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(S.Hp > 0 ? EComponentMobility::Movable : EComponentMobility::Static); C->SetupAttachment(RootComponent); C->SetStaticMesh(S.Mesh); C->SetEvaluateWorldPositionOffset(false); C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid; /* nothing here moves by itself, so shadows can be kept from frame to frame */ for (int32 I = 0; I < S.Look.Num(); ++I) if (S.Look[I]) C->SetMaterial(I, S.Look[I]);
		if (S.bSolid) C->SetCollisionProfileName(S.Hp > 0 ? "BlockAllDynamic" : "BlockAll"); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const double Size = S.Mesh ? S.Mesh->GetBounds().SphereRadius : 0; C->SetCastShadow(S.bShadow); C->bAffectDistanceFieldLighting = Size > 150 && S.Hp <= 0; if (Size < 60) { C->SetCullDistances(9000, 11000); } C->RegisterComponent(); C->AddInstances(S.At, false, false); Drawn.Add(C); if (S.Hp > 0) Breakable += S.At.Num(); N += S.At.Num();
	}
	Door->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fort/M_Daylight.M_Daylight"))) Door->SetMaterial(0, M); Door->SetRelativeLocationAndRotation(FVector(-350, 0, 100), FRotator(90, 0, 0)); Door->SetRelativeScale3D(FVector(22, 20, 1));
	Rebuild(); UE_LOG(LogAlt, Display, TEXT("Ruins: %d things in %d sets, %d can break"), N, Sets.Num(), Breakable);
}
void AAltRuins::Rebuild()
{
	const bool bAgain = Broken > 0; Broken = 0; Left.SetNum(Sets.Num());
	for (int32 K = 0; K < Drawn.Num(); ++K) if (Sets[K].Hp > 0) { Left[K].Init(Sets[K].Hp, Sets[K].At.Num()); if (bAgain) { Drawn[K]->ClearInstances(); Drawn[K]->AddInstances(Sets[K].At, false, false); } }
}
double AAltRuins::Deep(const FVector& AtM) const { if (!Rooms.IsValid) return -1; const FVector P = GetActorTransform().InverseTransformPosition(AtM * 100); return Rooms.IsInside(P) ? (P.X - Rooms.Min.X) / 100 : -1; }
bool AAltRuins::Within(const FVector& AtM) const { return Rooms.IsValid && Rooms.IsInside(GetActorTransform().InverseTransformPosition(AtM * 100)); }

void AAltRuins::Break(int32 S, int32 I, const FVector& Vel)
{
	if (Left[S][I] <= -1e5f) return; Left[S][I] = -1e6f; ++Broken; const FAltRuinSet& Set = Sets[S]; const FTransform T = Set.At[I] * GetActorTransform(); Drawn[S]->UpdateInstanceTransform(I, FTransform(FQuat::Identity, FVector(0, 0, -900000), FVector(0.01)), false, true, true); if (!Debris) return;
	const FBoxSphereBounds B = Set.Mesh->GetBounds(); const FVector Mid = T.TransformPosition(B.Origin) / 100, H = B.BoxExtent * T.GetScale3D() / 100; const double Big = H.GetMax();
	if (Big < 0.3 && (Broken & 1)) return; // half of the smallest bits simply go: nobody counts them, and each would cost physics time
	// a long column falling in one piece would be felt against dozens of detailed rocks at once, and froze the game: anything large goes to chunks
	if (Big < 1.1) if (UStaticMeshComponent* C = Debris->Add(Set.Mesh, T, Vel, FMath::VRand() * FMath::FRandRange(20.0, 140.0) / FMath::Max(1.0, Big), Big > 1 ? 40 : Big < 0.4 ? 9 : 20, Big > 0.4)) for (int32 K = 0; K < Set.Look.Num(); ++K) if (Set.Look[K]) C->SetMaterial(K, Set.Look[K]);
	if (Big >= 1.1 && Rubble.Num()) for (int32 K = 0; K < FMath::Clamp(int32(Big * 2.6), 4, 13); ++K) Debris->Add(Rubble[K % Rubble.Num()], FTransform(FMath::VRand().Rotation(), (Mid + T.GetRotation().RotateVector(FVector(FMath::FRandRange(-H.X, H.X), FMath::FRandRange(-H.Y, H.Y), FMath::FRandRange(-H.Z, H.Z)))) * 100, FVector(FMath::FRandRange(0.45, FMath::Clamp(Big * 0.5, 0.8, 1.7)))), Vel + FMath::VRand() * 3, FMath::VRand() * 160, 26, true);
	if (Big > 0.3) AltFx::Burst(GetWorld(), TEXT("NS_Hit"), Mid, FVector::UpVector, FMath::Clamp(Big * 0.8, 0.4, 2.0));
}
bool AAltRuins::Hit(const UPrimitiveComponent* C, int32 Item, double Damage, const FVector& AtM, const FVector& Dir)
{
	const int32 S = Drawn.IndexOfByPredicate([C](const auto& D) { return D == C; }); if (S < 0 || Sets[S].Hp <= 0 || !Left[S].IsValidIndex(Item)) return false; if ((Left[S][Item] -= Damage) <= 0) Break(S, Item, Dir * 3.5 + FMath::VRand()); return true;
}
int32 AAltRuins::Blast(const FVector& At, double R)
{
	int32 N = 0; const FVector P = GetActorTransform().InverseTransformPosition(At * 100); for (int32 S = 0; S < Sets.Num(); ++S) if (Sets[S].Hp > 0) for (int32 I = 0; I < Left[S].Num() && N < 34; ++I)
	{
		if (Left[S][I] <= 0) continue; const FTransform& T = Sets[S].At[I]; const FVector L = T.InverseTransformPosition(P), Near = Sets[S].Mesh->GetBoundingBox().GetClosestPointTo(L), To = T.TransformPosition(Near); const double D = FVector::Dist(To, P) / 100; if (D > R) continue;
		const double Hard = 1 - D / R; if ((Left[S][I] -= 420 * Hard) > 0) continue; const FVector Away = GetActorRotation().RotateVector(T.TransformPosition(Sets[S].Mesh->GetBounds().Origin) - P).GetSafeNormal(); const double Mass = FMath::Clamp(Sets[S].Hp / 60, 0.8, 5.0); Break(S, I, (Away + FVector(0, 0, 0.3)) * 15 * Hard / FMath::Sqrt(Mass)); ++N;
	}
	return N;
}
float AAltRuins::Tough(const UPrimitiveComponent* C) const { const int32 S = Drawn.IndexOfByPredicate([C](const auto& D) { return D == C; }); return S < 0 ? 0 : Sets[S].Hp; }

// A search over a 1.2 m grid. Each cell is felt with a ball the first time it is looked at; then the corners are cut wherever a straight sweep is free.
TArray<FVector> AAltRuins::Path(const FVector& From, const FVector& To, const AActor* Skip, double Rad) const
{
	constexpr double G = 1.2; const FTransform X = GetActorTransform(); const FVector A = X.InverseTransformPosition(From * 100) / 100, B = X.InverseTransformPosition(To * 100) / 100; FCollisionQueryParams Q(TEXT("Path"), true, Skip); const FCollisionShape Ball = FCollisionShape::MakeSphere(Rad * 100);
	auto At = [&](const FIntVector& C) { return A + FVector(C) * G; }; auto World = [&](const FVector& L) { return X.TransformPosition(L * 100); }; TMap<FIntVector, bool> Free; auto Open = [&](const FIntVector& C) { if (const bool* F = Free.Find(C)) return *F; return Free.Add(C, !GetWorld()->OverlapBlockingTestByChannel(World(At(C)), FQuat::Identity, ECC_WorldDynamic, Ball, Q)); };
	struct FNode { double F; FIntVector C; bool operator<(const FNode& O) const { return F < O.F; } }; TArray<FNode> Heap; TMap<FIntVector, double> Cost; TMap<FIntVector, FIntVector> Came; const FIntVector S(0, 0, 0); Cost.Add(S, 0); Heap.HeapPush({ FVector::Dist(A, B), S }); FIntVector End = S; double Best = FVector::Dist(A, B); const FBox Zone(A.ComponentMin(B) - FVector(16, 16, 10), A.ComponentMax(B) + FVector(16, 16, 12)); int32 Seen = 0;
	while (Heap.Num() && Seen++ < 30000)
	{
		FNode N; Heap.HeapPop(N, EAllowShrinking::No); const FVector P = At(N.C); const double D = FVector::Dist(P, B), Here = Cost[N.C]; if (N.F > Here + D * 1.001 + 1e-3) continue; if (D < Best) { Best = D; End = N.C; } if (D < G) break;
		for (int32 I = 0; I < 27; ++I) { const FIntVector M = N.C + FIntVector(I % 3 - 1, I / 3 % 3 - 1, I / 9 - 1); if (M == N.C || !Zone.IsInside(At(M)) || !Open(M)) continue; const double C = Here + FVector::Dist(P, At(M)); if (const double* Old = Cost.Find(M)) if (*Old <= C) continue; Cost.Add(M, C); Came.Add(M, N.C); Heap.HeapPush({ C + FVector::Dist(At(M), B), M }); }
	}
	if (Best > 4) return {}; TArray<FVector> Way; for (FIntVector C = End; C != S; C = Came[C]) Way.Insert(World(At(C)) / 100, 0);
	TArray<FVector> Short; FVector P = From; for (int32 I = 0; I < Way.Num();) { int32 J = Way.Num() - 1; for (; J > I; --J) { FHitResult H; if (!GetWorld()->SweepSingleByChannel(H, P * 100, Way[J] * 100, FQuat::Identity, ECC_WorldDynamic, Ball, Q)) break; } P = Way[J]; Short.Add(P); I = J + 1; } return Short;
}
