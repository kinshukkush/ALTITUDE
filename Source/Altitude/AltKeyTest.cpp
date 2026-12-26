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
	double Bank = 0, Climb = 0, Rudder = 0, Slip = 0, Throttle = 0, Yaw = 0, Pitch = 0; FVector At, Vel; int32 Shots = 0, Rockets = 0; EAltCamera Cam = EAltCamera::Chase; bool bAssist = true, bNight = false, bLamp = false, bPod = false, bHints = true; EAltCraft Craft = EAltCraft::Wing; double Time = 0;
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
	case EAltAct::Hints: Saw = Save->bHints ? TEXT("shown") : TEXT("hidden"); return Save->bHints != T.bHints;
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
		if (Stage == 1) { if (Clock < 0.05f && State == EAltState::Flying) { if (Drone->Gun() != (bGun || M == EAltMission::NightRaid)) Swap(!Drone->Gun(), true); Drone->CameraMode = EAltCamera::Chase; Drone->Controls.bAssisted = true; const FVector V = S.Vel; Drone->ResetFlight(Safe); (void)V; } if (At(1, 0.45f)) { T.Bank = S.Bank(); T.Climb = S.ClimbAngle(); T.Rudder = S.Rudder; T.Slip = S.Rot.Rotator().Yaw; T.Throttle = Drone->Controls.Throttle; T.Yaw = Drone->Gun() ? Drone->AimYaw : 0; T.Pitch = Drone->AimPitch; T.At = S.Pos; T.Vel = S.Vel; T.Shots = Arms->Shots; T.Rockets = Arms->Launched; T.Cam = Drone->CameraMode; T.bAssist = Drone->Controls.bAssisted; T.bNight = Drone->bNightVision; T.bLamp = Drone->bTorch; T.bHints = Save->bHints; T.Craft = Drone->Craft; T.Time = Mission->Time; if (T.Key.IsValid()) Press(T.Key, true); } return; }
		if (Stage == 2) { if (!T.Axis.IsNone()) Push(T.Axis, T.By); if (!T.Mouse.IsZero() && Clock < 0.35f) FSlateApplication::Get().OnRawMouseMove(FMath::RoundToInt(T.Mouse.X * Dt * 60), FMath::RoundToInt(T.Mouse.Y * Dt * 60)); if (!T.Mouse.IsZero() && Clock > 0.6f && Clock - Dt <= 0.6f) Shot(FString::Printf(TEXT("mouse_%d"), I)); if (At(2, 0.9f)) { FString Saw; const bool bOk = Worked(T, Saw); Tell(T.Name, bOk, Saw); if (T.Key.IsValid()) Press(T.Key, false); if (T.Act == EAltAct::Pause && State == EAltState::Paused) { Press(T.Key, true); Press(T.Key, false); } } return; }
		if (!T.Axis.IsNone()) Push(T.Axis, 0); // let go, in a frame of its own
		if (Clock > 0.2f) { if (T.Act == EAltAct::Pause) { Tell(T.Name + TEXT(" again resumes"), State == EAltState::Flying, Is(EAltState::Flying)); if (State == EAltState::Paused) Pause(false); } Clock = 0; Stage = ++I < L.Num() ? 1 : 4; } return;
	}
	// after a click beside the menu, during a crash, during its replay, and on the pages
	if (At(4, 0.3f)) Tap(EKeys::Escape); if (At(5, 0.4f)) { FSlateApplication::Get().ClearKeyboardFocus(); Tap(EKeys::Escape); } if (At(6, 0.4f)) { Tell(TEXT("Esc resumes after a click beside the menu"), State == EAltState::Flying, Is(State)); if (State == EAltState::Paused) Pause(false); }
	if (At(7, 6.0f)) { Drone->Hurt(50, FVector::ForwardVector); } if (At(8, 0.8f)) { Tell(TEXT("a crash ends the flight"), State == EAltState::Lost, Is(State)); Tap(EKeys::Escape); } if (At(9, 0.4f)) { Tell(TEXT("Esc pauses during the crash"), State == EAltState::Paused, Is(State)); Tap(EKeys::P); } if (At(10, 0.4f)) Tell(TEXT("P resumes the crash"), State == EAltState::Lost, Is(State));
	if (Stage == 11 && (Drone->bReplay && Clock > 0.5f || Clock > 8)) { ++Stage; Clock = 0; Tap(EKeys::Gamepad_Special_Right); } if (At(12, 0.4f)) { Tell(TEXT("pad Menu pauses the replay"), State == EAltState::Paused, Is(State)); Tap(EKeys::Escape); } if (At(13, 0.4f)) { Tell(TEXT("Esc resumes the replay"), State == EAltState::Lost && Drone->bReplay, Is(State)); Tap(EKeys::SpaceBar); }
	if (At(14, 0.4f)) { Tell(TEXT("Space skips the replay"), State == EAltState::Result, Is(State)); Tap(EKeys::Escape); } if (At(15, 0.4f)) { Tell(TEXT("Esc leaves the results"), State == EAltState::Menu, Is(State)); if (Shown) Shown->Go(EAltPage::Drones); Tap(EKeys::Escape); } if (At(16, 0.4f)) { Tell(TEXT("Esc goes back from the drones"), Shown && Shown->Page == EAltPage::Main, Is(State)); if (Shown) Shown->Go(EAltPage::Drones); Tap(EKeys::Gamepad_FaceButton_Right); } if (At(17, 0.4f)) Tell(TEXT("pad B goes back from the drones"), Shown && Shown->Page == EAltPage::Main, Is(State));
	if (At(18, 0.3f)) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %d passed, %d failed"), Good, Bad); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); }
}

// Uses the whole menu the way a player does, with real keys, gamepad buttons and mouse clicks. -AltTest=menus
void AAltGameMode::RunMenus(float Dt)
{
	struct FStep { FString Name; TFunction<void()> Do; TFunction<bool()> Is; }; static TArray<FStep> L; static int32 I = -1, Good = 0, Bad = 0; static float T = 0; static bool bDone = false; T += Dt; if (Test == TEXT("over") || I < 0 && T < 2) return;
	auto Tap = [](const FKey& K) { Press(K, true); Press(K, false); }; using E = EKeys; auto On = [this](EAltPage P) { return Shown && Shown->Page == P; }; auto At = [this](const TCHAR* Id) { return Shown && Shown->At == Id; };
	auto Mouse = [this](const FString& Id, bool bClick, const FKey& Button) { if (!Shown) return; const SAltMenu::FItem* F = Shown->Items.FindByPredicate([&](const SAltMenu::FItem& X) { return X.Id == Id; }); if (!F) return; FSlateApplication& A = FSlateApplication::Get(); const FGeometry& G = Shown->GetCachedGeometry(); const FVector2D P(G.LocalToAbsolute(FVector2D(F->R.GetCenter()) * (G.GetLocalSize().X / Shown->Size.X))); const FModifierKeysState M; A.ProcessMouseMoveEvent(FPointerEvent(0, P, P - FVector2D(30, 6), TSet<FKey>(), FKey(), 0, M)); if (!bClick) return; const TSharedPtr<SWindow> W = A.FindWidgetWindow(Shown.ToSharedRef()); A.ProcessMouseButtonDownEvent(W ? W->GetNativeWindow() : nullptr, FPointerEvent(0, P, P, TSet<FKey>{ Button }, Button, 0, M)); A.ProcessMouseButtonUpEvent(FPointerEvent(0, P, P, TSet<FKey>(), Button, 0, M)); };
	auto Mark = [this] { return FString::Printf(TEXT("%d %d %d %d %d %d %.2f %.2f %.2f %.2f %.2f %.2f %d %d %d"), Save->Quality, Save->PictureRows, Save->bVSync, Save->FpsLimit, Save->bMotion, Save->bHints, Save->VolMaster, Save->VolMusic, Save->VolFx, Save->VolVoice, Save->MouseSense, Save->PadSense, Save->bInvertPitch, Save->bAssisted, 0); }; static FString Before;
	if (I < 0)
	{
		I = 0; T = 0; auto Add = [&](const FString& N, TFunction<void()> Do, TFunction<bool()> Is) { L.Add({ N, Do, Is }); };
		Add(TEXT("the game opens on the home page with Play lit"), [] {}, [=] { return On(EAltPage::Main) && At(TEXT("play")); });
		Add(TEXT("Down arrow"), [=] { Tap(E::Down); }, [=] { return At(TEXT("drones")); }); Add(TEXT("Up arrow"), [=] { Tap(E::Up); }, [=] { return At(TEXT("play")); }); Add(TEXT("Up from the top comes round to Quit"), [=] { Tap(E::Up); }, [=] { return At(TEXT("quit")); }); Add(TEXT("Down from the bottom comes round to Play"), [=] { Tap(E::Down); }, [=] { return At(TEXT("play")); });
		Add(TEXT("Right arrow reaches the links"), [=] { Tap(E::Right); }, [=] { return At(TEXT("email")); }); Add(TEXT("Right again"), [=] { Tap(E::Right); }, [=] { return At(TEXT("linkedin")); }); Add(TEXT("and again"), [=] { Tap(E::Right); }, [=] { return At(TEXT("github")); }); Add(TEXT("Left comes back to the list"), [=] { Tap(E::Left); Tap(E::Left); Tap(E::Left); }, [this] { return Shown && !TArray<FString>({ TEXT("email"), TEXT("linkedin"), TEXT("github") }).Contains(Shown->At); });
		Add(TEXT("Esc on the home page does nothing"), [=] { Tap(E::Escape); }, [=] { return On(EAltPage::Main); });
		Add(TEXT("the mouse lights what it points at"), [=] { Mouse(TEXT("settings"), false, E::LeftMouseButton); }, [=] { return At(TEXT("settings")); }); Add(TEXT("a click opens the page"), [=] { Mouse(TEXT("settings"), true, E::LeftMouseButton); }, [=] { return On(EAltPage::Settings); });
		for (const TCHAR* Id : { TEXT("s_quality"), TEXT("s_vsync"), TEXT("s_fps"), TEXT("s_motion"), TEXT("s_master"), TEXT("s_music"), TEXT("s_fx"), TEXT("s_voice"), TEXT("s_mouse"), TEXT("s_pad"), TEXT("s_invert"), TEXT("s_assist"), TEXT("s_hints") }) { Add(FString(TEXT("setting ")) + (Id + 2) + TEXT(" changes with the arrow keys"), [=, this] { Before = Mark(); Shown->Aim(Id); Tap(E::Left); }, [=] { return Mark() != Before; }); Add(FString(TEXT("setting ")) + (Id + 2) + TEXT(" changes back"), [=] { Tap(E::Right); }, [=] { return Mark() == Before; }); }
		Add(TEXT("a click on a slider moves it"), [=, this] { Save->VolMusic = 0.9f; Before = Mark(); Mouse(TEXT("s_music"), true, E::LeftMouseButton); }, [=] { return Mark() != Before; }); Add(TEXT("Reset brings the settings back"), [=, this] { Save->VolMusic = 0.1f; Save->bInvertPitch = true; Mouse(TEXT("s_reset"), true, E::LeftMouseButton); }, [this] { return FMath::IsNearlyEqual(Save->VolMusic, 0.7f) && !Save->bInvertPitch && !AltInput::Tuning().bInvertPitch; });
		Add(TEXT("Esc goes back to the home page"), [=] { Tap(E::Escape); }, [=] { return On(EAltPage::Main) && At(TEXT("settings")); });
		// changing keys
		Add(TEXT("pad D-pad down"), [=] { Tap(E::Gamepad_DPad_Down); }, [=, this] { return At(TEXT("controls")) && bPadLast; }); Add(TEXT("pad A opens Controls"), [=] { Tap(E::Gamepad_FaceButton_Bottom); }, [=] { return On(EAltPage::Controls); });
		Add(TEXT("Enter asks for a new key"), [=, this] { Shown->Aim(TEXT("k_Up")); Tap(E::Enter); }, [this] { return Shown && Shown->Waiting(); }); Add(TEXT("Go up is now V"), [=] { Tap(E::V); }, [this] { return AltInput::Of(EAltAct::Up).Key == E::V && !Shown->Waiting(); });
		Add(TEXT("a used key changes places"), [=, this] { Shown->Aim(TEXT("k_Camera")); Tap(E::Enter); Tap(E::N); }, [] { return AltInput::Of(EAltAct::Camera).Key == E::N && AltInput::Of(EAltAct::NightVision).Key == E::C; });
		Add(TEXT("Esc keeps the old key"), [=, this] { Shown->Aim(TEXT("k_Lamp")); Tap(E::Enter); Tap(E::Escape); }, [=, this] { return AltInput::Of(EAltAct::Lamp).Key == E::L && !Shown->Waiting() && On(EAltPage::Controls); });
		Add(TEXT("a mouse button can be a key"), [=, this] { Shown->Aim(TEXT("k_Zoom")); Tap(E::Enter); Mouse(TEXT("k_Zoom"), true, E::MiddleMouseButton); }, [this] { return AltInput::Of(EAltAct::Zoom).Key == E::MiddleMouseButton && !Shown->Waiting(); });
		Add(TEXT("a gamepad button changes apart from the key"), [=, this] { Shown->Aim(TEXT("p_Rocket")); Tap(E::Gamepad_FaceButton_Bottom); Tap(E::Gamepad_RightThumbstick); }, [] { return AltInput::Of(EAltAct::Rocket).Pad == E::Gamepad_RightThumbstick && AltInput::Of(EAltAct::Rocket).Key == E::RightMouseButton; });
		Add(TEXT("the changes are in the saved file"), [] {}, [this] { AltInput::Load(Save); return AltInput::Of(EAltAct::Up).Key == E::V && AltInput::Of(EAltAct::Zoom).Key == E::MiddleMouseButton && AltInput::Of(EAltAct::Rocket).Pad == E::Gamepad_RightThumbstick; });
		Add(TEXT("Reset brings the keys back"), [=] { Mouse(TEXT("c_reset"), true, E::LeftMouseButton); }, [] { return AltInput::Of(EAltAct::Up).Key == E::SpaceBar && AltInput::Of(EAltAct::Zoom).Key == E::Z && AltInput::Of(EAltAct::Rocket).Pad == E::Gamepad_FaceButton_Bottom; });
		Add(TEXT("pad B goes back"), [=] { Tap(E::Gamepad_FaceButton_Right); }, [=] { return On(EAltPage::Main); });
		// drones and parts
		Add(TEXT("a click opens Drones"), [=] { Mouse(TEXT("drones"), true, E::LeftMouseButton); }, [=] { return On(EAltPage::Drones); }); Add(TEXT("choosing the gun drone"), [=, this] { Shown->Aim(TEXT("d_gun")); Tap(E::Enter); }, [this] { return Save->Craft == 1; }); Add(TEXT("a part needs enough points"), [=, this] { Save->Points = 100; Shown->Aim(TEXT("d_Cells")); Tap(E::Enter); }, [this] { return !Save->Has("Cells") && Save->Points == 100; }); Add(TEXT("a part can be fitted"), [=, this] { Save->Points = 2000; Tap(E::Enter); }, [this] { return Save->Has("Cells") && Save->Points == 500; }); Add(TEXT("Backspace goes back"), [=] { Tap(E::BackSpace); }, [=] { return On(EAltPage::Main); });
		// into a flight and out again
		Add(TEXT("Play opens the missions"), [=, this] { Shown->Aim(TEXT("play")); Tap(E::Enter); }, [=] { return On(EAltPage::Missions); }); Add(TEXT("a mission opens its briefing"), [=] { Mouse(TEXT("m_FreeFlight"), true, E::LeftMouseButton); }, [=] { return On(EAltPage::Brief) && At(TEXT("b_start")); }); Add(TEXT("choosing dusk"), [=] { Mouse(TEXT("b_w3"), true, E::LeftMouseButton); }, [this] { return Weather_ == EAltWeather::Dusk; }); Add(TEXT("choosing the delta wing"), [=] { Mouse(TEXT("b_wing"), true, E::LeftMouseButton); }, [this] { return Save->Craft == 0; }); Add(TEXT("Esc goes back to the missions"), [=] { Tap(E::Escape); }, [=] { return On(EAltPage::Missions); });
		Add(TEXT("the raid takes only the gun drone and the night"), [=] { Mouse(TEXT("m_NightRaid"), true, E::LeftMouseButton); }, [=] { return On(EAltPage::Brief); }); Add(TEXT("clicking the locked wing keeps the raid ready"), [this, Mouse] { Weather_ = EAltWeather::Dusk; Mouse(TEXT("b_wing"), true, E::LeftMouseButton); }, [this] { return Save->Craft == 0 && Weather_ == EAltWeather::Dusk; }); Add(TEXT("the raid starts"), [=, this] { Mouse(TEXT("b_w0"), true, E::LeftMouseButton); Mouse(TEXT("b_start"), true, E::LeftMouseButton); }, [this] { return State == EAltState::Flying && !Shown && Drone->Gun() && Mission_ == EAltMission::NightRaid && Arms->bNight && Weather_ == EAltWeather::Dusk; });
		Add(TEXT("H hides the hints"), [=] { Tap(E::H); }, [this] { return !Save->bHints; }); Add(TEXT("H shows them again"), [=] { Tap(E::H); }, [this] { return Save->bHints; });
		Add(TEXT("Esc pauses"), [=] { Tap(E::Escape); }, [=, this] { return State == EAltState::Paused && On(EAltPage::Pause) && At(TEXT("resume")); }); Add(TEXT("Settings from the pause"), [=] { Tap(E::Down); Tap(E::Down); Tap(E::Enter); }, [=] { return On(EAltPage::Settings); }); Add(TEXT("Esc goes back to the pause"), [=] { Tap(E::Escape); }, [=, this] { return State == EAltState::Paused && On(EAltPage::Pause) && At(TEXT("settings")); }); Add(TEXT("Controls from the pause"), [=] { Tap(E::Down); Tap(E::Enter); }, [=] { return On(EAltPage::Controls); }); Add(TEXT("pad B goes back to the pause"), [=] { Tap(E::Gamepad_FaceButton_Right); }, [=] { return On(EAltPage::Pause); }); Add(TEXT("Resume flies on"), [=] { Mouse(TEXT("resume"), true, E::LeftMouseButton); }, [this] { return State == EAltState::Flying && !Shown; });
		Add(TEXT("Main menu leaves the flight"), [=, this] { Tap(E::Escape); if (Shown) Shown->Aim(TEXT("leave")); }, [this] { return State == EAltState::Paused; }); Add(TEXT("and shows the home page"), [=, this] { Shown->Aim(TEXT("leave")); Tap(E::Enter); }, [=, this] { return State == EAltState::Menu && On(EAltPage::Main); });
		Add(TEXT("the results lead to the missions"), [=, this] { StartMission(EAltMission::RingRun); Finish(true); Shown->Aim(TEXT("missions")); }, [=] { return On(EAltPage::Result); }); Add(TEXT("the missions are open"), [=, this] { Shown->Aim(TEXT("missions")); Tap(E::Enter); }, [=, this] { return State == EAltState::Menu && On(EAltPage::Missions); }); Add(TEXT("and Esc leads home"), [=] { Tap(E::Escape); }, [=] { return On(EAltPage::Main); }); return;
	}
	if (I >= L.Num()) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %d passed, %d failed"), Good, Bad); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); return; }
	if (!bDone && T > 0.15f) { L[I].Do(); bDone = true; T = 0; return; } if (!bDone || T < 0.25f) return; const bool bOk = L[I].Is(); (bOk ? Good : Bad)++; UE_LOG(LogAlt, Display, TEXT("ALTTEST %s Menu | %s | page %d, on %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *L[I].Name, Shown ? int32(Shown->Page) : -1, Shown ? *Shown->At : TEXT("none")); ++I; bDone = false; T = 0;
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
