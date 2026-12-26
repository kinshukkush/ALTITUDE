#include "AltMission.h"
#include "AltScatter.h"
#include "AltDrone.h"
#include "AltFort.h"
#include "AltFx.h"
#include "AltHUD.h"
#include "AltPlanet.h"
#include "Altitude.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

const FAltMissionInfo& AltMissionInfo(EAltMission M)
{
	static const FAltMissionInfo I[] = {
		{ "FreeFlight", TEXT("Free flight"), TEXT("No goal and no clock. Moons drift in slowly at first."), 0.05 },
		{ "RingRun", TEXT("Ring run"), TEXT("Fly the ten light gates between the peaks, then come home."), 0.10 },
		{ "ScanRuin", TEXT("Scan the ruin"), TEXT("Find the old chapel on the Ridge and hold it in view while the scanner works."), 0.20 },
		{ "SensorPod", TEXT("Deliver a sensor pod"), TEXT("Drop the pod on the marked shelf of the Massif. Speed carries it forward."), 0.25 },
		{ "Rescue", TEXT("Rescue beacon"), TEXT("A climber is down somewhere near the Arch. Follow the beacon and circle it."), 0.35 },
		{ "Collapse", TEXT("Collapsing peak"), TEXT("Read the gauge on the Spire, then get out before the summit comes down."), 0.45 },
		{ "NightRaid", TEXT("Night raid"), TEXT("Fly the gun drone into the Dark Ruins after dark and destroy the four power cores."), 0 } };
	return I[FMath::Clamp(int32(M), 0, 6)];
}
bool AltGoal::Crossed(const FVector& A, const FVector& B, const FVector& G, const FVector& Dir, double R)
{
	const double X = FVector::DotProduct(A - G, Dir), Y = FVector::DotProduct(B - G, Dir); if (X * Y > 0 || X == Y) return false;
	return FVector::Dist(FMath::Lerp(A, B, X / (X - Y)), G) < R;
}
FVector AltGoal::FallTo(const FVector& P, const FVector& V, double Z) { const double H = FMath::Max(0.0, P.Z - Z), T = (V.Z + FMath::Sqrt(V.Z * V.Z + 2 * 9.80665 * H)) / 9.80665; return FVector(P.X + V.X * T, P.Y + V.Y * T, Z); }

static UStaticMesh* Shape(const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), N, N)); }
AAltMission::AAltMission()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Lamps = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Lamps"); Thing = CreateDefaultSubobject<UStaticMeshComponent>("Thing"); PodMesh = CreateDefaultSubobject<UStaticMeshComponent>("Pod"); Flash = CreateDefaultSubobject<UPointLightComponent>("Flash");
	USceneComponent* const All[] = { Lamps, Thing, PodMesh, Flash }; for (USceneComponent* C : All) { C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C)) P->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	Lamps->SetCastShadow(false); Flash->SetIntensityUnits(ELightUnits::Candelas); Flash->SetAttenuationRadius(9000); Flash->SetLightColor(FLinearColor(1, 0.12f, 0.05f)); Flash->SetIntensity(0);
}

FVector AAltMission::Ground(double X, double Y, double Up, FName Tag) const
{
	TArray<FHitResult> Hits; FCollisionQueryParams Q(TEXT("Ground"), false); GetWorld()->LineTraceMultiByObjectType(Hits, FVector(X, Y, 1600) * 100, FVector(X, Y, -900) * 100, FCollisionObjectQueryParams(ECC_WorldStatic), Q);
	for (const FHitResult& H : Hits) if (H.GetActor() && (Tag.IsNone() ? H.GetActor()->ActorHasTag("Mountain") : H.GetActor()->ActorHasTag(Tag))) return H.ImpactPoint / 100 + FVector(0, 0, Up);
	return FVector(X, Y, 200 + Up);
}

void AAltMission::Begin(EAltMission M, AAltDrone* D, AAltDirector* Dir, const FVector& Home)
{
	Kind = M; Drone = D; Director = Dir; Goals.Reset(); Step = 0; Time = Progress = 0; Bonus = 0; bDone = bPodAway = bCollapsed = false; Failed.Empty(); Last = D->State.Pos; NextStrike = 0; PodMesh->SetVisibility(false);
	auto Gate = [&](double X, double Y, double Up, double R = 26) { const FVector P = Ground(X, Y, Up); Goals.Add({ EAltGoal::Gate, P, FVector::ForwardVector, R, TEXT("Fly through the gate") }); };
	const FAltGoal Back{ EAltGoal::Home, Home, FVector::ForwardVector, 45, TEXT("Return to the home pad") };
	switch (M)
	{
	case EAltMission::RingRun:
		for (const FVector& P : { FVector(-1050, -80, 60), FVector(-560, 160, 45), FVector(-150, 470, 40), FVector(420, 560, 45), FVector(1050, 620, 60), FVector(1500, 420, 50), FVector(1890, -150, 60), FVector(1500, -700, 60), FVector(820, -1180, 45), FVector(-20, -700, 45) }) Gate(P.X, P.Y, P.Z);
		Goals.Add(Back); break;
	case EAltMission::ScanRuin: { FVector R = Ground(1050, -1650, 6); for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Ruin")) { R = It->GetActorLocation() / 100 + FVector(0, 0, 6); break; } Goals.Add({ EAltGoal::Scan, R, FVector::UpVector, 170, TEXT("Hold the ruin in view within 170 m") }); Goals.Add(Back); break; }
	case EAltMission::SensorPod:
	{
		// the flattest open shelf on the Massif, away from the high ground
		FVector Best = Ground(330, -330); double Flat = 1e9;
		for (int32 I = -8; I <= 8; ++I) for (int32 K = -8; K <= 8; ++K)
		{
			const FVector C = Ground(I * 75, K * 75); if (C.Z > 190) continue; double Lo = C.Z, Hi = C.Z; for (int32 A = 0; A < 6; ++A) { const FVector P = Ground(C.X + FMath::Cos(A * PI / 3) * 32, C.Y + FMath::Sin(A * PI / 3) * 32); Lo = FMath::Min(Lo, P.Z); Hi = FMath::Max(Hi, P.Z); }
			double Near = 0; for (int32 A = 0; A < 6; ++A) Near = FMath::Max(Near, Ground(C.X + FMath::Cos(A * PI / 3) * 170, C.Y + FMath::Sin(A * PI / 3) * 170).Z - C.Z == 200 - C.Z ? 0.0 : Ground(C.X + FMath::Cos(A * PI / 3) * 170, C.Y + FMath::Sin(A * PI / 3) * 170).Z - C.Z);
			const double Score = Hi - Lo + FMath::Max(0.0, Near - 40) * 0.4; if (Score < Flat) { Flat = Score; Best = C; }
		}
		UE_LOG(LogAlt, Display, TEXT("Drop shelf at (%.0f %.0f %.0f), unevenness %.1f m"), Best.X, Best.Y, Best.Z, Flat);
		Goals.Add({ EAltGoal::Drop, Best, FVector::UpVector, 35, TEXT("Release the pod over the shelf (F)") }); Goals.Add(Back); break;
	}
	case EAltMission::Rescue:
	{
		// a new place each time, but always one with room to circle: 20 m of clear air round a ring 90 m out and 60 m up
		FVector Spot = FVector::ZeroVector; int32 Most = -1; FCollisionQueryParams Q(TEXT("Beacon"), false, D);
		for (int32 Try = 0; Try < 60 && Most < 24; ++Try)
		{
			const FVector P = Ground(2650 + FMath::FRandRange(-170.0, 170.0), -550 + FMath::FRandRange(-110.0, 110.0), 2); int32 Open = 0; auto On = [&](int32 K) { const double A = K * UE_TWO_PI / 24; return (P + FVector(FMath::Cos(A) * 90, FMath::Sin(A) * 90, 60)) * 100; };
			for (int32 K = 0; K < 24; ++K) { FHitResult H; Open += !GetWorld()->SweepSingleByChannel(H, On(K), On(K + 1), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(2000), Q); }
			if (Open > Most) { Most = Open; Spot = P; }
		}
		UE_LOG(LogAlt, Display, TEXT("Beacon at (%.0f %.0f %.0f), %d of 24 parts of the circle clear"), Spot.X, Spot.Y, Spot.Z, Most);
		Goals.Add({ EAltGoal::Beacon, Spot, FVector::UpVector, 150, TEXT("Find the beacon and circle within 150 m") });
	} Goals.Add(Back); break;
	case EAltMission::Collapse:
	{
		// the strain gauge is bolted to the rock face that looks toward home
		FVector Gauge(1750, 850, 480); FHitResult H; FCollisionQueryParams Q(TEXT("Gauge"), false, D); if (GetWorld()->LineTraceSingleByChannel(H, FVector(1150, 600, 470) * 100, FVector(1750, 850, 430) * 100, ECC_WorldStatic, Q)) Gauge = H.ImpactPoint / 100 + H.ImpactNormal * 3;
		Goals.Add({ EAltGoal::Scan, Gauge, FVector::UpVector, 260, TEXT("Read the gauge near the summit") }); Goals.Add({ EAltGoal::Gate, FVector(1050, 350, 330), FVector::ForwardVector, 400, TEXT("GET OUT. Fly for the open sky") }); Goals.Add(Back); break;
	}
	case EAltMission::NightRaid: Quiet = 0; for (TActorIterator<AAltFort> It(GetWorld()); It; ++It) if (!Fort || It->Plan > Fort->Plan) Fort = *It; Goals.Add({ EAltGoal::Destroy, Fort ? Fort->CentreM() : Home, FVector::UpVector, 60, TEXT("Destroy the power cores") }); break;
	default: break;
	}
	for (int32 I = 0; I < Goals.Num(); ++I) if (Goals[I].Kind == EAltGoal::Gate) { const FVector A = I ? Goals[I - 1].AtM : D->State.Pos, B = Goals.IsValidIndex(I + 1) ? Goals[I + 1].AtM : Goals[I].AtM; Goals[I].Dir = (B - A).GetSafeNormal2D(); }
	// every gate gets clear air: 34 m round it, and a straight run of 130 m in and out
	for (FAltGoal& G : Goals) if (G.Kind == EAltGoal::Gate && G.RadiusM < 100)
	{
		FCollisionQueryParams Q(TEXT("Gate"), false, D); const double Was = G.AtM.Z; FHitResult H;
		for (int32 K = 0; K < 60 && GetWorld()->SweepSingleByChannel(H, (G.AtM - G.Dir * 130) * 100, (G.AtM + G.Dir * 130) * 100, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(3400), Q); ++K) G.AtM.Z += 8;
		UE_LOG(LogAlt, Display, TEXT("Gate at (%.0f %.0f %.0f), raised %.0f m for clear air"), G.AtM.X, G.AtM.Y, G.AtM.Z, G.AtM.Z - Was);
	}
	Show();
}

void AAltMission::Show()
{
	Lamps->ClearInstances(); Thing->SetVisibility(false); Flash->SetIntensity(0); const FAltGoal* G = Goal(); if (!G) return;
	UStaticMesh* Ball = Shape(TEXT("Sphere")); UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, G->Kind == EAltGoal::Beacon ? TEXT("/Game/World2/MI_Glow_Red.MI_Glow_Red") : TEXT("/Game/World2/MI_Glow.MI_Glow"));
	Lamps->SetStaticMesh(Ball); if (Glow) Lamps->SetMaterial(0, Glow);
	auto Circle = [&](const FVector& At, const FVector& N, double R, int32 Count, double Size) { const FMatrix F = FRotationMatrix::MakeFromX(N); for (int32 K = 0; K < Count; ++K) { const double A = K * 2 * PI / Count; Lamps->AddInstance(FTransform(FQuat::Identity, (At + F.GetUnitAxis(EAxis::Y) * FMath::Cos(A) * R + F.GetUnitAxis(EAxis::Z) * FMath::Sin(A) * R) * 100, FVector(Size)), true); } };
	if (G->Kind == EAltGoal::Gate && G->RadiusM < 100) Circle(G->AtM, G->Dir, G->RadiusM, 20, 1.1); // small lamps held in the air by the survey team
	else if (G->Kind == EAltGoal::Drop) for (int32 K = 0; K < 12; ++K) { const double A = K * PI / 6; Lamps->AddInstance(FTransform(FQuat::Identity, (Ground(G->AtM.X + FMath::Cos(A) * G->RadiusM, G->AtM.Y + FMath::Sin(A) * G->RadiusM, 1.2)) * 100, FVector(0.9)), true); }
	else if (G->Kind == EAltGoal::Beacon) { Lamps->AddInstance(FTransform(FQuat::Identity, G->AtM * 100, FVector(0.7)), true); Flash->SetWorldLocation((G->AtM + FVector(0, 0, 3)) * 100); AltFx::Burst(GetWorld(), TEXT("NS_Beacon"), G->AtM, FVector::UpVector, 6); }
}

void AAltMission::Next(const FString& Said)
{
	++Step; Progress = 0; Show(); const FAltGoal* G = Goal(); if (!G) bDone = true;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (AAltHUD* H = Cast<AAltHUD>(PC->GetHUD())) H->Announce(Said, 3);
	UE_LOG(LogAlt, Display, TEXT("Mission step %d of %d: %s"), Step, Goals.Num(), *Said);
}

void AAltMission::ReleasePod()
{
	if (Kind != EAltMission::SensorPod || bPodAway || !Goal() || Goal()->Kind != EAltGoal::Drop) return;
	bPodAway = true; PodPos = Drone->State.Pos - Drone->State.Rot.GetUpVector() * 0.6; PodVel = Drone->State.Vel; PodMesh->SetStaticMesh(Shape(TEXT("Cylinder"))); PodMesh->SetWorldScale3D(FVector(0.28, 0.28, 0.9)); PodMesh->SetVisibility(true);
}

void AAltMission::Pod(float Dt)
{
	if (!bPodAway || !PodMesh->IsVisible()) return;
	const FVector Was = PodPos; PodVel += FVector(0, 0, -9.80665) * Dt - PodVel * PodVel.Size() * 0.0012 * Dt; PodPos += PodVel * Dt; PodMesh->SetWorldLocationAndRotation(PodPos * 100, FRotationMatrix::MakeFromZ(PodVel).Rotator());
	FHitResult H; FCollisionQueryParams Q(TEXT("Pod"), false, Drone);
	if (GetWorld()->LineTraceSingleByObjectType(H, Was * 100, PodPos * 100, FCollisionObjectQueryParams(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ALT_CLIFF)), Q))
	{
		const FAltGoal* G = Goal(); const double Miss = G ? FVector::Dist(H.ImpactPoint / 100, G->AtM) : 999; PodMesh->SetWorldLocation(H.ImpactPoint); AltFx::Burst(GetWorld(), TEXT("NS_Impact"), H.ImpactPoint / 100, H.ImpactNormal, 1.5);
		if (G && Miss < G->RadiusM) { Bonus += int32(1000 * (1 - Miss / G->RadiusM)); bPodAway = false; Next(FString::Printf(TEXT("Pod down, %.0f m from the centre"), Miss)); }
		else { PodMesh->SetVisibility(false); bPodAway = false; if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (AAltHUD* HD = Cast<AAltHUD>(PC->GetHUD())) HD->Announce(FString::Printf(TEXT("Missed by %.0f m. A spare pod is loaded"), Miss - (G ? G->RadiusM : 0)), 4); Bonus -= 150; }
	}
	else if (PodPos.Z < -900) { PodMesh->SetVisibility(false); bPodAway = false; Bonus -= 150; }
}

void AAltMission::Tick(float Dt)
{
	Super::Tick(Dt); if (!Drone || bDone || Drone->bCrashed || Kind == EAltMission::FreeFlight) return;
	Time += Dt; Pod(Dt); const FAltGoal* G = Goal(); if (!G) return; const FVector Here = Drone->State.Pos, To = G->AtM - Here; const double D = To.Size();
	switch (G->Kind)
	{
	case EAltGoal::Gate: if (AltGoal::Crossed(Last, Here, G->AtM, G->Dir, G->RadiusM)) { Bonus += 100; Next(FString::Printf(TEXT("Gate %d"), Step + 1)); } break;
	case EAltGoal::Scan:
	{
		FHitResult H; FCollisionQueryParams Q(TEXT("Scan"), false, Drone); const bool bSee = !GetWorld()->LineTraceSingleByChannel(H, Here * 100, (G->AtM + To.GetSafeNormal() * -12) * 100, ECC_WorldStatic, Q);
		if (D < G->RadiusM && bSee) Progress += Dt / 7; else Progress = FMath::Max(0.0, Progress - Dt / 30);
		if (Progress >= 1) { Bonus += 500; Next(Kind == EAltMission::Collapse ? TEXT("Reading taken. The summit is moving") : TEXT("Scan complete")); if (Kind == EAltMission::Collapse) NextStrike = Time + 3.5; } break;
	}
	case EAltGoal::Beacon: if (D < G->RadiusM) Progress += Dt / 9; else Progress = FMath::Max(0.0, Progress - Dt / 40); if (Progress >= 1) { Bonus += 700; Next(TEXT("Position sent. Rescue team is on the way")); } break;
	case EAltGoal::Destroy:
	{
		const TArray<FVector> Left = Fort ? Fort->Cores() : TArray<FVector>(); double Near = 1e9; for (const FVector& C : Left) if (const double X = FVector::Dist(C, Here); X < Near) { Near = X; Goals[Step].AtM = C; }
		Progress = Fort && Fort->CoresAtStart ? 1 - double(Left.Num()) / Fort->CoresAtStart : 0; if (Left.Num()) Quiet = 0; else if ((Quiet += Dt) > 4) { Bonus += 1500 + int32(FMath::Max(0.0, 240 - Time) * 8); Next(TEXT("All cores destroyed")); } break;
	}
	case EAltGoal::Home: if (D < G->RadiusM + 25) { Bonus += int32(400 * (1 - Drone->Damage.Total())); Next(TEXT("Home")); } break;
	default: break;
	}
	if (G && Goal() && Goal()->Kind == EAltGoal::Beacon) Flash->SetIntensity(FMath::Fmod(Time, 1.4) < 0.12 ? 900000 : 0);
	// the collapse: a large moon is already falling when the reading completes, and the summit goes shortly after
	if (Kind == EAltMission::Collapse && Step >= 1 && !bCollapsed && Time > NextStrike)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Collapse")) { bCollapsed = true; Director->CollapsePeak(*It); break; }
		bCollapsed = true;
	}
	Last = Here;
}
