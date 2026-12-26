#include "AltFort.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "AltArms.h"
#include "AltFx.h"
#include "AltPlanet.h"
#include "Altitude.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

void FAltStack::Join(double Gap)
{
	TMap<FIntVector, TArray<int32>> Grid; const double Cell = 2.5; auto Key = [Cell](const FVector& P) { return FIntVector(FMath::FloorToInt(P.X / Cell), FMath::FloorToInt(P.Y / Cell), FMath::FloorToInt(P.Z / Cell)); };
	for (int32 I = 0; I < Parts.Num(); ++I) { Parts[I].Near.Reset(); const FIntVector A = Key(Parts[I].At - Parts[I].Half - Gap), B = Key(Parts[I].At + Parts[I].Half + Gap); for (int32 X = A.X; X <= B.X; ++X) for (int32 Y = A.Y; Y <= B.Y; ++Y) for (int32 Z = A.Z; Z <= B.Z; ++Z) Grid.FindOrAdd(FIntVector(X, Y, Z)).Add(I); }
	for (const auto& [K, L] : Grid) for (int32 A = 0; A < L.Num(); ++A) for (int32 B = A + 1; B < L.Num(); ++B)
	{
		FPart &P = Parts[L[A]], &Q = Parts[L[B]]; const FVector D = (P.At - Q.At).GetAbs() - P.Half - Q.Half; if (D.X > Gap || D.Y > Gap || D.Z > Gap) continue;
		if (FMath::Max(D.X, D.Y) > -0.02 && D.Z > -0.02) continue; // corners that only meet along an edge hold nothing
		P.Near.AddUnique(L[B]); Q.Near.AddUnique(L[A]);
	}
}
TArray<int32> FAltStack::Loose(double Limit) const
{
	TArray<double> Cost; Cost.Init(1e9, Parts.Num()); TArray<int32> Queue; for (int32 I = 0; I < Parts.Num(); ++I) if (Parts[I].bThere && Parts[I].bGround) { Cost[I] = 0; Queue.Add(I); }
	for (int32 H = 0; H < Queue.Num(); ++H)
	{
		const int32 I = Queue[H]; const FPart& P = Parts[I];
		for (const int32 J : P.Near)
		{
			const FPart& N = Parts[J]; if (!N.bThere) continue; const double Over = N.At.Z - N.Half.Z - P.At.Z, Under = P.At.Z - P.Half.Z - N.At.Z; const double C = Cost[I] * (Over > 0 ? 0.92 : 1) + (Over > 0 ? 0 : Under > 0 ? 2.2 : 1);
			if (C < Cost[J] - 1e-6 && C <= Limit) { Cost[J] = C; Queue.Add(J); }
		}
	}
	TArray<int32> Out; for (int32 I = 0; I < Parts.Num(); ++I) if (Parts[I].bThere && Cost[I] > Limit) Out.Add(I); return Out;
}

struct FAltPartInfo { const TCHAR* Mesh; FVector Half; double Hp; };
static const FAltPartInfo& Info(EAltPart K)
{
	static const FAltPartInfo I[] = { { TEXT("SM_Block_A"), FVector(.55, .40, .275), 90 }, { TEXT("SM_Block_B"), FVector(.40, .40, .275), 75 }, { TEXT("SM_Block_C"), FVector(.70, .40, .275), 110 }, { TEXT("SM_Block_D"), FVector(.275, .40, .275), 55 },
		{ TEXT("SM_Beam"), FVector(2, .13, .15), 60 }, { TEXT("SM_Crate"), FVector(.55, .55, .55), 40 }, { TEXT("SM_Drum"), FVector(.30, .30, .44), 45 }, { TEXT("SM_Core"), FVector(.78, .78, 1.15), 420 }, { TEXT("SM_Brazier"), FVector(.45, .45, .55), 60 } };
	return I[int32(K)];
}
static UStaticMesh* FortMesh(const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Fort/%s.%s"), N, N)); }

AAltFort::AAltFort()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); RootComponent->SetMobility(EComponentMobility::Movable);
	for (int32 K = 0; K < int32(EAltPart::Count); ++K) { UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Set%d"), K)); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetCollisionProfileName("BlockAllDynamic"); C->bAffectDistanceFieldLighting = false; C->SetEvaluateWorldPositionOffset(false); C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid; Sets.Add(C); }
	for (int32 I = 0; I < 4; ++I) for (const bool bCloth : { false, true })
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("%s%d"), bCloth ? TEXT("Flag") : TEXT("Pole"), I)); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->bAffectDistanceFieldLighting = false; (bCloth ? Flags : Poles).Add(C);
	}
	Tags.Add("Fort");
}
void AAltFort::BeginPlay()
{
	Super::BeginPlay(); for (int32 K = 0; K < Sets.Num(); ++K) { UStaticMesh* M = FortMesh(Info(EAltPart(K)).Mesh); if (!M) UE_LOG(LogAlt, Error, TEXT("Missing fort part %s"), Info(EAltPart(K)).Mesh); Sets[K]->SetStaticMesh(M); }
	for (const TCHAR* N : { TEXT("SM_Rubble_A"), TEXT("SM_Rubble_B"), TEXT("SM_Rubble_C"), TEXT("SM_Plank"), TEXT("SM_Drum_Burst") }) Extra.Add(FortMesh(N));
	for (int32 I = 0; I < Flags.Num(); ++I) { Poles[I]->SetStaticMesh(FortMesh(TEXT("SM_FlagPole"))); Flags[I]->SetStaticMesh(FortMesh(TEXT("SM_Flag"))); if (UMaterialInstanceDynamic* M = Flags[I]->CreateDynamicMaterialInstance(0)) { M->SetScalarParameterValue("Seed", I * 2.1f); Cloth.Add(M); } }
	Rebuild();
}

double AAltFort::Ground(double X, double Y)
{
	const FIntPoint K(FMath::RoundToInt(X * 2), FMath::RoundToInt(Y * 2)); if (const float* G = GroundAt.Find(K)) return *G;
	if (Plan == 1) // indoors: the first floor under a point, not the roof above it
	{
		FHitResult H; FCollisionQueryParams Qi(TEXT("Floor"), true, this); const FVector P = GetActorTransform().TransformPosition(FVector(K.X * 50, K.Y * 50, 0)); const bool bOk = GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, Above * 100), P + FVector(0, 0, Above * 100 - 1400), FCollisionObjectQueryParams(ECC_WorldStatic), Qi);
		return GroundAt.Add(K, bOk ? (H.ImpactPoint.Z - GetActorLocation().Z) / 100 : -99);
	}
	const FVector W = GetActorTransform().TransformPosition(FVector(K.X * 50, K.Y * 50, 0)); TArray<FHitResult> Hits; FCollisionQueryParams Q(TEXT("Fort"), true, this); GetWorld()->LineTraceMultiByObjectType(Hits, W + FVector(0, 0, 4000), W - FVector(0, 0, 4000), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
	float Z = -99; for (const FHitResult& H : Hits) if (H.GetActor() && H.GetActor()->ActorHasTag("Mountain")) { Z = (H.ImpactPoint.Z - GetActorLocation().Z) / 100; break; }
	return GroundAt.Add(K, Z);
}
void AAltFort::Put(EAltPart K, const FVector& At, double Yaw, const FVector& Scale, bool bGround, double Pitch)
{
	const FVector H = Info(K).Half * Scale; const FTransform L(FRotator(Pitch, Yaw, 0), At * 100, Scale); const double C = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Yaw))), S = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Yaw)));
	FBit B; B.Kind = K; B.T = L * GetActorTransform(); B.Hp = Info(K).Hp * FMath::Min(1.5, Scale.X) * Rng.FRandRange(0.8f, 1.25f); B.Inst = Of[int32(K)].Num(); Of[int32(K)].Add(Bits.Num()); Bits.Add(B);
	FAltStack::FPart P; P.At = At; P.Half = FVector(H.X * C + H.Y * S, H.X * S + H.Y * C, H.Z); P.bGround = bGround; Stack.Parts.Add(P);
}
// Courses of stone from A to B. Upright joints are staggered, openings get a timber lintel, and the top is worn away by "Ruin".
void AAltFort::Wall(const FVector2D& A, const FVector2D& B, double Height, const TArray<FHole>& Holes, double Ruin, bool bTeeth)
{
	const FVector2D D = (B - A).GetSafeNormal(); const double Len = FVector2D::Distance(A, B), Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), C = 0.55, Seed = Rng.FRandRange(0.f, 90.f); double Lo = 1e9, Hi = -1e9; for (double S = 0; S <= Len; S += 0.5) { const double G = Ground(A.X + D.X * S, A.Y + D.Y * S); if (G > -50) { Lo = FMath::Min(Lo, G); Hi = FMath::Max(Hi, G); } } if (Lo > 1e8) return;
	const int32 First = FMath::FloorToInt((Lo - 0.35) / C), Last = FMath::CeilToInt((FMath::Max(Lo, FMath::Min(Hi, Lo + 2.5)) + Height) / C); const double Floor = FMath::Max(Lo, FMath::Min(Hi, Lo + 2.5));
	for (int32 K = First; K < Last; ++K)
	{
		const double Z = (K + 0.5) * C; double S = (K & 1) ? -0.55 : 0; bool bTop = K == Last - 1;
		while (S < Len - 0.02)
		{
			const int32 Pick = Rng.RandRange(0, 9); EAltPart P = Pick < 5 ? EAltPart::BlockA : Pick < 8 ? EAltPart::BlockC : EAltPart::BlockB; double W = Info(P).Half.X * 2, E = S + W; const double From = FMath::Max(S, 0.0); if (Len - E < 0.4) E = Len;
			// cut the block at the edge of an opening
			double S0 = From; const FHole* In = nullptr; for (const FHole& H : Holes) if (Z - Floor > H.Bottom && Z - Floor < H.Top) { const double L = H.At - H.Half, R = H.At + H.Half; if (S0 >= L - 0.05 && S0 < R - 0.05) { In = &H; S0 = R; } else if (S0 < L && E > L) E = L; }
			if (In) { S = S0; continue; } W = E - S0; if (W < 0.16) { S = E; continue; } if (W < 0.68) P = EAltPart::BlockD;
			const double Mid = (S0 + E) / 2; const FVector2D XY = A + D * Mid; const double G = Ground(XY.X, XY.Y); S = E; if (Z + C / 2 < G - 0.30) continue;
			const double Top = (Z - Floor) / Height, Worn = Ruin * (0.35 + 0.65 * FMath::Abs(FMath::PerlinNoise1D(Mid * 0.13 + Seed)) * 2.2); if (Top > 1 - Worn && !(Z < G + 0.6)) continue; if (bTeeth && bTop && FMath::Fmod(Mid, 2.2) < 1.0) continue;
			Put(P, FVector(XY.X, XY.Y, Z), Yaw + (Rng.FRand() < 0.5f ? 180 : 0) + Rng.FRandRange(-0.7f, 0.7f), FVector(W / (Info(P).Half.X * 2) * 0.995, 1 + Rng.FRandRange(-0.03f, 0.03f), 1), Z - C / 2 < G + 0.12);
		}
	}
	for (const FHole& H : Holes) if (H.Half > 0.7 && H.Top < Height) { const double Z = (FMath::CeilToInt((Floor + H.Top) / C - 0.5)) * C + 0.13; for (int32 I = -1; I <= 1; ++I) { const FVector2D XY = A + D * H.At + FVector2D(-D.Y, D.X) * I * 0.27; Put(EAltPart::Beam, FVector(XY.X, XY.Y, Z - 0.28), Yaw, FVector((H.Half * 2 + 0.9) / 4, 1, 0.95)); } }
}
void AAltFort::Column(double X, double Y, double H) { const double G = Ground(X, Y); if (G < -50) return; for (int32 K = 0; K * 0.55 < H; ++K) { const double Z = G - 0.1 + (K + 0.5) * 0.55; Put(EAltPart::BlockB, FVector(X, Y, Z), (K & 1) * 90 + Rng.FRandRange(-2.f, 2.f), FVector(1, 1, 1), K == 0); } }

// The plan, in metres. The gate looks along +X. Court in front, keep behind, a tower on each corner.
void AAltFort::Layout()
{
	if (Plan == 1) { LayoutRuins(); return; }
	using V = FVector2D; const double X0 = -17, X1 = 17, Y0 = -14, Y1 = 14, T = 0.8;
	Wall(V(X1, Y0 + 5), V(X1, Y1 - 5), 4.4, { { 9, 2.3, -9, 3.9 } }, 0.12, true); Wall(V(X0, Y0 + 5), V(X0, Y1 - 5), 4.4, { { 9, .45, 1.6, 2.8 } }, 0.25, true);
	Wall(V(X0 + 5, Y0), V(X1 - 5, Y0), 4.4, { { 7, .45, 1.6, 2.8 }, { 16, .45, 1.6, 2.8 } }, 0.45, true); Wall(V(X0 + 5, Y1), V(X1 - 5, Y1), 4.4, { { 6, .45, 1.6, 2.8 }, { 14, .45, 1.6, 2.8 } }, 0.20, true);
	// towers: 5 m square, open toward the court
	for (const double Sx : { -1.0, 1.0 }) for (const double Sy : { -1.0, 1.0 })
	{
		const double Ax = Sx < 0 ? X0 : X1 - 5, Ay = Sy < 0 ? Y0 : Y1 - 5, Bx = Ax + 5, By = Ay + 5, Ru = Sx > 0 && Sy < 0 ? 0.42 : 0.10, H = 7.7; const FHole Slit{ 2.5, .4, 4.4, 5.6 }, Door{ 2.5, 1.35, -9, 2.9 };
		Wall(V(Ax, Ay), V(Bx, Ay), H, Sy < 0 ? TArray<FHole>{ Slit } : TArray<FHole>{ Door, Slit }, Ru, true); Wall(V(Ax, By), V(Bx, By), H, Sy > 0 ? TArray<FHole>{ Slit } : TArray<FHole>{ Door, Slit }, Ru, true);
		Wall(V(Ax, Ay + T), V(Ax, By - T), H, { { 1.7, .4, 4.4, 5.6 } }, Ru, true); Wall(V(Bx, Ay + T), V(Bx, By - T), H, { { 1.7, .4, 4.4, 5.6 } }, Ru, true);
	}
	// the keep, 11 m square, with a wide door toward the court and a timber roof on pillars
	const double Kx = -12, Ky = -5.5, Ks = 11, Kh = 6.05; Wall(V(Kx + Ks, Ky), V(Kx + Ks, Ky + Ks), Kh, { { 5.5, 1.9, -9, 3.9 }, { 1.8, .4, 2.2, 3.6 }, { 9.2, .4, 2.2, 3.6 } }, 0.06, false); Wall(V(Kx, Ky), V(Kx, Ky + Ks), Kh, { { 3, .4, 2.2, 3.6 }, { 8, .4, 2.2, 3.6 } }, 0.10, false);
	Wall(V(Kx + T, Ky), V(Kx + Ks - T, Ky), Kh, { { 3, .4, 2.2, 3.6 }, { 6.4, .4, 2.2, 3.6 } }, 0.16, false); Wall(V(Kx + T, Ky + Ks), V(Kx + Ks - T, Ky + Ks), Kh, { { 3, .4, 2.2, 3.6 }, { 6.4, .4, 2.2, 3.6 } }, 0.04, false);
	for (const double X : { Kx + 3.6, Kx + 7.4 }) for (const double Y : { Ky + 3.6, Ky + 7.4 }) Column(X, Y, 5.0);
	auto Rest = [&](double X, double Y) { double Z = -99; for (const FAltStack::FPart& P : Stack.Parts) if (FMath::Abs(P.At.X - X) < P.Half.X && FMath::Abs(P.At.Y - Y) < P.Half.Y) Z = FMath::Max(Z, P.At.Z + P.Half.Z); return Z; };
	for (const double X : { Kx + 3.6, Kx + 7.4 }) { const double Z = FMath::Max(Rest(X, Ky + 3.6), Rest(X, Ky + 7.4)) + 0.14; for (int32 I = 0; I < 3; ++I) Put(EAltPart::Beam, FVector(X, Ky + 1.85 + I * 3.65, Z), 90, FVector(0.95, 1, 1)); }
	{ const double Z = Rest(Kx + 3.6, Ky + 3.6) + 0.14; for (int32 K = 0; K < 11; ++K) for (int32 I = 0; I < 3; ++I) if (Rng.FRand() > 0.16f) Put(EAltPart::Beam, FVector(Kx + 1.85 + I * 3.65, Ky + 0.75 + K * 0.95, Z), Rng.FRandRange(-1.5f, 1.5f), FVector(0.95, 0.8, 0.8)); }
	// the four power cores: keep, both back towers, and one in the court behind crates
	const FVector2D Core[] = { V(Kx + 5.5, Ky + 5.5), V(X0 + 2.5, Y0 + 2.5), V(X0 + 2.5, Y1 - 2.5), V(9.0, 9.2) }; for (const V& P : Core) Put(EAltPart::Core, FVector(P.X, P.Y, Ground(P.X, P.Y) + 1.05), Rng.FRandRange(0.f, 360.f), FVector(1), true); CoresAtStart = 4;
	auto Stand = [&](EAltPart K, double X, double Y, int32 Up = 1) { const double G = Ground(X, Y), H = Info(K).Half.Z; if (G < -50) return; for (int32 I = 0; I < Up; ++I) Put(K, FVector(X + (I ? Rng.FRandRange(-.08f, .08f) : 0), Y + (I ? Rng.FRandRange(-.08f, .08f) : 0), G - 0.04 + H + I * H * 2.02), Rng.FRandRange(-14.f, 14.f), FVector(1), I == 0); };
	for (const V& P : { V(6.6, 10.6), V(7.8, 11.4), V(6.4, 9.3), V(10.9, 10.8), V(3.0, -10.6), V(4.2, -11.2), V(5.4, -10.7), V(-3.0, 10.8) }) Stand(EAltPart::Crate, P.X, P.Y, Rng.RandRange(1, 2));
	for (const V& P : { V(7.4, 7.6), V(8.1, 7.3), V(7.8, 8.2), V(1.6, -11.6), V(1.0, -11.0), V(1.7, -10.8), V(13.8, -6.8), V(14.4, -6.2), V(Kx + 2.0, Ky + 8.9), V(Kx + 2.7, Ky + 9.2), V(Kx + 9.0, Ky + 2.0), V(X0 + 1.4, Y0 + 3.8), V(X0 + 3.8, Y1 - 1.5), V(12.0, 12.2) }) Stand(EAltPart::Drum, P.X, P.Y);
	for (const V& P : { V(X1 + 2.2, -4.2), V(X1 + 2.2, 4.2), V(Kx + Ks + 1.7, -3.4), V(Kx + Ks + 1.7, 3.4), V(Kx + 8.9, Ky + 8.6), V(6.5, -7.0) }) Stand(EAltPart::Brazier, P.X, P.Y);
}

// Four power cores, fuel and stores set down in the ruins. Places are in the sample level's own metres; the door is at (22, 5, 30) and the rooms lie along +X.
void AAltFort::LayoutRuins()
{
	auto Set = [&](EAltPart K, double X, double Y, double Z, int32 Up = 1) { Above = Z + 2.2 - 30; const FVector2D L(22 - X, 5 - Y); const double G = Ground(L.X, L.Y), H = Info(K).Half.Z; if (G < -50) { if (Tries) UE_LOG(LogAlt, Warning, TEXT("No floor for a target at %.0f %.0f"), X, Y); return; } for (int32 I = 0; I < Up; ++I) Put(K, FVector(L.X + (I ? Rng.FRandRange(-.08f, .08f) : 0), L.Y + (I ? Rng.FRandRange(-.08f, .08f) : 0), G - 0.05 + H + I * H * 2.02), Rng.FRandRange(0.f, 360.f), FVector(1), I == 0); };
	struct FAt { double X, Y, Z; }; CoresAtStart = 4; for (const FAt& P : { FAt{ 47.5, -4.5, 27 }, FAt{ 61, -9, 28 }, FAt{ 70, 1.5, 28 }, FAt{ 84, -8, 28 } }) Set(EAltPart::Core, P.X, P.Y, P.Z);
	for (const FAt& P : { FAt{ 45.5, -6, 27 }, FAt{ 49, -2.6, 27 }, FAt{ 58.6, -8, 28 }, FAt{ 63, -10.6, 28 }, FAt{ 68, 2.6, 28 }, FAt{ 82, -9.4, 28 }, FAt{ 83.6, -5.8, 28 } }) Set(EAltPart::Drum, P.X, P.Y, P.Z);
	for (const FAt& P : { FAt{ 44, -4, 27 }, FAt{ 60, -11.5, 28 }, FAt{ 72.4, 0, 28 }, FAt{ 86, -9.6, 28 } }) Set(EAltPart::Crate, P.X, P.Y, P.Z, Rng.RandRange(1, 2));
	for (const FAt& P : { FAt{ 27, 2.2, 27 }, FAt{ 37, 0, 27 }, FAt{ 52, -8, 28 }, FAt{ 66, -4, 28 }, FAt{ 78, -10, 28 } }) Set(EAltPart::Brazier, P.X, P.Y, P.Z);
}
void AAltFort::Rebuild()
{
	Bits.Reset(); Stack.Parts.Reset(); Of.Reset(); Of.SetNum(int32(EAltPart::Count)); GroundAt.Reset(); Rng.Initialize(41); Fallen = Broken = 0; bCheck = false; Layout(); Stack.Join();
	// anything the plan itself leaves in the air is dropped before the player sees it
	int32 Cut = 0; for (int32 Pass = 0; Pass < 4; ++Pass) for (const int32 I : Stack.Loose()) { Stack.Parts[I].bThere = false; ++Cut; }
	for (int32 K = 0; K < Sets.Num(); ++K) { TArray<FTransform> T; for (const int32 I : Of[K]) { FTransform X = Bits[I].T; if (!Stack.Parts[I].bThere) { X.SetLocation(FVector(0, 0, -900000)); X.SetScale3D(FVector(0.01)); } T.Add(X); } Sets[K]->ClearInstances(); if (T.Num()) Sets[K]->AddInstances(T, false, true); }
	UE_LOG(LogAlt, Display, TEXT("Fort built from %d parts, %d left out as unsupported, %d cores"), Bits.Num() - Cut, Cut, Cores().Num());
	// a flag on each tower that still has a high wall; it stands on one block and comes down with it
	Flown.Reset(); for (int32 I = 0; I < Flags.Num(); ++I) { Poles[I]->SetVisibility(false); Flags[I]->SetVisibility(false); } if (Plan == 0) for (const FVector2D& T : { FVector2D(12.4, -13.6), FVector2D(12.4, 13.6), FVector2D(-12.4, -13.6), FVector2D(-12.4, 13.6) })
	{
		int32 Best = -1; double Score = -1e9; for (int32 I = 0; I < Bits.Num(); ++I) if (Stack.Parts[I].bThere && Bits[I].Kind <= EAltPart::BlockD) { const double D = FVector2D::Distance(FVector2D(Stack.Parts[I].At), T), S = Stack.Parts[I].At.Z - D * 1.5; if (D < 2.6 && S > Score) { Score = S; Best = I; } }
		const int32 N = Flown.Num(); Flown.Add({ Best }); const bool bUp = Best >= 0; Poles[N]->SetVisibility(bUp); Flags[N]->SetVisibility(bUp); if (!bUp) continue; const FVector Foot = Stack.Parts[Best].At + FVector(0, 0, Info(Bits[Best].Kind).Half.Z - 0.10); Poles[N]->SetRelativeLocation(Foot * 100); Flags[N]->SetRelativeLocation((Foot + FVector(0, 0, 3.95)) * 100);
	}
	if (Arms) for (const int32 I : Of[int32(EAltPart::Brazier)]) if (Stack.Parts[I].bThere) Arms->Ignite(Bits[I].T.GetLocation() / 100 + FVector(0, 0, 0.30), 0.42, 1e6f);
}
void AAltFort::Wind(const FVector& Ms)
{
	const double S = Ms.Size2D(); for (int32 I = 0; I < Flags.Num(); ++I) { if (!Flags[I]->IsVisible()) continue; if (S > 0.3) Flags[I]->SetWorldRotation(FMath::RInterpTo(Flags[I]->GetComponentRotation(), FRotator(0, FVector(Ms.X, Ms.Y, 0).Rotation().Yaw, 0), GetWorld()->GetDeltaSeconds(), 1.2f)); if (Cloth.IsValidIndex(I)) Cloth[I]->SetScalarParameterValue("Wind", FMath::Clamp(S / 7, 0.15, 1.6)); }
}
int32 AAltFort::Standing() const { int32 N = 0; for (const auto& P : Stack.Parts) N += P.bThere; return N; }
TArray<FVector> AAltFort::Cores() const { TArray<FVector> Out; if (Of.Num()) for (const int32 I : Of[int32(EAltPart::Core)]) if (Stack.Parts[I].bThere) Out.Add(Bits[I].T.GetLocation() / 100); return Out; }
bool AAltFort::Timber(const UPrimitiveComponent* C) const { return C == Sets[int32(EAltPart::Beam)] || C == Sets[int32(EAltPart::Crate)]; }

// Take a part out of the standing fort and hand it to the physics engine.
void AAltFort::Release(int32 I, const FVector& Vel)
{
	FAltStack::FPart& P = Stack.Parts[I]; if (!P.bThere) return; P.bThere = false; bCheck = true; FBit& B = Bits[I]; const int32 K = int32(B.Kind); Sets[K]->UpdateInstanceTransform(B.Inst, FTransform(FQuat::Identity, FVector(0, 0, -900000), FVector(0.01)), true, true, true);
	if (!Debris) return; const bool bDead = B.Kind == EAltPart::Core; if (UStaticMeshComponent* C = Debris->Add(Sets[K]->GetStaticMesh(), B.T, Vel, FMath::VRand() * FMath::FRandRange(10.0, 50.0) * (1 + Vel.Size() * 0.4), FMath::FRandRange(26.f, 40.f), true)) { C->SetAngularDamping(0.5f); if (bDead) if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fort/MI_CoreDead.MI_CoreDead"))) C->SetMaterial(0, M); }
	++Fallen;
}
// Break a part where it stands: stone into rubble, crates into planks, drums torn open.
void AAltFort::Shatter(int32 I, const FVector& Vel)
{
	FAltStack::FPart& P = Stack.Parts[I]; if (!P.bThere) return; FBit& B = Bits[I]; const FVector At = B.T.GetLocation(); const FQuat Q = B.T.GetRotation();
	if (B.Kind == EAltPart::Beam || B.Kind == EAltPart::Core) { Release(I, Vel); return; }
	P.bThere = false; bCheck = true; ++Broken; Sets[int32(B.Kind)]->UpdateInstanceTransform(B.Inst, FTransform(FQuat::Identity, FVector(0, 0, -900000), FVector(0.01)), true, true, true); if (!Debris || Extra.Num() < 5) return;
	auto Bit = [&](UStaticMesh* M, const FVector& Off, const FQuat& R, double S, float Life) { return Debris->Add(M, FTransform(R, At + Q.RotateVector(Off * 100), FVector(S)), Vel + (Q.RotateVector(Off).GetSafeNormal() * 1.6 + FMath::VRand() * 1.2) * (1 + Vel.Size() * 0.12), FMath::VRand() * FMath::FRandRange(60.0, 420.0), Life, true); };
	if (B.Kind == EAltPart::Crate) for (int32 K = 0; K < 8; ++K) Bit(Extra[3], FVector(0, FMath::FRandRange(-.4, .4), FMath::FRandRange(-.4, .5)), Q * FRotator(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(0.f, 180.f), 0).Quaternion(), FMath::FRandRange(0.65, 1.0), 22);
	else if (B.Kind == EAltPart::Drum) Bit(Extra[4], FVector::ZeroVector, Q, 1, 26);
	else if (B.Kind == EAltPart::Brazier) Bit(Sets[int32(B.Kind)]->GetStaticMesh(), FVector::ZeroVector, Q, 1, 26);
	else { const double W = P.Half.GetMax(); for (int32 K = 0; K < 3; ++K) Bit(Extra[K], FVector((K - 1) * W * 0.62, FMath::FRandRange(-.12, .12), FMath::FRandRange(-.1, .1)), FMath::VRand().ToOrientationQuat(), FMath::FRandRange(0.75, 1.15), 20); }
}
// Fuel and power cores go up by themselves once they are broken open.
void AAltFort::Blow(int32 I)
{
	if (!Stack.Parts[I].bThere) return; const EAltPart K = Bits[I].Kind; const FVector At = Bits[I].T.GetLocation() / 100; Shatter(I, FVector(FMath::FRandRange(-3., 3.), FMath::FRandRange(-3., 3.), K == EAltPart::Core ? 5 : 11));
	if (Arms) Arms->Blast(At, FVector::UpVector, K == EAltPart::Core ? 8.5 : 4.6, nullptr); if (K == EAltPart::Core) UE_LOG(LogAlt, Display, TEXT("Core destroyed, %d left"), Cores().Num());
}

bool AAltFort::Hit(const UPrimitiveComponent* C, int32 Item, double Damage, const FVector& At, const FVector& Dir)
{
	int32 K = INDEX_NONE; for (int32 I = 0; I < Sets.Num(); ++I) if (Sets[I] == C) K = I; if (K == INDEX_NONE || !Of[K].IsValidIndex(Item)) return false;
	const int32 I = Of[K][Item]; FBit& B = Bits[I]; if (!Stack.Parts[I].bThere) return true; if ((B.Hp -= Damage) > 0) return true;
	if (B.Kind == EAltPart::Drum || B.Kind == EAltPart::Core) { if (B.Fuse < 0) { B.Fuse = GetWorld()->GetTimeSeconds() + (B.Kind == EAltPart::Drum ? 0.12f : 0.9f); if (Arms && B.Kind == EAltPart::Core) Arms->Ignite(B.T.GetLocation() / 100 + FVector(0, 0, .8), 0.5, 1.4f); } }
	else Shatter(I, Dir * 3.5);
	return true;
}
int32 AAltFort::Blast(const FVector& At, double R)
{
	if (FVector::Dist(At, CentreM()) > RadiusM + R * 2) return 0; int32 N = 0; const float Now = GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < Bits.Num(); ++I)
	{
		if (!Stack.Parts[I].bThere) continue; FBit& B = Bits[I]; const FVector P = B.T.GetLocation() / 100, Away = P - At; const double D = FMath::Max(0.0, Away.Size() - Stack.Parts[I].Half.GetMin()); if (D > R) continue;
		const double Hard = 1 - D / R, Push = 24 * Hard * Hard; const FVector Vel = (Away.GetSafeNormal() + FVector(0, 0, 0.25)) * Push * FMath::FRandRange(0.7, 1.2); const bool bWild = B.Kind == EAltPart::Drum || B.Kind == EAltPart::Core;
		// stone shields stone: close in it is crushed, further out it is thrown, at the edge it only cracks
		const double Cost = 420 * Hard * Hard * (bWild ? 1.6 : 1); B.Hp -= Cost; if (B.Hp > 0) continue; ++N;
		if (bWild) { if (B.Fuse < 0) B.Fuse = Now + FMath::FRandRange(0.06f, 0.45f); } else if (Hard > 0.72 || B.Kind == EAltPart::Crate) Shatter(I, Vel); else Release(I, Vel);
	}
	return N;
}
void AAltFort::Burn(const FVector& At, double R, double Damage)
{
	for (const EAltPart K : { EAltPart::Beam, EAltPart::Crate, EAltPart::Drum }) for (const int32 I : Of[int32(K)])
	{
		if (!Stack.Parts[I].bThere) continue; FBit& B = Bits[I]; const FVector L = B.T.InverseTransformPosition(At * 100) / 100, H = Info(K).Half; const double D = FVector(FMath::Max(0.0, FMath::Abs(L.X) - H.X), FMath::Max(0.0, FMath::Abs(L.Y) - H.Y), FMath::Max(0.0, FMath::Abs(L.Z) - H.Z)).Size();
		if (D > R || (B.Hp -= Damage) > 0) continue; if (K == EAltPart::Drum) { if (B.Fuse < 0) B.Fuse = GetWorld()->GetTimeSeconds() + 0.2f; } else Shatter(I, FVector::ZeroVector);
	}
}

void AAltFort::Tick(float Dt)
{
	Super::Tick(Dt); if (Plan == 1 && Tries < 20 && CoresAtStart > 0 && Cores().Num() == 0 && Broken == 0) { ++Tries; Rebuild(); } // the floor of the ruins can only be felt after the first physics step
	const float Now = GetWorld()->GetTimeSeconds(); int32 Down = 0; FVector Mid = FVector::ZeroVector;
	for (const EAltPart K : { EAltPart::Drum, EAltPart::Core }) for (const int32 I : Of[int32(K)]) if (Bits[I].Fuse > 0 && Now >= Bits[I].Fuse) { Bits[I].Fuse = -1; Blow(I); }
	if (bCheck) { bCheck = false; for (const int32 I : Stack.Loose()) if (Bits[I].FallAt < 0) Bits[I].FallAt = Now + FMath::FRandRange(0.02f, 0.38f); }
	for (int32 I = 0; I < Bits.Num(); ++I) if (Bits[I].FallAt > 0 && Now >= Bits[I].FallAt) { Bits[I].FallAt = -1; if (!Stack.Parts[I].bThere) continue; Mid += Bits[I].T.GetLocation() / 100; ++Down; if (Bits[I].Kind == EAltPart::Drum || Bits[I].Kind == EAltPart::Core) Bits[I].Fuse = Now + 0.5f; else Release(I, FMath::VRand() * 0.5); if (Down > 40) break; }
	for (int32 I = 0; I < Flown.Num(); ++I) if (Flags[I]->IsVisible() && Flown[I].On >= 0 && !Stack.Parts[Flown[I].On].bThere)
	{
		Poles[I]->SetVisibility(false); Flags[I]->SetVisibility(false); if (Debris) { const FVector V = FVector(FMath::FRandRange(-2., 2.), FMath::FRandRange(-2., 2.), 1); Debris->Add(Poles[I]->GetStaticMesh(), Poles[I]->GetComponentTransform(), V, FMath::VRand() * 40, 34, true); Debris->Add(Flags[I]->GetStaticMesh(), Flags[I]->GetComponentTransform(), V * 1.4, FMath::VRand() * 60, 34, true); }
	}
	if (Down > 2 && Arms) { Mid /= Down; AltFx::Burst(GetWorld(), TEXT("NS_Hit"), Mid, FVector::UpVector, FMath::Clamp(0.5 + Down * 0.10, 0.6, 2.6)); if (Now > LastRubble + 0.35f) { LastRubble = Now; Arms->SoundAt(TEXT("S_Rubble"), Mid, FMath::Clamp(0.4 + Down * 0.05, 0.4, 1.3)); } }
}
