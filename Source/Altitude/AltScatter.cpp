#include "AltScatter.h"
#include "AltArms.h"
#include "AltPlanet.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AAltScatter::AAltScatter() { Set = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Set"); RootComponent = Set; Set->SetMobility(EComponentMobility::Static); Set->NumCustomDataFloats = 0; }
void AAltScatter::Fill(UStaticMesh* Mesh, const TArray<FTransform>& At, bool bSolid, bool bPlant)
{
	Set->SetStaticMesh(Mesh); Set->ClearInstances(); Set->AddInstances(At, false, true); Set->SetCollisionProfileName(bSolid ? "BlockAll" : "NoCollision");
	if (!bPlant) return;
	// wind only needs to show close by, and shadows need not be redrawn for every sway
	Set->WorldPositionOffsetDisableDistance = 22000; Set->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Static; Set->bAffectDistanceFieldLighting = false; Set->SetAffectDistanceFieldLighting(false);
}
void AAltScatter::Extra(const TArray<float>& Per, float Seen)
{
	const int32 N = Set->GetInstanceCount(), Each = N ? Per.Num() / N : 0; Set->SetNumCustomDataFloats(Each); if (Each) for (int32 I = 0; I < N; ++I) Set->SetCustomData(I, MakeArrayView(&Per[I * Each], Each), false);
	Set->SetCollisionObjectType(ALT_CLIFF); if (Seen > 0) Set->SetCullDistances(int32(Seen * 80), int32(Seen * 100)); Set->MarkRenderStateDirty();
}
void AAltScatter::BeginPlay()
{
	Super::BeginPlay(); int32 Sway = 220; FParse::Value(FCommandLine::Get(), TEXT("AltSway="), Sway); // metres; further out the swaying cannot be seen
	if (Set->WorldPositionOffsetDisableDistance > 0) { Set->WorldPositionOffsetDisableDistance = Sway * 100; Set->MarkRenderStateDirty(); }
	if (Set->GetStaticMesh() && Set->GetStaticMesh()->GetName().Contains(TEXT("Spruce")) && FParse::Param(FCommandLine::Get(), TEXT("AltNoTrees"))) Set->SetVisibility(false); // to measure what the trees cost
}

void AAltScatter::Fell(const FVector& At, double R, AAltDebris* Debris, AAltArms* Arms)
{
	TArray<int32> Near = Set->GetInstancesOverlappingSphere(At * 100, R * 100, true); if (Near.IsEmpty() || !Debris) return; Near.Sort([](int32 A, int32 B) { return A > B; }); int32 Lit = 0;
	for (const int32 I : Near) { FTransform T; if (!Set->GetInstanceTransform(I, T, true)) continue; const FVector P = T.GetLocation() / 100, D = (P - At).GetSafeNormal2D(); const double K = 1 - FMath::Min(1.0, FVector::Dist2D(P, At) / R); Felled.Add(T); Set->RemoveInstance(I); T.AddToTranslation(FVector(0, 0, 25)); if (UStaticMeshComponent* C = Debris->Add(Set->GetStaticMesh(), T, D * (2 + 9 * K) + FVector(0, 0, 1 + 5 * K), FVector(-D.Y, D.X, 0) * (40 + 70 * K), 30, true)) { C->SetAngularDamping(0.6f); if (Arms && Lit++ < 2) Arms->Ignite(P + FVector(0, 0, 1.2), 0.8, 24, C); } }
}
void AAltScatter::Regrow() { if (Felled.Num()) { Set->AddInstances(Felled, false, true); Felled.Reset(); } }
