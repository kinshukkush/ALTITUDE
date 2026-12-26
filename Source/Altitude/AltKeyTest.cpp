#include "AltGameMode.h"
#include "AltArms.h"
#include "AltDrone.h"
#include "AltFort.h"
#include "AltInput.h"
#include "AltSave.h"
#include "AltMenu.h"
#include "Altitude.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"

// Presses real keys: events go in where the keyboard and gamepad drivers put them, so focus, menus and pause are tested too.
static void Press(const FKey& K, bool bDown)
{
	FSlateApplication& A = FSlateApplication::Get();
	if (K.IsGamepadKey()) { const FPlatformUserId U = FPlatformMisc::GetPlatformUserForUserIndex(0); const FInputDeviceId D = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(); if (bDown) A.OnControllerButtonPressed(K.GetFName(), U, D, false); else A.OnControllerButtonReleased(K.GetFName(), U, D, false); return; }
	const uint32 *Key = nullptr, *Char = nullptr; FInputKeyManager::Get().GetCodesFromKey(K, Key, Char); const FKeyEvent E(K, FModifierKeysState(), A.GetUserIndexForKeyboard(), false, Char ? *Char : 0, Key ? *Key : 0); if (bDown) A.ProcessKeyDownEvent(E); else A.ProcessKeyUpEvent(E);
}
static void Push(const FName& Axis, float V) { FSlateApplication::Get().OnControllerAnalog(Axis, FPlatformMisc::GetPlatformUserForUserIndex(0), IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), V); }

// One thing to try: a key or button from the table, or a push of the mouse or a stick, and what the drone looked like before it.
struct AAltGameMode::FAltTry
{
	EAltAct Act = EAltAct::Count; FKey Key; FName Axis; float By = 0; FVector2D Mouse = FVector2D::ZeroVector; FString Name;
	double Bank = 0, Climb = 0, Rudder = 0, Slip = 0, Throttle = 0, Yaw = 0, Pitch = 0; FVector At, Vel; int32 Shots = 0, Rockets = 0; EAltCamera Cam = EAltCamera::Chase; bool bAssist = true, bNight = false, bLamp = false, bPod = false; EAltCraft Craft = EAltCraft::Wing; double Time = 0;
};
TArray<AAltGameMode::FAltTry> AAltGameMode::Tries() const
{
	TArray<FAltTry> L; const bool bGun = Drone->Gun();
	for (int32 I = 0; I < int32(EAltAct::Count); ++I) { const EAltAct A = EAltAct(I); const FAltBind& B = AltInput::Of(A); if (A == EAltAct::Skip || B.For == (bGun ? EAltFor::Wing : EAltFor::Gun)) continue; for (const FKey& K : { B.Key, B.Alt, B.Pad }) if (K.IsValid()) { FAltTry T; T.Act = A; T.Key = K; T.Name = FString(B.Name) + TEXT(" | ") + (K.IsGamepadKey() ? TEXT("pad ") : TEXT("")) + AltInput::Label(K); L.Add(T); } }
	auto Mouse = [&](const TCHAR* N, float X, float Y, EAltAct A) { FAltTry T; T.Mouse = FVector2D(X, Y); T.Act = A; T.Name = N; L.Add(T); }; auto Stick = [&](const TCHAR* N, const FName& Ax, float V, EAltAct A) { FAltTry T; T.Axis = Ax; T.By = V; T.Act = A; T.Name = N; L.Add(T); };
	Mouse(TEXT("Mouse | left"), -22, 0, bGun ? EAltAct::AimLeft : EAltAct::RollLeft); Mouse(TEXT("Mouse | right"), 22, 0, bGun ? EAltAct::AimRight : EAltAct::RollRight); Mouse(TEXT("Mouse | up"), 0, -16, bGun ? EAltAct::AimUp : EAltAct::NoseUp); Mouse(TEXT("Mouse | down"), 0, 16, bGun ? EAltAct::AimDown : EAltAct::NoseDown);
	Stick(TEXT("Right stick | left"), FGamepadKeyNames::RightAnalogX, -1, bGun ? EAltAct::AimLeft : EAltAct::RollLeft); Stick(TEXT("Right stick | right"), FGamepadKeyNames::RightAnalogX, 1, bGun ? EAltAct::AimRight : EAltAct::RollRight); Stick(TEXT("Right stick | forward"), FGamepadKeyNames::RightAnalogY, 1, bGun ? EAltAct::AimUp : EAltAct::NoseDown); Stick(TEXT("Right stick | back"), FGamepadKeyNames::RightAnalogY, -1, bGun ? EAltAct::AimDown : EAltAct::NoseUp);
	Stick(TEXT("Left stick | left"), FGamepadKeyNames::LeftAnalogX, -1, bGun ? EAltAct::SlideLeft : EAltAct::RudderLeft); Stick(TEXT("Left stick | right"), FGamepadKeyNames::LeftAnalogX, 1, bGun ? EAltAct::SlideRight : EAltAct::RudderRight); Stick(TEXT("Left stick | forward"), FGamepadKeyNames::LeftAnalogY, 1, bGun ? EAltAct::Forward : EAltAct::Faster); Stick(TEXT("Left stick | back"), FGamepadKeyNames::LeftAnalogY, -1, bGun ? EAltAct::Back : EAltAct::Slower);
	return L;
}
// Did the drone really do it? Looks at the flight itself, not at the control that was read.
bool AAltGameMode::Worked(const FAltTry& T, FString& Saw) const
{
	const FAltFlightState& S = Drone->State; const FVector F(FMath::Cos(T.Yaw), FMath::Sin(T.Yaw), 0), R(-F.Y, F.X, 0), V = S.Vel - T.Vel; auto Num = [&](double X, double Least, const TCHAR* U) { Saw = FString::Printf(TEXT("%+.1f %s"), X, U); return X > Least; }; const double Deg = 180 / PI;
	switch (T.Act)
	{
	case EAltAct::RollLeft: return Num(-(S.Bank() - T.Bank) * Deg, 8, TEXT("degrees of left bank")); case EAltAct::RollRight: return Num((S.Bank() - T.Bank) * Deg, 8, TEXT("degrees of right bank"));
	case EAltAct::NoseDown: return Num(-(S.ClimbAngle() - T.Climb) * Deg, 3, TEXT("degrees down")); case EAltAct::NoseUp: return Num((S.ClimbAngle() - T.Climb) * Deg, 3, TEXT("degrees up"));
	case EAltAct::RudderLeft: return Num(-FMath::FindDeltaAngleDegrees(T.Slip, S.Rot.Rotator().Yaw), 2, TEXT("degrees of nose left")); case EAltAct::RudderRight: return Num(FMath::FindDeltaAngleDegrees(T.Slip, S.Rot.Rotator().Yaw), 2, TEXT("degrees of nose right"));
	case EAltAct::Faster: return Num((Drone->Controls.Throttle - T.Throttle) * 100, 15, TEXT("% throttle")); case EAltAct::Slower: return Num(-(Drone->Controls.Throttle - T.Throttle) * 100, 15, TEXT("% less throttle"));
	case EAltAct::DropPod: Saw = Mission->bPodAway ? TEXT("pod away") : TEXT("pod kept"); return Mission->bPodAway == (Mission_ == EAltMission::SensorPod);
	case EAltAct::Forward: return Num(FVector::DotProduct(V, F), 2, TEXT("m/s forward")); case EAltAct::Back: return Num(-FVector::DotProduct(V, F), 2, TEXT("m/s back")); case EAltAct::SlideLeft: return Num(-FVector::DotProduct(V, R), 2, TEXT("m/s left")); case EAltAct::SlideRight: return Num(FVector::DotProduct(V, R), 2, TEXT("m/s right"));
	case EAltAct::Up: return Num(S.Pos.Z - T.At.Z, 2, TEXT("m up")); case EAltAct::Down: return Num(T.At.Z - S.Pos.Z, 2, TEXT("m down"));
	case EAltAct::AimLeft: return Num(-FMath::FindDeltaAngleRadians(T.Yaw, Drone->AimYaw) * Deg, 8, TEXT("degrees left")); case EAltAct::AimRight: return Num(FMath::FindDeltaAngleRadians(T.Yaw, Drone->AimYaw) * Deg, 8, TEXT("degrees right")); case EAltAct::AimUp: return Num((Drone->AimPitch - T.Pitch) * Deg, 5, TEXT("degrees up")); case EAltAct::AimDown: return Num(-(Drone->AimPitch - T.Pitch) * Deg, 5, TEXT("degrees down"));
	case EAltAct::Fire: return Num(Arms->Shots - T.Shots, 2, TEXT("rounds")); case EAltAct::Rocket: return Num(Arms->Launched - T.Rockets, 0, TEXT("rocket")); case EAltAct::Zoom: Saw = Drone->bZoom ? TEXT("zoomed in") : TEXT("no zoom"); return Drone->bZoom;
	case EAltAct::Camera: Saw = FString::Printf(TEXT("camera %d to %d"), int32(T.Cam), int32(Drone->CameraMode)); return Drone->CameraMode != T.Cam; case EAltAct::Assist: Saw = Drone->Controls.bAssisted ? TEXT("assisted") : TEXT("manual"); return Drone->Controls.bAssisted != T.bAssist;
	case EAltAct::NightVision: Saw = Drone->bNightVision ? TEXT("on") : TEXT("off"); return Drone->bNightVision != T.bNight; case EAltAct::Lamp: Saw = Drone->bTorch ? TEXT("on") : TEXT("off"); return Drone->bTorch != T.bLamp;
	case EAltAct::ChangeDrone: Saw = Drone->Craft != T.Craft ? TEXT("changed") : TEXT("not changed"); return (Drone->Craft != T.Craft) == (Mission_ == EAltMission::FreeFlight); case EAltAct::Restart: return Num(T.At.Z - S.Pos.Z, 8, TEXT("m back down to the start"));
	default: Saw = State == EAltState::Paused ? TEXT("paused") : TEXT("not paused"); return State == EAltState::Paused;
	}
}
// Every key and button of the table on one drone in one mission. -AltTest=keys0 to keys6 is the mission, and a g at the end takes the gun drone in free flight.
void AAltGameMode::RunKeys(float Dt)
{
	Clock += Dt; static TArray<FAltTry> L; static int32 I = 0, Bad = 0, Good = 0; static FTransform Safe; const EAltMission M = EAltMission(FMath::Clamp(FCString::Atoi(*Test.Mid(4, 1)), 0, 6)); const bool bGun = Test.EndsWith(TEXT("g")); FAltFlightState& S = Drone->State; Director->Difficulty = 0;
	auto Tell = [&](const FString& What, bool bOk, const FString& Saw) { (bOk ? Good : Bad)++; UE_LOG(LogAlt, Display, TEXT("ALTTEST %s %s | %s | %s | %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), AltMissionInfo(M).Name, Drone->Gun() ? TEXT("Gun drone") : TEXT("Delta wing"), *What, *Saw); };
	auto Tap = [](const FKey& K) { Press(K, true); Press(K, false); }; auto At = [&](int32 N, float T) { if (Stage == N && Clock > T) { ++Stage; Clock = 0; return true; } return false; }; auto Is = [&](EAltState W) { return FString::Printf(TEXT("state %d"), int32(State)); };
	if (At(0, 1.5f)) { Save->Craft = bGun; StartMission(M); Safe = FTransform(S.Rot, S.Pos * 100 + (Drone->Gun() ? FVector(0, 0, 1500) : FVector(0, 0, 9000))); L = Tries(); return; }
	if (Stage >= 1 && Stage <= 3)
	{
		FAltTry& T = L[I];
		// a fresh, calm start for each key
		if (Stage == 1) { if (Clock < 0.05f && State == EAltState::Flying) { if (Drone->Gun() != (bGun || M == EAltMission::NightRaid)) Swap(!Drone->Gun(), true); Drone->CameraMode = EAltCamera::Chase; Drone->Controls.bAssisted = true; const FVector V = S.Vel; Drone->ResetFlight(Safe); (void)V; } if (At(1, 0.45f)) { T.Bank = S.Bank(); T.Climb = S.ClimbAngle(); T.Rudder = S.Rudder; T.Slip = S.Rot.Rotator().Yaw; T.Throttle = Drone->Controls.Throttle; T.Yaw = Drone->Gun() ? Drone->AimYaw : 0; T.Pitch = Drone->AimPitch; T.At = S.Pos; T.Vel = S.Vel; T.Shots = Arms->Shots; T.Rockets = Arms->Launched; T.Cam = Drone->CameraMode; T.bAssist = Drone->Controls.bAssisted; T.bNight = Drone->bNightVision; T.bLamp = Drone->bTorch; T.Craft = Drone->Craft; T.Time = Mission->Time; if (T.Key.IsValid()) Press(T.Key, true); } return; }
		if (Stage == 2) { if (!T.Axis.IsNone()) Push(T.Axis, T.By); if (!T.Mouse.IsZero() && Clock < 0.35f) FSlateApplication::Get().OnRawMouseMove(FMath::RoundToInt(T.Mouse.X * Dt * 60), FMath::RoundToInt(T.Mouse.Y * Dt * 60)); if (!T.Mouse.IsZero() && Clock > 0.6f && Clock - Dt <= 0.6f) Shot(FString::Printf(TEXT("mouse_%d"), I)); if (At(2, 0.9f)) { FString Saw; const bool bOk = Worked(T, Saw); Tell(T.Name, bOk, Saw); if (T.Key.IsValid()) Press(T.Key, false); if (T.Act == EAltAct::Pause && State == EAltState::Paused) { Press(T.Key, true); Press(T.Key, false); } } return; }
		if (!T.Axis.IsNone()) Push(T.Axis, 0); // let go, in a frame of its own
		if (Clock > 0.2f) { if (T.Act == EAltAct::Pause) { Tell(T.Name + TEXT(" again resumes"), State == EAltState::Flying, Is(EAltState::Flying)); if (State == EAltState::Paused) Pause(false); } Clock = 0; Stage = ++I < L.Num() ? 1 : 4; } return;
	}
	// after a click beside the menu, during a crash, during its replay, and on the pages
	if (At(4, 0.3f)) Tap(EKeys::Escape); if (At(5, 0.4f)) { FSlateApplication::Get().ClearKeyboardFocus(); Tap(EKeys::Escape); } if (At(6, 0.4f)) { Tell(TEXT("Esc resumes after a click beside the menu"), State == EAltState::Flying, Is(State)); if (State == EAltState::Paused) Pause(false); }
	if (At(7, 6.0f)) { Drone->Hurt(50, FVector::ForwardVector); } if (At(8, 0.8f)) { Tell(TEXT("a crash ends the flight"), State == EAltState::Lost, Is(State)); Tap(EKeys::Escape); } if (At(9, 0.4f)) { Tell(TEXT("Esc pauses during the crash"), State == EAltState::Paused, Is(State)); Tap(EKeys::P); } if (At(10, 0.4f)) Tell(TEXT("P resumes the crash"), State == EAltState::Lost, Is(State));
	if (Stage == 11 && (Drone->bReplay && Clock > 0.5f || Clock > 8)) { ++Stage; Clock = 0; Tap(EKeys::Gamepad_Special_Right); } if (At(12, 0.4f)) { Tell(TEXT("pad Menu pauses the replay"), State == EAltState::Paused, Is(State)); Tap(EKeys::Escape); } if (At(13, 0.4f)) { Tell(TEXT("Esc resumes the replay"), State == EAltState::Lost && Drone->bReplay, Is(State)); Tap(EKeys::SpaceBar); }
	if (At(14, 0.4f)) { Tell(TEXT("Space skips the replay"), State == EAltState::Result, Is(State)); Tap(EKeys::Escape); } if (At(15, 0.4f)) { Tell(TEXT("Esc leaves the results"), State == EAltState::Menu, Is(State)); if (Shown) Shown->Go(EAltPage::Hangar); Tap(EKeys::Escape); } if (At(16, 0.4f)) { Tell(TEXT("Esc goes back from the hangar"), Shown && Shown->Page == EAltPage::Main, Is(State)); if (Shown) Shown->Go(EAltPage::Hangar); Tap(EKeys::Gamepad_FaceButton_Right); } if (At(17, 0.4f)) Tell(TEXT("pad B goes back from the hangar"), Shown && Shown->Page == EAltPage::Main, Is(State));
	if (At(18, 0.3f)) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %d passed, %d failed"), Good, Bad); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); }
}

// Hold X at many places along the Night Raid, alone and with other keys, and see where the gun drone refuses to go down.
void AAltGameMode::RunSink(float Dt)
{
	Clock += Dt; static int32 I = -1, Set = 0, Inside = 0; static bool bGo = false; static double Z0 = 0, Room = 0; static FVector Spot; const FAltFlightState& S = Drone->State; if (I < 0) { if (Clock > 2) { I = 0; Clock = 0; StartMission(EAltMission::NightRaid); } return; }
	const AAltFort* F = Arms->Raid(); if (!F) return; const FVector Out = F->GetActorForwardVector(), Rt(-Out.Y, Out.X, 0); TArray<FVector> P; for (double A : { 150.0, 110.0, 75.0, 45.0, 25.0 }) for (double B : { -25.0, 0.0, 25.0 }) for (double U : { 26.0, 12.0 }) P.Add(F->CentreM() + Out * A + Rt * B + FVector(0, 0, U));
	for (const FVector& R : { FVector(-24, 4.5, 38), FVector(-14, 4, 37), FVector(0, 4.5, 33), FVector(10, 4.5, 33), FVector(30, 0, 33), FVector(44, -2, 36), FVector(57, -5, 38), FVector(68, -4, 38), FVector(76, -8, 38), FVector(84, -5, 37) }) P.Add(InRuins(R.X, R.Y, R.Z));
	static const TArray<FKey> Sets[] = { { EKeys::X }, { EKeys::X, EKeys::W }, { EKeys::X, EKeys::LeftShift }, { EKeys::LeftControl } }; static const TCHAR* Names[] = { TEXT("X"), TEXT("X+W"), TEXT("X+Shift"), TEXT("Ctrl") };
	if (!bGo && Clock > 0.05f) { Drone->ResetFlight(FTransform((-Out).Rotation(), P[I] * 100)); Clock = 0; bGo = true; Spot = P[I]; return; }
	if (bGo && Z0 == 0 && Clock > 0.4f) { FHitResult H; FCollisionQueryParams Q(TEXT("Room"), true, Drone); Room = GetWorld()->LineTraceSingleByChannel(H, S.Pos * 100, (S.Pos - FVector(0, 0, 300)) * 100, ECC_WorldDynamic, Q) ? H.Distance / 100 : 999; Z0 = S.Pos.Z; for (const FKey& K : Sets[Set]) Press(K, true); return; }
	if (bGo && Z0 != 0 && Clock > 1.9f)
	{
		for (const FKey& K : Sets[Set]) Press(K, false); const double Fell = Z0 - S.Pos.Z, Want = FMath::Min(6.0, Room - 1.5); const bool bRock = GetWorld()->OverlapAnyTestByObjectType(Spot * 100, FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllStaticObjects), FCollisionShape::MakeBox(FVector(60, 60, 20))); if (bRock) ++Inside; else if (Fell < Want) UE_LOG(LogAlt, Display, TEXT("ALTTEST STUCK %s at %d (%.0f %.0f %.0f): fell %.1f m, room %.1f, moved %.1f, link %d, home %d, damage %.2f, crashed %d"), Names[Set], I, Spot.X, Spot.Y, Spot.Z, Fell, Room, FVector::Dist2D(Spot, S.Pos), int32(Drone->Signal.Link), Drone->bGoingHome, Drone->Damage.Total(), Drone->bCrashed);
		Z0 = 0; bGo = false; Clock = 0; if (State != EAltState::Flying) StartMission(EAltMission::NightRaid); if (++I >= P.Num()) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s tried at %d places, %d of them inside rock"), Names[Set], I, Inside); I = Inside = 0; if (++Set >= 4) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); Test = TEXT("over"); } }
	}
}
