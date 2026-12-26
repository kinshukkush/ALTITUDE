#include "AltDrone.h"
#include "AltScatter.h"
#include "AltInput.h"
#include "Altitude.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

static const TCHAR* PartNames[] = { TEXT("UAV_Airframe"), TEXT("UAV_Details"), TEXT("UAV_Engine"), TEXT("UAV_Propeller"), TEXT("UAV_Elevon_L_Inner"), TEXT("UAV_Elevon_L_Outer"), TEXT("UAV_Elevon_R_Inner"), TEXT("UAV_Elevon_R_Outer") };
// The gun drone's parts, and the points they turn about, read from GunDrone.glb the same way.
static const TCHAR* GunNames[] = { TEXT("GD_Hull"), TEXT("GD_Systems"), TEXT("GD_Camera"), TEXT("GD_Gun_L"), TEXT("GD_Gun_R"), TEXT("GD_Rotor_FL"), TEXT("GD_Rotor_FR"), TEXT("GD_Rotor_RL"), TEXT("GD_Rotor_RR"), TEXT("GD_Propeller_FL"), TEXT("GD_Propeller_FR"), TEXT("GD_Propeller_RL"), TEXT("GD_Propeller_RR") };
static FVector GunHinge(const FString& N)
{
	if (N == TEXT("GD_Camera")) return FVector(88, 0, -23.2); if (N.Contains(TEXT("Gun_"))) return FVector(50.5, N.EndsWith(TEXT("L")) ? -31.5 : 31.5, -44);
	if (N.Contains(TEXT("Propeller")) || N.Contains(TEXT("Rotor"))) return FVector(N.Contains(TEXT("_F")) ? 56.1 : -56.1, N.EndsWith(TEXT("L")) ? -68.6 : 68.6, 0); return FVector::ZeroVector;
}
// Hinge and shaft positions read from UAV_DeltaWing.glb: nose along +X, up +Z, metres to cm.
static FVector Hinge(const FString& N)
{
	if (N == TEXT("UAV_Propeller")) return FVector(-145.4, 0, 0);
	if (N.Contains(TEXT("Elevon"))) return FVector(-119.3, (N.Contains(TEXT("_L_")) ? -1 : 1) * (N.EndsWith(TEXT("Inner")) ? 42.8 : 91.7), 0);
	return FVector::ZeroVector;
}

// The importer keeps every part in drone space, so spin each one about its own hinge.
static void Turn(UStaticMeshComponent* Part, const FString& N, const FRotator& R) { const FVector H = Hinge(N); Part->SetRelativeLocationAndRotation(H - R.RotateVector(H), R); }

AAltDrone::AAltDrone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	Body = CreateDefaultSubobject<USceneComponent>("Body"); RootComponent = Body;
	Model = CreateDefaultSubobject<USceneComponent>("Model"); Model->SetupAttachment(Body);
	for (const TCHAR* N : PartNames)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(N);
		C->SetupAttachment(Model); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parts.Add(N, C);
	}
	for (const TCHAR* N : GunNames) { UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(N); C->SetupAttachment(Model); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetVisibility(false); GunParts.Add(N, C); }
	for (int32 I = 0; I < 2; ++I) { UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Pod%d"), I)); C->SetupAttachment(Model); C->SetRelativeLocation(FVector(-4, I ? 41 : -41, -14)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetVisibility(false); Pods.Add(C); }
	auto Lamp = [this](const TCHAR* N, const FLinearColor& Col, float Cone, float Reach) { USpotLightComponent* L = CreateDefaultSubobject<USpotLightComponent>(N); L->SetupAttachment(Body); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetLightColor(Col); L->SetOuterConeAngle(Cone); L->SetInnerConeAngle(Cone * 0.35f); L->SetAttenuationRadius(Reach * 100); L->SetVisibility(false); return L; };
	Torch = Lamp(TEXT("Torch"), FLinearColor(1, 0.93f, 0.80f), 24, 170); Infrared = Lamp(TEXT("Infrared"), FLinearColor::White, 40, 260);
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera"); Camera->SetupAttachment(Body); Camera->SetUsingAbsoluteLocation(true); Camera->SetUsingAbsoluteRotation(true);
	Camera->SetFieldOfView(80);
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
}

void AAltDrone::BeginPlay()
{
	Super::BeginPlay();
	int32 Found = 0;
	for (auto& [Name, Part] : Parts)
	{
		const FString Path = FString::Printf(TEXT("/Game/UAV/Import/UAV/StaticMeshes/%s.%s"), *Name.ToString(), *Name.ToString());
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path)) { Part->SetStaticMesh(M); ++Found; }
		else UE_LOG(LogAlt, Error, TEXT("Missing drone part %s"), *Path);
	}
	// varnished wood smears into an orange streak behind a pusher engine and reads as flame, so the game's copy is painted dark
	if (UStaticMeshComponent* Prop = Parts["UAV_Propeller"]) for (int32 I = 0; I < Prop->GetNumMaterials(); ++I) if (UMaterialInstanceDynamic* D = Prop->CreateDynamicMaterialInstance(I))
	{
		TArray<FMaterialParameterInfo> Info; TArray<FGuid> Id; D->GetAllVectorParameterInfo(Info, Id); int32 N = 0;
		for (const FMaterialParameterInfo& P : Info) if (P.Name.ToString().Contains(TEXT("BaseColor"))) { FLinearColor V; D->GetVectorParameterValue(P, V); D->SetVectorParameterValueByInfo(P, FLinearColor(V.R * 0.10f, V.G * 0.16f, V.B * 0.30f, V.A)); ++N; }
		if (!N) UE_LOG(LogAlt, Warning, TEXT("Propeller %s has no base colour setting"), *D->Parent->GetName());
	}
	for (auto& [Name, Part] : GunParts) { const FString Path = FString::Printf(TEXT("/Game/Gun/Import/GunDrone/StaticMeshes/%s.%s"), *Name.ToString(), *Name.ToString()); if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path)) { Part->SetStaticMesh(M); ++Found; } else UE_LOG(LogAlt, Error, TEXT("Missing gun drone part %s"), *Path); }
	for (UStaticMeshComponent* P : Pods) P->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fort/SM_RocketPod.SM_RocketPod")));
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fort/M_NightVision.M_NightVision"))) { Tube = UMaterialInstanceDynamic::Create(M, this); Tube->SetScalarParameterValue("On", 1); Camera->PostProcessSettings.AddBlendable(Tube, 0); }
	UE_LOG(LogAlt, Display, TEXT("Drone parts loaded: %d of %d"), Found, Parts.Num() + GunParts.Num());
	ResetFlight(GetActorTransform());
}

void AAltDrone::Rim(const FVector& ToLight, float Power, const FLinearColor& Tint)
{
	if (!Edge && Power > 0) if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fort/M_Rim.M_Rim"))) Edge = UMaterialInstanceDynamic::Create(M, this);
	if (Edge) { Edge->SetVectorParameterValue("From", FLinearColor(ToLight)); Edge->SetVectorParameterValue("Tint", Tint); Edge->SetScalarParameterValue("Power", Power); }
	UMaterialInterface* Use = Power > 0 ? Edge.Get() : nullptr; for (auto* Set : { &Parts, &GunParts }) for (auto& [Name, Part] : *Set) if (Part) Part->SetOverlayMaterial(Use); for (UStaticMeshComponent* P : Pods) P->SetOverlayMaterial(Use);
}

void AAltDrone::ResetFlight(const FTransform& Start, float Speed)
{
	State = FAltFlightState(); Damage = FAltDamage(); Controls = FAltControls{ 0, 0, 0, 0.5, Controls.bAssisted };
	State.Pos = Start.GetLocation() / 100; State.Rot = Start.GetRotation(); State.Vel = Start.GetRotation().GetForwardVector() * Speed;
	Battery = FAltBattery(); Signal = FAltSignal(); Skim = FAltSkim(); bTerrainAhead = false; ClearanceM = 999; for (double& X : ProbeM) X = 999;
	bReplay = bReplayed = bReplayHit = bGoingHome = false; Tape.Reset(); PlanAt = 0; bCrashed = false; bCamReady = false; Leftover = 0; Shake = 0; PowerAvailable = 1;
	bHidden = false; bTrigger = bLaunch = bAimHeld = bZoom = false; bMouseFly = false; Recoil[0] = Recoil[1] = 0; AimYaw = FMath::DegreesToRadians(Start.Rotator().Yaw); AimPitch = Gun() ? 0 : AimPitch; AimAtM = State.Pos + State.Rot.GetForwardVector() * 300; Lever = FAltRotorControls(); Lever.YawTo = AimYaw; if (Gun()) { State.Rot = FRotator(0, Start.Rotator().Yaw, 0).Quaternion(); State.Vel = FVector::ZeroVector; } ShowCraft();
	SetActorLocationAndRotation(State.Pos * 100, State.Rot); SafeM = State.Pos; Wedged = 0;
}

void AAltDrone::ReadInput(float Dt)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;
	if (AltInput::Hit(PC, EAltAct::NightVision)) SetNightVision(!bNightVision);
	if (AltInput::Hit(PC, EAltAct::Lamp)) bTorch = !bTorch;
	if (AltInput::Hit(PC, EAltAct::Camera)) NextCamera();
	if (AltInput::Hit(PC, EAltAct::Assist)) { Controls.bAssisted = !Controls.bAssisted; if (!Gun()) State.PitchTrim = 0.12; bMouseFly = false; }
	if (Gun()) { ReadGun(PC, Dt); return; }
	const FAltTuning& T = AltInput::Tuning(); const double Flip = T.bInvertPitch ? -1 : 1;
	double Roll = FMath::Clamp(AltInput::Pair(PC, EAltAct::RollRight, EAltAct::RollLeft) + AltInput::Stick(PC, EKeys::Gamepad_RightX, 0.4) * T.Pad, -1.0, 1.0);
	double Pitch = FMath::Clamp(AltInput::Pair(PC, EAltAct::NoseUp, EAltAct::NoseDown) - AltInput::Stick(PC, EKeys::Gamepad_RightY, 0.4) * T.Pad * Flip, -1.0, 1.0);
	const double Yaw = FMath::Clamp(AltInput::Pair(PC, EAltAct::RudderRight, EAltAct::RudderLeft) + AltInput::Stick(PC, EKeys::Gamepad_LeftX, 0.4), -1.0, 1.0);
	// Mouse or trackpad. Assisted: it moves a mark in the sky and the drone flies to it, so a swipe is enough and nothing has to be held. Manual: it is a stick that comes back to the middle.
	float Mx = 0, My = 0; PC->GetInputMouseDelta(Mx, My); const double Hd = FMath::Atan2(State.Vel.Y, State.Vel.X), Up = State.ClimbAngle();
	const double MouseScale = 0.036 * FMath::Clamp(double(T.Mouse), 0.2, 2.0);
	if (Roll != 0 || Pitch != 0) bMouseFly = false; // keys and sticks always win
	else if (Mx != 0 || My != 0)
	{
		if (!bMouseFly) { bMouseFly = true; MouseYaw = Hd; MousePitch = FMath::Clamp(Up, -0.60, 0.60); MouseStick = FVector2D::ZeroVector; }
		MouseYaw += Mx * MouseScale; MousePitch = FMath::Clamp(MousePitch + My * MouseScale * Flip, -0.60, 0.60); MouseStick.X = FMath::Clamp(MouseStick.X + Mx * 0.042 * FMath::Clamp(double(T.Mouse), 0.2, 2.0), -1.0, 1.0); MouseStick.Y = FMath::Clamp(MouseStick.Y + My * 0.042 * FMath::Clamp(double(T.Mouse), 0.2, 2.0) * Flip, -1.0, 1.0);
	}
	if (bMouseFly && Controls.bAssisted) { const double Off = FMath::Clamp(FMath::FindDeltaAngleRadians(Hd, MouseYaw), -0.55, 0.55); /* the ring never leaves the picture; swipe again to turn further */ MouseYaw = FMath::UnwindRadians(Hd + Off); MousePitch = FMath::Clamp(MousePitch, FMath::Max(-0.60, Up - 0.34), FMath::Min(0.60, Up + 0.34)); Roll = FMath::Clamp(Off / 0.42, -1.0, 1.0); Pitch = FMath::Clamp(MousePitch / 0.62, -1.0, 1.0); }
	else if (bMouseFly) { Roll = MouseStick.X; Pitch = MouseStick.Y; MouseStick *= FMath::Exp(-1.6 * Dt); }
	// keys are on or off, so ease them in; sticks pass through nearly at once
	Controls.Roll = FMath::FInterpTo(Controls.Roll, Roll, Dt, 6.0); Controls.Pitch = FMath::FInterpTo(Controls.Pitch, Pitch, Dt, 6.0); Controls.Yaw = FMath::FInterpTo(Controls.Yaw, Yaw, Dt, 6.0);
	const double Power = AltInput::Pair(PC, EAltAct::Faster, EAltAct::Slower) + AltInput::Stick(PC, EKeys::Gamepad_LeftY, 0.4);
	Controls.Throttle = FMath::Clamp(Controls.Throttle + Power * 0.7 * Dt, 0.0, 1.0);
}

void AAltDrone::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bHeld) return;
	if (bReplay) { Replay(Dt); return; }
	if (!bScripted && !bCrashed) ReadInput(Dt);
	if (!bCrashed)
	{
		const float D = FMath::Min(Dt, 0.1f), Cold = AltAir::TemperatureC(AltitudeM()) - ExtraColdC;
		SenseAir(D); SenseRadio(D); SenseRock(D);
		bGoingHome = Signal.Link == EAltLink::Lost && !bScripted && PowerAvailable > 0.05; if (bGoingHome) { bMouseFly = false; Steer(HomeM + FVector(0, 0, 60), 0.75); }
		Battery.Step(D, Controls.Throttle, State.Vel.Z, Cold, Wind.Size()); PowerAvailable = Battery.PowerAvailable(Cold);
		Simulate(D);
		if ((RecordClock += D) >= 1.0 / 60) { RecordClock = 0; Tape.Add({ State.Pos, State.Rot, float(State.Elevator), float(State.Aileron), float(Controls.Throttle) }); if (Tape.Num() > 60 * 7) Tape.RemoveAt(0, Tape.Num() - 60 * 7); }
	}
	UpdateSurfaces(Dt); UpdateCamera(Dt);
	// lamps: the torch is ordinary light, the infrared lamp only shows through the night-vision tube
	const FVector Lens = Gun() ? FVector(102, 0, -24) : FVector(120, 0, -8); const FQuat Shine = Gun() ? FRotator(FMath::RadiansToDegrees(AimPitch), FMath::RadiansToDegrees(AimYaw), 0).Quaternion() : State.Rot;
	for (USpotLightComponent* L : { Torch.Get(), Infrared.Get() }) { const bool bOn = !bCrashed && !bHidden && (L == Torch ? bTorch : bNightVision && (bNightSky || bIndoors)); if (L->IsVisible() != bOn) L->SetVisibility(bOn); if (bOn) { L->SetWorldLocationAndRotation(GetActorLocation() + State.Rot.RotateVector(Lens), Shine); L->SetIntensity(L == Torch ? (bIndoors ? 5000 : bNightSky ? 24000 : 90000) : 2600); } }
}

void AAltDrone::Simulate(float Dt)
{
	constexpr double H = 1.0 / 240;
	const FVector From = GetActorLocation(); const FQuat Was = State.Rot;
	for (Leftover += Dt; Leftover >= H; Leftover -= H) if (Gun()) { Lever.bAssisted = Controls.bAssisted; Lever.YawTo = AimYaw; Controls.Throttle = State.StepRotor(H, Rotors, Lever, Damage, Wind, AltitudeM(), PowerAvailable); } else State.Step(H, Airframe, Controls, Damage, Wind, AltitudeM(), PowerAvailable);
	const FVector To = State.Pos * 100;
	FHitResult Hit; FCollisionQueryParams Q(TEXT("Drone"), true, this);
	const FCollisionShape Hull = FCollisionShape::MakeBox(Gun() ? FVector(96, 98, 30) : FVector(150, 115, 18));
	for (int32 K = 0; K < 8 && GetWorld()->SweepSingleByChannel(Hit, From, To + FVector(0, 0, 0.01), Was, ECC_WorldDynamic, Hull, Q); ++K)
	{
		UPrimitiveComponent* C = Hit.GetComponent(); static const bool bOld = FParse::Param(FCommandLine::Get(), TEXT("AltOldHull")); if (bOld || !Gun() || !C || !C->IsSimulatingPhysics()) { HitRock(Hit); break; }
		// loose rubble is knocked aside. It never moves the drone: a slab landing on top used to push it through the floor
		const FVector Off = (C->GetComponentLocation() - From).GetSafeNormal(), Diff = C->GetPhysicsLinearVelocity() / 100 - State.Vel; C->AddImpulse((Off + FVector(0, 0, 0.25)) * 260, NAME_None, true); Q.AddIgnoredComponent(C);
		if (const double Fast = -FVector::DotProduct(Diff, Off); Fast > 2) { State.Vel += Diff * 0.05; Shake = FMath::Max(Shake, FMath::Min(0.6, Fast * 0.05)); }
	}
	if (static const bool bOld = FParse::Param(FCommandLine::Get(), TEXT("AltOldHull")); Gun() && !bCrashed && !bOld) StayOut(Dt); else { SafeM = State.Pos; Wedged = 0; }
	SetActorLocationAndRotation(State.Pos * 100, State.Rot);
}

void AAltDrone::StayOut(float Dt)
{
	const FCollisionObjectQueryParams Solid(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic) | ECC_TO_BITFIELD(ALT_CLIFF)); const FCollisionQueryParams Q(TEXT("StayOut"), true, this); FHitResult H; const FVector Now = State.Pos * 100, Safe = SafeM * 100;
	const bool bBehind = FVector::DistSquared(Now, Safe) > 1 && GetWorld()->LineTraceSingleByObjectType(H, Safe, Now, Solid, Q);
	if (!bBehind && !GetWorld()->OverlapAnyTestByObjectType(Now, State.Rot, Solid, FCollisionShape::MakeBox(FVector(82, 84, 24)), Q)) { SafeM = State.Pos; Wedged = 0; return; }
	if (!bBehind && (Wedged += Dt) < 0.3f) return; // a brush against a wall sorts itself out
	State.Pos = SafeM; State.Vel *= 0.2; Wedged = 0;
}

void AAltDrone::HitRock(const FHitResult& Hit)
{
	const FVector N = Hit.ImpactNormal; const double Into = -FVector::DotProduct(State.Vel, N);
	State.Pos = (Hit.bStartPenetrating ? Hit.TraceStart + Hit.Normal * (Hit.PenetrationDepth + 2) : Hit.Location + N * 2) / 100;
	if (Into > (Gun() ? 13 : 9) || !Gun() && Hit.bStartPenetrating && Into > 4)
	{
		Damage.Motor = 1; UE_LOG(LogAlt, Display, TEXT("Crash at %.1f m/s into %s"), Into, *GetNameSafe(Hit.GetActor())); Crash(Into, Hit.ImpactPoint / 100, N, 2.6); return;
	}
	if (Into <= 0) return;
	if (Gun())
	{
		// the ducts are bumpers: a slow touch only nudges the drone back, a faster one costs something
		State.Vel += N * Into * 1.25; if (Into > 3) { const double Side = State.Rot.UnrotateVector(Hit.ImpactPoint - Hit.Location).Y, Cost = (Into - 3) * 0.045 * ScrapeFactor; double& W = Side < 0 ? Damage.LeftWing : Damage.RightWing; W = FMath::Min(1.0, W + Cost); Shake = FMath::Max(Shake, 0.4); if (Damage.Total() >= 1) Crash(Into, Hit.ImpactPoint / 100, N, 1.8); }
		return;
	}
	// a scrape: bounce off, lose speed, hurt the wing that touched
	State.Vel += N * Into * 1.35; State.Vel *= 0.94;
	const double Side = State.Rot.UnrotateVector(Hit.ImpactPoint - Hit.Location).Y, Cost = (0.04 + Into * 0.035) * ScrapeFactor;
	(Side < 0 ? Damage.LeftWing : Damage.RightWing) += Cost;
	Damage.LeftWing = FMath::Min(Damage.LeftWing, 1.0); Damage.RightWing = FMath::Min(Damage.RightWing, 1.0);
	State.P += (Side < 0 ? 1 : -1) * Into * 0.12; Shake = FMath::Max(Shake, 0.5);
	Skim.Break();
	if (Damage.Total() >= 1) Crash(Into, Hit.ImpactPoint / 100, N, 1.8);
}

void AAltDrone::UpdateSurfaces(float Dt)
{
	if (Gun()) { PoseGun(Dt); return; }
	// Unreal pitch lifts the +X edge of a part. The flap trails behind its hinge, so positive pitch lowers it.
	for (auto& [Name, Part] : Parts)
	{
		const FString N = Name.ToString();
		if (N.Contains(TEXT("Elevon")))
		{
			const double Side = N.Contains(TEXT("_L_")) ? -1 : 1;
			Turn(Part, N, FRotator(-22 * State.Elevator - 18 * Side * State.Aileron, 0, 0));
		}
	}
	PropAngle = FMath::Fmod(PropAngle + (bCrashed ? 0 : 900 + 5200 * Controls.Throttle * PowerAvailable) * Dt, 360.0);
	Turn(Parts["UAV_Propeller"], TEXT("UAV_Propeller"), FRotator(0, 0, PropAngle));
}

void AAltDrone::NextCamera()
{
	CameraMode = EAltCamera((uint8(CameraMode) + 1) % 3); bCamReady = false;
	Parts["UAV_Airframe"]->SetOwnerNoSee(false);
}

FVector AAltDrone::FarFrom(const FVector& Focus) const
{
	const FVector Fwd = State.Vel.GetSafeNormal2D(); const FVector Rt(-Fwd.Y, Fwd.X, 0);
	return Focus + Fwd * 9000 + Rt * 1800 + FVector(0, 0, 500);
}

void AAltDrone::UpdateCamera(float Dt)
{
	const FVector Here = GetActorLocation(); const FVector Fwd = State.Rot.GetForwardVector();
	const double Fast = FMath::Clamp((State.Airspeed - 25) / 50, 0.0, 1.0);
	FVector To; FQuat Look; double Fov = 80;
	if (bCrashed)
	{
		// stand back from the wreck on the side the wind blows from, so the smoke drifts away from the view
		const FVector Side = (FVector(-0.75, -0.65, 0) - HitNormal * FVector::DotProduct(FVector(-0.75, -0.65, 0), HitNormal)).GetSafeNormal(), From = (HitAt + HitNormal * 1.5) * 100; To = (HitAt + HitNormal * 13 + Side * 7 + FVector(0, 0, 4)) * 100; Fov = 62;
		FHitResult Hit; FCollisionQueryParams Q(TEXT("Cam"), true, this); if (GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(40), Q)) To = Hit.Location;
		if (!bCamReady) { CamPos = To; bCamReady = true; } CamPos = FMath::VInterpTo(CamPos, To, Dt, 1.6); Look = ((HitAt + HitNormal) * 100 - CamPos).ToOrientationQuat(); CamRot = FMath::QInterpTo(CamRot, Look, Dt, 7);
	}
	else if (Gun() && CameraMode != EAltCamera::Cinematic) { GunCamera(Dt, To, Look, Fov); CamPos = To; CamRot = Look; bCamReady = true; }
	else if (CameraMode == EAltCamera::Nose)
	{
		To = Here + State.Rot.RotateVector(FVector(215, 0, 6)); Look = State.Rot; Fov = 95; CamPos = To; CamRot = Look; bCamReady = true;
	}
	else if (CameraMode == EAltCamera::Cinematic)
	{
		if (!bCamReady || FVector::Dist(CinePos, Here) > 16000) { CinePos = FarFrom(Here); bCamReady = true; }
		const double D = FVector::Dist(CinePos, Here); CamPos = CinePos; CamRot = (Here - CinePos).ToOrientationQuat(); Fov = FMath::Clamp(FMath::RadiansToDegrees(2 * FMath::Atan(700 / FMath::Max(D, 1.0))), 9.0, 60.0);
	}
	else
	{
		// follow the flight path, lean a little with the bank, and lag so speed can be felt
		const FVector Path = (State.Vel.GetSafeNormal() * 0.65 + Fwd * 0.35).GetSafeNormal();
		const FVector Up = (FVector::UpVector * 0.72 + State.Rot.GetUpVector() * 0.28).GetSafeNormal();
		To = Here - Path * (820 + 260 * Fast) + Up * 210; Look = FRotationMatrix::MakeFromXZ(Here + Path * 1400 - To, Up).ToQuat(); Fov = 74 + 14 * Fast;
		if (!bCamReady) { CamPos = To; CamRot = Look; bCamReady = true; }
		CamPos += State.Vel * 100 * Dt * (bCrashed ? 0 : 1);
		CamPos = FMath::VInterpTo(CamPos, To, Dt, 7); CamRot = FMath::QInterpTo(CamRot, Look, Dt, 6);
		FHitResult Hit; FCollisionQueryParams Q(TEXT("Cam"), true, this);
		if (GetWorld()->SweepSingleByChannel(Hit, Here, CamPos, FQuat::Identity, ECC_WorldDynamic, FCollisionShape::MakeSphere(30), Q)) CamPos = Hit.Location;
	}
	Shake = FMath::FInterpTo(Shake, 0.0, Dt, 2.5);
	const double T = GetWorld()->GetTimeSeconds(), Am = Shake * 25 + (State.bStalled && !bCrashed ? 5 : 0);
	const FVector J(0, Am * FMath::PerlinNoise1D(T * 17), Am * FMath::PerlinNoise1D(T * 19 + 40));
	const FRotator Tilt(Shake * 1.6 * FMath::PerlinNoise1D(T * 21 + 7), Shake * 1.3 * FMath::PerlinNoise1D(T * 18 + 80), Shake * 2.4 * FMath::PerlinNoise1D(T * 15 + 130));
	Camera->SetWorldLocationAndRotation(CamPos + CamRot.RotateVector(J), CamRot * Tilt.Quaternion()); Camera->SetFieldOfView(Fov);
}

void AAltDrone::Push(const FVector& DeltaV, const FVector& Spin)
{
	if (bCrashed) return;
	State.Vel += DeltaV; State.P += Spin.X; State.Q += Spin.Y; State.R += Spin.Z; Shake = FMath::Clamp(Shake + DeltaV.Size() / 25, 0.0, 1.5);
}

// Steady wind plus gusts. Air that meets a rock face ahead is forced up it; behind a face it sinks and tumbles.
void AAltDrone::SenseAir(float Dt)
{
	const FVector Dir = BaseWind.GetSafeNormal(), Here = GetActorLocation(); const double T = GetWorld()->GetTimeSeconds(), Speed = BaseWind.Size() * (bIndoors ? 0.06 : 1);
	FHitResult Hit; FCollisionQueryParams Q(TEXT("Air"), false, this); double Up = 0, Down = 0;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Here, Here + Dir * 22000, ECC_WorldStatic, Q)) Up = 1 - Hit.Time;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Here, Here - Dir * 30000, ECC_WorldStatic, Q)) Down = 1 - Hit.Time;
	Ridge = FMath::FInterpTo(Ridge, Up, Dt, 1.6); Lee = FMath::FInterpTo(Lee, Down, Dt, 1.6);
	auto N = [T](double F, double O) { return double(FMath::PerlinNoise1D(T * F + O)); };
	const double Rough = Speed * (Gusts + 0.55 * Lee); const FVector Gust(Rough * (N(0.7, 3) + 0.6 * N(2.3, 9)), Rough * (N(0.8, 21) + 0.6 * N(2.1, 33)), Rough * 0.6 * (N(1.0, 47) + 0.6 * N(2.7, 55)));
	Wind = BaseWind * (bIndoors ? 0.05 : 1 - 0.5 * Lee) + Gust + FVector(0, 0, Speed * (0.75 * Ridge - 0.45 * Lee));
}

// How much rock stands between the drone and the antenna: trace from both ends and measure the gap.
void AAltDrone::SenseRadio(float Dt)
{
	const FVector A = GetActorLocation(), B = HomeM * 100 + FVector(0, 0, 1500);
	if ((RadioClock -= Dt) <= 0)
	{
		RadioClock = 0.1; RockBetweenM = 0; FHitResult F, R; FCollisionQueryParams Q(TEXT("Radio"), false, this);
		if (GetWorld()->LineTraceSingleByChannel(F, A, B, ECC_WorldStatic, Q) && GetWorld()->LineTraceSingleByChannel(R, B, A, ECC_WorldStatic, Q)) RockBetweenM = FMath::Max(0.0, FVector::Dist(A, B) - F.Distance - R.Distance) / 100;
	}
	Signal.Step(Dt, FVector::Dist(A, B) / 100, bIndoors ? FMath::Min(RockBetweenM, 60.0) : RockBetweenM);
}

// Eight feelers around the airframe, two each frame, give the distance to the nearest rock.
void AAltDrone::SenseRock(float Dt)
{
	const FVector Here = GetActorLocation(); FHitResult Hit; FCollisionQueryParams Q(TEXT("Feel"), false, this);
	for (int32 I = 0; I < 2; ++I, Probe = (Probe + 1) % 8)
	{
		const double A = Probe * PI / 4; const FVector Dir = State.Rot.RotateVector(FVector(0.25, FMath::Cos(A), FMath::Sin(A)).GetSafeNormal());
		ProbeM[Probe] = GetWorld()->LineTraceSingleByChannel(Hit, Here, Here + Dir * 3000, ECC_WorldStatic, Q) ? Hit.Distance / 100 : 999;
	}
	ClearanceM = 999; for (const double X : ProbeM) ClearanceM = FMath::Min(ClearanceM, X);
	if (Gun()) { bTerrainAhead = false; return; } // it can stop, so it needs no pull-up call and earns no skim points
	bTerrainAhead = GetWorld()->SweepSingleByChannel(Hit, Here, Here + State.Vel * 100 * 2.2, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(120), Q) && -FVector::DotProduct(State.Vel, Hit.ImpactNormal) > 12;
	Skim.Step(Dt, ClearanceM, State.Airspeed);
}

// Fly toward a point on assisted controls. Twice a second it looks up to 1.3 km along eleven headings, works out how steeply
// each would have to climb to clear the ground, and takes the cheapest one it can actually fly.
void AAltDrone::Steer(const FVector& ToM, double Thr)
{
	if (Gun()) { SteerGun(ToM, Thr); return; }
	const FVector To = ToM - State.Pos, Here = GetActorLocation(); const double Dist = To.Size2D(), Goal = FMath::Atan2(To.Y, To.X), Now = FMath::Atan2(State.Vel.Y, State.Vel.X), T = GetWorld()->GetTimeSeconds();
	FCollisionQueryParams Q(TEXT("Steer"), false, this); FHitResult H;
	if (T >= PlanAt || T < PlanAt - 2)
	{
		PlanAt = T + 0.5; double Best = 1e9; const double Reach = FMath::Min(Dist, 1300.0);
		for (int32 K = -5; K <= 5; ++K)
		{
			const double A = Goal + K * 0.26; const FVector D(FMath::Cos(A), FMath::Sin(A), 0); double Need = -1;
			for (double S = 45; S < Reach; S *= 1.32)
			{
				// tops of rock near this point, ignoring islands that hang well above the path
				const FVector P = State.Pos + D * S; const double Roof = State.Pos.Z + 130 + S * 0.3; if (!GetWorld()->SweepSingleByChannel(H, FVector(P.X, P.Y, Roof) * 100, FVector(P.X, P.Y, State.Pos.Z - 500) * 100, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(1800), Q)) continue;
				const double Clear = FMath::Min(38.0, S * 0.25), Top = H.bStartPenetrating ? Roof + 60 : H.ImpactPoint.Z / 100; Need = FMath::Max(Need, FMath::Atan2(Top + Clear - State.Pos.Z, S));
			}
			const double Turn = FMath::Abs(FMath::FindDeltaAngleRadians(Now, A)), Cost = FMath::Abs(K) * 0.26 + Turn * 0.35 + FMath::Max(0.0, Need) * 1.2 + FMath::Max(0.0, Need - 0.30) * 22;
			if (Cost < Best) { Best = Cost; PlanHeading = A; PlanClimb = Need; }
		}
	}
	double Err = FMath::FindDeltaAngleRadians(Now, PlanHeading), Climb = FMath::Max(FMath::Atan2(To.Z, FMath::Max(Dist, 30.0)), PlanClimb);
	// last line of defence: something solid within four seconds
	const FVector Fwd = State.Vel.GetSafeNormal(), Rt = FVector(-Fwd.Y, Fwd.X, 0).GetSafeNormal(); auto Free = [&](const FVector& D, double M) { return GetWorld()->SweepSingleByChannel(H, Here, Here + D.GetSafeNormal() * M * 100, FQuat::Identity, ECC_WorldDynamic, FCollisionShape::MakeSphere(700), Q) ? double(H.Time) : 1.0; };
	const double Look = FMath::Min(State.Vel.Size() * 4, To.Size() + 10); if (Free(Fwd, Look) < 1) { const double L = Free(Fwd - Rt + FVector(0, 0, 0.25), Look), R = Free(Fwd + Rt + FVector(0, 0, 0.25), Look), U = Free(Fwd + FVector(0, 0, 0.5), Look); Climb = 0.62; if (U < 1 || FMath::Max(L, R) > U) Err = R > L ? 0.9 : -0.9; }
	else
	{
		// clear ahead, but a banked wing flies a curve: look along it too, and level out and climb if there is rock on the inside
		const double Rate = 9.81 * FMath::Tan(FMath::Clamp(State.Bank(), -1.1, 1.1)) / FMath::Max(State.Vel.Size(), 20.0);
		for (double Ahead : { 1.0, 2.0 }) if (Free(Fwd + Rt * FMath::Tan(FMath::Clamp(Rate * Ahead, -1.2, 1.2)), State.Vel.Size() * (Ahead + 1)) < 1) { Climb = 0.62; Err = -0.5 * FMath::Sign(Rate); break; }
	}
	Controls.bAssisted = true; Controls.Roll = FMath::Clamp(Err * 1.5, -0.95, 0.95); Controls.Yaw = 0; Controls.Pitch = FMath::Clamp(Climb / 0.62, -0.75, State.Airspeed < 24 ? 0.25 : 1.0); Controls.Throttle = FMath::Clamp(Thr + (State.Airspeed < 32 ? 0.4 : 0) + FMath::Max(0.0, Climb) * 0.9, 0.0, 1.0);
}

void AAltDrone::HideModel(bool bHide) { bHidden = bHide; ShowCraft(); }
UStaticMesh* AAltDrone::PartMesh(FName N) const { const TObjectPtr<UStaticMeshComponent>* C = Parts.Find(N); if (!C) C = GunParts.Find(N); return C ? (*C)->GetStaticMesh() : nullptr; }

// The last five seconds again, a little slowed, from a camera that flies close beside the drone and stops short to watch it hit.
void AAltDrone::StartReplay()
{
	if (Tape.Num() < 30) { bReplayed = true; return; }
	bReplay = true; bReplayHit = bEyeHeld = false; HideModel(false); PlayAt = FMath::Max(0, Tape.Num() - 60 * 5); double Best = -1; FCollisionQueryParams Q(TEXT("Replay"), false, this);
	// pick the side with the most open air over the whole run; x is ahead, y to the right, z up, in metres
	for (const FVector& O : { FVector(3.0, 7.5, 1.6), FVector(3.0, -7.5, 1.6), FVector(-6.5, 3.5, 2.6), FVector(-6.5, -3.5, 2.6) })
	{
		double Open = 0; for (int32 I = int32(PlayAt); I < Tape.Num(); I += 12) { const FVector F = Tape[I].Q.GetForwardVector().GetSafeNormal2D(), E = Tape[I].P + F * O.X + FVector(-F.Y, F.X, 0) * O.Y + FVector(0, 0, O.Z); FHitResult H; Open += GetWorld()->SweepSingleByChannel(H, Tape[I].P * 100, E * 100, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(40), Q) ? H.Time * 0.5 : 1; }
		if (Open > Best) { Best = Open; ReplaySide = O; }
	}
	ReplayEye = FVector::ZeroVector;
}
void AAltDrone::Replay(float Dt)
{
	PlayAt += Dt * 60 * 0.6; if (PlayAt >= Tape.Num() + 110) { bReplay = false; bReplayed = true; CamPos = ReplayEye * 100; CamRot = Camera->GetComponentQuat(); bCamReady = true; return; }
	const int32 I = FMath::Min(int32(PlayAt), Tape.Num() - 1), J = FMath::Min(I + 1, Tape.Num() - 1); const double A = PlayAt < Tape.Num() - 1 ? PlayAt - I : 0; const FFrame& F = Tape[I]; const FVector P = FMath::Lerp(F.P, Tape[J].P, A); const FQuat R = FQuat::Slerp(F.Q, Tape[J].Q, A);
	SetActorLocationAndRotation(P * 100, R); State.Elevator = F.E; State.Aileron = F.A; Controls.Throttle = F.T; UpdateSurfaces(Dt);
	if (!bReplayHit && PlayAt >= Tape.Num() - 1) { bReplayHit = true; OnReplayHit.Broadcast(); }
	// the camera leaves the drone's side half a second before the hit
	if (!bEyeHeld)
	{
		const FVector Fw = R.GetForwardVector().GetSafeNormal2D(), Want = P + Fw * ReplaySide.X + FVector(-Fw.Y, Fw.X, 0) * ReplaySide.Y + FVector(0, 0, ReplaySide.Z); FVector To = ReplayEye.IsZero() ? Want : FMath::VInterpTo(ReplayEye + (P - ReplaySeen), Want, Dt, 3.0);
		FHitResult H; FCollisionQueryParams Q(TEXT("Replay"), false, this); if (GetWorld()->SweepSingleByChannel(H, P * 100, To * 100, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(35), Q)) To = H.Location / 100; ReplayEye = To; if (PlayAt > Tape.Num() - 24) bEyeHeld = true;
	}
	ReplaySeen = P; const FVector Look = FMath::Lerp(P, HitAt, FMath::Clamp((PlayAt - Tape.Num() + 6) / 12.0, 0.0, 1.0)); Shake = FMath::FInterpTo(Shake, 0.0, Dt, 1.8); const double T = GetWorld()->GetTimeSeconds(), S = bReplayHit ? Shake : 0; const FVector To = Look - ReplayEye;
	Camera->SetWorldLocationAndRotation(ReplayEye * 100 + FVector(0, S * 14 * FMath::PerlinNoise1D(T * 17), S * 14 * FMath::PerlinNoise1D(T * 19 + 40)), (To.IsNearlyZero() ? R : To.ToOrientationQuat()) * FRotator(S * 1.1 * FMath::PerlinNoise1D(T * 21), S * FMath::PerlinNoise1D(T * 18 + 9), 0).Quaternion());
	Camera->SetFieldOfView(FMath::Clamp(FMath::RadiansToDegrees(2 * FMath::Atan(4.6 / FMath::Max(To.Size(), 1.0))), 22.0, 68.0));
}

// ---------------------------------------------------------------- the gun drone
void AAltDrone::Crash(double Into, const FVector& At, const FVector& N, double Jolt_)
{
	bCrashed = true; bGoingHome = bTrigger = false; HitAt = At; HitNormal = N; HitPose = FTransform(State.Rot, State.Pos * 100); Shake = Jolt_; CrashSpeed = State.Vel.Size(); Skim.Break(); SetNightVision(false); OnCrashed.Broadcast(Into);
}
void AAltDrone::ShowCraft()
{
	const bool bGun = Gun(); for (auto& [N, P] : Parts) P->SetVisibility(!bHidden && !bGun); for (auto& [N, P] : GunParts) P->SetVisibility(!bHidden && bGun); for (UStaticMeshComponent* P : Pods) P->SetVisibility(!bHidden && bGun);
}
// Change aircraft in the air. The rotor drone keeps the speed it is given and brakes; the wing is let go fast enough to fly.
void AAltDrone::SetCraft(EAltCraft C, bool bMoving)
{
	if (Craft == C) return; Craft = C; Tape.Reset(); State.P = State.Q = State.R = 0; State.PitchTrim = 0; State.Elevator = State.Aileron = State.Rudder = 0; bTrigger = bMouseFly = false; const FVector F = State.Rot.GetForwardVector();
	if (Gun()) { AimYaw = FMath::Atan2(F.Y, F.X); AimPitch = FMath::Clamp(FMath::Asin(FMath::Clamp(F.Z, -1.0, 1.0)), -0.5, 0.3); State.Thrust = Rotors.Mass * 9.8; Lever = FAltRotorControls(); Lever.YawTo = AimYaw; State.Rot = FRotator(0, FMath::RadiansToDegrees(AimYaw), 0).Quaternion(); State.Vel = State.Vel.GetClampedToMaxSize(26); }
	else { const FVector D = FRotator(6, FMath::RadiansToDegrees(AimYaw), 0).Vector(); State.Rot = FRotator(6, FMath::RadiansToDegrees(AimYaw), 0).Quaternion(); if (bMoving) State.Vel = D * FMath::Max(42.0, State.Vel.Size()); Controls = FAltControls{ 0, 0, 0, 0.85, Controls.bAssisted }; }
	if (bMoving) Shake = FMath::Max(Shake, 0.35); ShowCraft();
}
void AAltDrone::SetNightVision(bool bOn)
{
	bNightVision = bOn; FPostProcessSettings& S = Camera->PostProcessSettings; if (Tube) for (FWeightedBlendable& B : S.WeightedBlendables.Array) if (B.Object == Tube) B.Weight = bOn ? 1 : 0;
	// the tube amplifies what little light there is, and blooms around anything bright
	S.bOverride_AutoExposureBias = S.bOverride_BloomIntensity = S.bOverride_AutoExposureMinBrightness = S.bOverride_VignetteIntensity = bOn; S.AutoExposureBias = 0.15f; S.BloomIntensity = 1.0f; S.AutoExposureMinBrightness = -1.5f; S.VignetteIntensity = 0;
}
void AAltDrone::Hurt(double Amount, const FVector& Away)
{
	if (bCrashed || Amount <= 0) return; const double Side = -State.Rot.UnrotateVector(Away).Y; double& W = Side < 0 ? Damage.LeftWing : Damage.RightWing; W = FMath::Min(1.0, W + Amount * ScrapeFactor); Damage.Motor = FMath::Min(1.0, Damage.Motor + Amount * 0.3 * ScrapeFactor);
	if (Damage.Total() >= 1) Crash(State.Vel.Size(), State.Pos, FVector::UpVector, 2.2);
}
void AAltDrone::AimAt(const FVector& P) { const FVector D = P - (State.Pos + FVector(0, 0, 0.4)); AimYaw = FMath::Atan2(D.Y, D.X); AimPitch = FMath::Clamp(FMath::Atan2(D.Z, D.Size2D()), -1.25, 0.85); AimAtM = P; bAimHeld = true; }

// Mouse or right stick aims; the drone turns to follow. Everything else moves it.
void AAltDrone::ReadGun(APlayerController* PC, float Dt)
{
	using namespace AltInput; const FAltTuning& T = Tuning(); const double Flip = T.bInvertPitch ? -1 : 1, Slow = bZoom ? 0.45 : 1, MouseScale = 0.036 * FMath::Clamp(double(T.Mouse), 0.2, 2.0);
	const double F = FMath::Clamp(Pair(PC, EAltAct::Forward, EAltAct::Back) + Stick(PC, EKeys::Gamepad_LeftY, 0.35), -1.0, 1.0), R = FMath::Clamp(Pair(PC, EAltAct::SlideRight, EAltAct::SlideLeft) + Stick(PC, EKeys::Gamepad_LeftX, 0.35), -1.0, 1.0), U = Pair(PC, EAltAct::Up, EAltAct::Down);
	Lever.Forward = FMath::FInterpTo(Lever.Forward, F, Dt, 9.0); Lever.Right = FMath::FInterpTo(Lever.Right, R, Dt, 9.0); Lever.Up = FMath::FInterpTo(Lever.Up, U, Dt, 7.0);
	float Mx = 0, My = 0; PC->GetInputMouseDelta(Mx, My);
	AimYaw += (Mx * MouseScale + (Stick(PC, EKeys::Gamepad_RightX, 0.35) * 2.1 * T.Pad + Pair(PC, EAltAct::AimRight, EAltAct::AimLeft) * 1.3) * Dt) * Slow;
	AimPitch += (My * MouseScale * Flip + (Stick(PC, EKeys::Gamepad_RightY, 0.35) * 1.5 * T.Pad * Flip + Pair(PC, EAltAct::AimUp, EAltAct::AimDown) * 0.9) * Dt) * Slow;
	AimYaw = FMath::UnwindRadians(AimYaw); AimPitch = FMath::Clamp(AimPitch, -1.25, 0.85); bAimHeld = false;
	bTrigger = Down(PC, EAltAct::Fire); bZoom = Down(PC, EAltAct::Zoom); if (Hit(PC, EAltAct::Rocket)) bLaunch = true;
}
static void TurnGun(UStaticMeshComponent* C, const FString& N, const FRotator& R, const FVector& Slide = FVector::ZeroVector) { const FVector H = GunHinge(N); C->SetRelativeLocationAndRotation(H - R.RotateVector(H) + R.RotateVector(Slide), R); }
// Turn the propellers, and point both guns and the camera at whatever the pilot is looking at.
void AAltDrone::PoseGun(float Dt)
{
	Spool = FMath::FInterpTo(Spool, bCrashed ? 0 : 1300 + 3400 * Controls.Throttle, Dt, 4); PropAngle = FMath::Fmod(PropAngle + Spool * Dt, 360.0);
	for (auto& [Name, Part] : GunParts)
	{
		const FString N = Name.ToString(); if (N.Contains(TEXT("Propeller"))) { TurnGun(Part, N, FRotator(0, (N.EndsWith(TEXT("FL")) || N.EndsWith(TEXT("RR")) ? 1 : -1) * PropAngle, 0)); continue; }
		const bool bGunPart = N.Contains(TEXT("Gun_")); if (!bGunPart && N != TEXT("GD_Camera")) continue; const FVector H = GunHinge(N) + (bGunPart ? FVector(0, 0, -9) : FVector::ZeroVector), To = State.Rot.UnrotateVector(AimAtM * 100 - GetActorLocation()) - H; FRotator R = To.Rotation(); R.Yaw = FMath::Clamp(R.Yaw, -38.0, 38.0); R.Pitch = FMath::Clamp(R.Pitch, -68.0, 32.0); R.Roll = 0;
		if (!bGunPart) { TurnGun(Part, N, R); continue; } const int32 S = N.EndsWith(TEXT("R")) ? 1 : 0; GunPose[S] = FMath::RInterpTo(GunPose[S], R, Dt, 16); Recoil[S] = FMath::FInterpTo(Recoil[S], 0.0, Dt, 26); TurnGun(Part, N, GunPose[S], FVector(-3.6 * Recoil[S], 0, 0));
	}
}
void AAltDrone::Barrel(int32 S, FVector& At, FVector& D) const { S &= 1; const FVector H(50.5, S ? 31.5 : -31.5, -44); At = (GetActorLocation() + State.Rot.RotateVector(H + GunPose[S].RotateVector(FVector(64, 0, -9)))) / 100; const FVector Line = State.Rot.RotateVector(GunPose[S].Vector()), To = (AimAtM - At).GetSafeNormal(); D = FVector::DotProduct(Line, To) > 0.985 ? To : Line; }
void AAltDrone::TubeEnd(int32 T, FVector& At, FVector& D) const { const FVector Off(T % 2 ? 49 : 49, (T % 2 ? 41 : -41) + (T / 2 % 2 ? 5.3 : -5.3), -29 + (T / 4 ? 5.3 : -5.3)); At = (GetActorLocation() + State.Rot.RotateVector(Off)) / 100; D = State.Rot.GetForwardVector(); }

// Over the shoulder, or through the chin camera. The view turns with the pilot's eye, not with the drone, so leaning into a move does not swing the picture.
void AAltDrone::GunCamera(float Dt, FVector& To, FQuat& Look, double& Fov)
{
	const FVector Here = GetActorLocation(); Look = FRotator(FMath::RadiansToDegrees(AimPitch), FMath::RadiansToDegrees(AimYaw), 0).Quaternion(); const FVector F = Look.GetForwardVector(); FHitResult H; FCollisionQueryParams Q(TEXT("GunCam"), true, this); ZoomIn = FMath::FInterpTo(ZoomIn, bZoom ? 1.0 : 0.0, Dt, 9);
	if (CameraMode == EAltCamera::Nose) { To = Here + State.Rot.RotateVector(FVector(94, 0, -26)) + F * 22; Fov = FMath::Lerp(84.0, 26.0, ZoomIn); }
	else
	{
		const FVector Pivot = Here + FVector(0, 0, 78); To = Pivot - F * FMath::Lerp(470.0, 330.0, ZoomIn) + Look.GetUpVector() * 62; if (GetWorld()->SweepSingleByChannel(H, Pivot, To, FQuat::Identity, ECC_WorldDynamic, FCollisionShape::MakeSphere(22), Q)) To = H.Location; Fov = FMath::Lerp(80.0, 38.0, ZoomIn);
		const FVector Lag = To - Here; if (bCamReady && FVector::Dist(CamPos, Here + Lag) < 2500) { CamVel = FMath::VInterpTo(CamVel, State.Vel * -100 * 0.05, Dt, 5); To += CamVel.GetClampedToMaxSize(90); }
	}
	if (bAimHeld) return; const double Skip = FVector::Dist(To, Here) + 130; AimAtM = (GetWorld()->LineTraceSingleByChannel(H, To + F * (CameraMode == EAltCamera::Nose ? 60 : Skip), To + F * 90000, ECC_WorldDynamic, Q) ? H.ImpactPoint : FVector(To + F * 90000)) / 100;
}

// Autopilot for the rotor drone: look along the way, go over what is in it, then slow down and stop at the point.
void AAltDrone::SteerGun(const FVector& ToM, double Thr)
{
	const FVector To = ToM - State.Pos, Here = GetActorLocation(); const double Flat = To.Size2D(); FCollisionQueryParams Q(TEXT("SteerGun"), false, this); FHitResult H; const FVector Dir = To.GetSafeNormal2D(); double Climb = FMath::Clamp(To.Z * 0.25, -1.0, 1.0), Go = FMath::Clamp(Flat / 28, 0.0, 1.0) * FMath::Clamp(Thr * 1.4, 0.3, 1.0);
	if (bTight) Go = FMath::Clamp(Flat / 16, 0.0, 1.0) * 0.42; else if (Flat > 6) { const double Look = FMath::Clamp(State.Vel.Size() * 3.0 + 20, 25.0, 90.0); if (GetWorld()->SweepSingleByChannel(H, Here, Here + (Dir * Look + FVector(0, 0, State.Vel.Z * 0.6)) * 100, FQuat::Identity, ECC_WorldDynamic, FCollisionShape::MakeSphere(260), Q)) { Climb = 1; Go *= FMath::Clamp(H.Time * 1.5 - 0.25, -0.2, 1.0); } else if (To.Z < 0 && GetWorld()->LineTraceSingleByChannel(H, Here, Here - FVector(0, 0, 1800), ECC_WorldStatic, Q) && Flat > 25) Climb = FMath::Max(Climb, 0.15); AimYaw = FMath::Atan2(Dir.Y, Dir.X); }
	const FVector F(FMath::Cos(State.Rot.Rotator().Yaw * PI / 180), FMath::Sin(State.Rot.Rotator().Yaw * PI / 180), 0), R(-F.Y, F.X, 0); Lever.Forward = FMath::Clamp(FVector::DotProduct(Dir, F) * Go, -1.0, 1.0); Lever.Right = FMath::Clamp(FVector::DotProduct(Dir, R) * Go, -1.0, 1.0); Lever.Up = Climb; Controls.bAssisted = true;
}
