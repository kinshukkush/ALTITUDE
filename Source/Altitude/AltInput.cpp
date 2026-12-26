#include "AltInput.h"
#include "AltSave.h"
#include "GameFramework/PlayerController.h"
#if PLATFORM_MAC
#include "Mac/MacApplication.h"
// On a Mac, Ctrl and a click counts as a right click. Ctrl is "down" for the gun drone, so firing while sinking would launch rockets.
void AltInput::PlainClicks(bool bOn) { if (MacApplication) MacApplication->SetIsRightClickEmulationEnabled(!bOn); }
#else
void AltInput::PlainClicks(bool) {}
#endif

const TArray<FAltBind>& AltInput::Defaults()
{
	using K = EKeys; const FKey No;
	static const TArray<FAltBind> T = {
		{ "RollLeft", TEXT("Roll left"), EAltFor::Wing, K::A, K::Left, No }, { "RollRight", TEXT("Roll right"), EAltFor::Wing, K::D, K::Right, No }, { "NoseDown", TEXT("Nose down"), EAltFor::Wing, K::W, K::Up, No }, { "NoseUp", TEXT("Nose up"), EAltFor::Wing, K::S, K::Down, No },
		{ "RudderLeft", TEXT("Rudder left"), EAltFor::Wing, K::Q, No, No }, { "RudderRight", TEXT("Rudder right"), EAltFor::Wing, K::E, No, No }, { "Faster", TEXT("More throttle"), EAltFor::Wing, K::LeftShift, No, No }, { "Slower", TEXT("Less throttle"), EAltFor::Wing, K::LeftControl, No, No }, { "DropPod", TEXT("Release pod"), EAltFor::Wing, K::F, No, K::Gamepad_FaceButton_Right },
		{ "Forward", TEXT("Forward"), EAltFor::Gun, K::W, No, No }, { "Back", TEXT("Back"), EAltFor::Gun, K::S, No, No }, { "SlideLeft", TEXT("Left"), EAltFor::Gun, K::A, No, No }, { "SlideRight", TEXT("Right"), EAltFor::Gun, K::D, No, No },
		{ "Up", TEXT("Go up"), EAltFor::Gun, K::SpaceBar, No, K::Gamepad_RightShoulder }, { "Down", TEXT("Go down"), EAltFor::Gun, K::X, K::LeftControl, K::Gamepad_LeftShoulder },
		{ "AimLeft", TEXT("Aim left"), EAltFor::Gun, K::Q, K::Left, No }, { "AimRight", TEXT("Aim right"), EAltFor::Gun, K::E, K::Right, No }, { "AimUp", TEXT("Aim up"), EAltFor::Gun, K::Up, No, No }, { "AimDown", TEXT("Aim down"), EAltFor::Gun, K::Down, No, No },
		{ "Fire", TEXT("Guns"), EAltFor::Gun, K::LeftMouseButton, K::J, K::Gamepad_RightTrigger }, { "Rocket", TEXT("Rocket"), EAltFor::Gun, K::RightMouseButton, K::K, K::Gamepad_FaceButton_Bottom }, { "Zoom", TEXT("Zoom"), EAltFor::Gun, K::Z, No, K::Gamepad_LeftTrigger },
		{ "Camera", TEXT("Camera"), EAltFor::Both, K::C, No, K::Gamepad_FaceButton_Top }, { "Assist", TEXT("Flight assist"), EAltFor::Both, K::M, No, K::Gamepad_FaceButton_Left }, { "NightVision", TEXT("Night vision"), EAltFor::Both, K::N, No, K::Gamepad_DPad_Up }, { "Lamp", TEXT("Lamp"), EAltFor::Both, K::L, No, K::Gamepad_DPad_Down },
		{ "ChangeDrone", TEXT("Change drone"), EAltFor::Both, K::Tab, No, K::Gamepad_DPad_Left }, { "Hints", TEXT("Key hints"), EAltFor::Both, K::H, No, K::Gamepad_DPad_Right }, { "Restart", TEXT("Restart"), EAltFor::Both, K::R, No, K::Gamepad_Special_Left }, { "Pause", TEXT("Pause or back"), EAltFor::Both, K::Escape, K::P, K::Gamepad_Special_Right }, { "Skip", TEXT("Skip the replay"), EAltFor::Both, K::SpaceBar, No, K::Gamepad_FaceButton_Bottom } };
	check(T.Num() == int32(EAltAct::Count)); return T;
}
static TArray<FAltBind>& Now() { static TArray<FAltBind> T = AltInput::Defaults(); return T; }
const FAltBind& AltInput::Of(EAltAct A) { return Now()[int32(A)]; }
FAltTuning& AltInput::Tuning() { static FAltTuning T; return T; }
void AltInput::Load(const UAltSave* S)
{
	Now() = Defaults(); if (!S) return; Tuning() = { FMath::Clamp(S->MouseSense, 0.2f, 2.0f), FMath::Clamp(S->PadSense, 0.2f, 2.0f), S->bInvertPitch };
	for (FAltBind& B : Now()) { if (const FKey* K = S->Keys.Find(B.Id); K && K->IsValid()) B.Key = *K; if (const FKey* K = S->Pads.Find(B.Id); K && K->IsValid()) B.Pad = *K; }
}
// Two controls clash only if they work on the same aircraft.
static bool Meet(EAltFor A, EAltFor B) { return A == B || A == EAltFor::Both || B == EAltFor::Both; }
bool AltInput::Rebind(EAltAct A, const FKey& K, UAltSave* S, FString& From)
{
	From.Reset(); FAltBind& Me = Now()[int32(A)]; const bool bPad = K.IsGamepadKey(); if (!K.IsValid() || K.IsAnalog() || bPad && !Me.Pad.IsValid()) return false; const FKey Old = bPad ? Me.Pad : Me.Key; if (Old == K) return true;
	for (int32 I = 0; I < Now().Num(); ++I) { FAltBind& B = Now()[I]; if (I == int32(A) || !Meet(B.For, Me.For)) continue; if (!bPad && B.Alt == K) return false; FKey& Has = bPad ? B.Pad : B.Key; if (Has != K) continue; if (EAltAct(I) == EAltAct::Skip || A == EAltAct::Skip) continue; Has = Old; From = B.Name; if (S) (bPad ? S->Pads : S->Keys).Add(B.Id, Old); }
	(bPad ? Me.Pad : Me.Key) = K; if (S) (bPad ? S->Pads : S->Keys).Add(Me.Id, K); return true;
}
void AltInput::Reset(UAltSave* S) { if (S) { S->Keys.Reset(); S->Pads.Reset(); } Now() = Defaults(); }
bool AltInput::Is(EAltAct A, const FKey& K) { const FAltBind& B = Of(A); return K.IsValid() && (B.Key == K || B.Alt == K || B.Pad == K); }
bool AltInput::Down(const APlayerController* PC, EAltAct A) { const FAltBind& B = Of(A); for (const FKey& K : { B.Key, B.Alt, B.Pad }) if (K.IsValid() && (PC->IsInputKeyDown(K) || K == EKeys::Gamepad_RightTrigger && PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) > 0.35f || K == EKeys::Gamepad_LeftTrigger && PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis) > 0.35f)) return true; return false; }
bool AltInput::Hit(const APlayerController* PC, EAltAct A) { const FAltBind& B = Of(A); for (const FKey& K : { B.Key, B.Alt, B.Pad }) if (K.IsValid() && PC->WasInputKeyJustPressed(K)) return true; return false; }
// Unreal turns the right stick upside down on its way in (SceneViewport.cpp), so it is turned back here: pushing forward is always plus.
double AltInput::Stick(const APlayerController* PC, const FKey& Axis, double Fine) { const double V = PC->GetInputAnalogKeyState(Axis) * (Axis == EKeys::Gamepad_RightY ? -1 : 1), S = FMath::Clamp((FMath::Abs(V) - 0.12) / 0.88, 0.0, 1.0); return FMath::Sign(V) * S * (Fine + (1 - Fine) * S); }
FString AltInput::Label(const FKey& K)
{
	static const TMap<FKey, const TCHAR*> Short = { { EKeys::LeftShift, TEXT("Shift") }, { EKeys::LeftControl, TEXT("Ctrl") }, { EKeys::SpaceBar, TEXT("Space") }, { EKeys::Escape, TEXT("Esc") }, { EKeys::LeftMouseButton, TEXT("Left click") }, { EKeys::RightMouseButton, TEXT("Right click") }, { EKeys::Left, TEXT("Left arrow") }, { EKeys::Right, TEXT("Right arrow") }, { EKeys::Up, TEXT("Up arrow") }, { EKeys::Down, TEXT("Down arrow") },
		{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A") }, { EKeys::Gamepad_FaceButton_Right, TEXT("B") }, { EKeys::Gamepad_FaceButton_Left, TEXT("X") }, { EKeys::Gamepad_FaceButton_Top, TEXT("Y") }, { EKeys::Gamepad_LeftShoulder, TEXT("LB") }, { EKeys::Gamepad_RightShoulder, TEXT("RB") }, { EKeys::Gamepad_LeftTrigger, TEXT("LT") }, { EKeys::Gamepad_RightTrigger, TEXT("RT") },
		{ EKeys::Gamepad_DPad_Up, TEXT("D-pad up") }, { EKeys::Gamepad_DPad_Down, TEXT("D-pad down") }, { EKeys::Gamepad_DPad_Left, TEXT("D-pad left") }, { EKeys::Gamepad_DPad_Right, TEXT("D-pad right") }, { EKeys::Gamepad_Special_Left, TEXT("View") }, { EKeys::Gamepad_Special_Right, TEXT("Menu") } };
	const TCHAR* const* N = Short.Find(K); return N ? FString(*N) : K.IsValid() ? K.GetDisplayName(false).ToString() : FString();
}
