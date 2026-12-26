#include "AltGameMode.h"
#include "AltArms.h"
#include "AltFort.h"
#include "AltRuins.h"
#include "AltFx.h"
#include "AltAudio.h"
#include "AltDrone.h"
#include "AltHUD.h"
#include "AltInput.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "AltMenu.h"
#include "AltSave.h"
#include "Altitude.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerStart.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Scalability.h"
#include "UnrealClient.h"

AAltGameMode::AAltGameMode() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.bTickEvenWhenPaused = true; DefaultPawnClass = AAltDrone::StaticClass(); HUDClass = AAltHUD::StaticClass(); }

// Sits in front of Unreal's focus system. Esc used to vanish after a click beside the menu, because the keyboard then belonged to nothing.
class FAltKeys : public IInputProcessor
{
public:
	FAltKeys(AAltGameMode* G) : Game(G) {} virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {} virtual const TCHAR* GetDebugName() const override { return TEXT("Altitude"); }
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override { AAltGameMode* G = Game.Get(); return G && G->Key(E.GetKey(), E.IsRepeat()); }
	virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& E) override { if (AAltGameMode* G = Game.Get(); G && FMath::Abs(E.GetAnalogValue()) > 0.3f) G->bPadLast = true; return false; }
	virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& E) override { if (AAltGameMode* G = Game.Get(); G && E.GetCursorDelta().SizeSquared() > 9) G->bPadLast = false; return false; }
	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override { AAltGameMode* G = Game.Get(); if (!G) return false; G->bPadLast = false; return G->Listening(E.GetEffectingButton()); }
private:
	TWeakObjectPtr<AAltGameMode> Game;
};
bool AAltGameMode::Key(const FKey& K, bool bRepeat)
{
	bPadLast = K.IsGamepadKey(); const TSharedPtr<SAltMenu> M = Shown; if (M && M->Waiting()) return M->Press(K, bRepeat); if (AltInput::Is(EAltAct::Pause, K) || M && (K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Escape || K == EKeys::BackSpace)) { if (!bRepeat) GoBack(); return true; }
	return M && M->Press(K, bRepeat);
}
bool AAltGameMode::Listening(const FKey& K) { const TSharedPtr<SAltMenu> M = Shown; return M && M->Waiting() && M->Press(K, false); } // a mouse button for the Controls page
// One step back from wherever the player is: a flight or a crash pauses, a pause resumes, a page goes to the one before it.
void AAltGameMode::GoBack()
{
	if (State == EAltState::Flying || State == EAltState::Lost) Pause(true); else if (State == EAltState::Paused) { if (!Shown || !Shown->Back()) Pause(false); } else if (Shown && Shown->Back()) return; else if (State == EAltState::Result) ShowMenu();
}

void AAltGameMode::StartPlay()
{
	Super::StartPlay(); if (FSlateApplication::IsInitialized()) { Front = MakeShared<FAltKeys>(this); FSlateApplication::Get().RegisterInputPreProcessor(Front); } AltInput::PlainClicks(true);
	FParse::Value(FCommandLine::Get(), TEXT("AltTest="), Test); int32 Q = -1, W = 0; FParse::Value(FCommandLine::Get(), TEXT("AltQuality="), Q); FParse::Value(FCommandLine::Get(), TEXT("AltWeather="), W);
	Start = FTransform(FRotator::ZeroRotator, FVector(-90000, 0, 22000)); if (TActorIterator<APlayerStart> It(GetWorld()); It) Start = It->GetActorTransform();
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); Drone = PC ? Cast<AAltDrone>(PC->GetPawn()) : nullptr; if (!Drone) { UE_LOG(LogAlt, Error, TEXT("No drone was spawned")); return; }
	Save = Test.IsEmpty() ? UAltSave::Load() : NewObject<UAltSave>(this); AltInput::Load(Save); Drone->HomeM = Start.GetLocation() / 100; Drone->OnCrashed.AddDynamic(this, &AAltGameMode::Crashed); Drone->OnReplayHit.AddUObject(this, &AAltGameMode::Wreck); if (!FParse::Param(FCommandLine::Get(), TEXT("AltDebug"))) GAreScreenMessagesEnabled = false;
	Director = GetWorld()->SpawnActor<AAltDirector>(); Mission = GetWorld()->SpawnActor<AAltMission>(); Sky = GetWorld()->SpawnActor<AAltWeather>(); Audio = GetWorld()->SpawnActor<AAltAudio>(); Audio->Bind(Drone, Director); Arms = GetWorld()->SpawnActor<AAltArms>(); Arms->Bind(Drone, Director, Audio);
	Eye = GetWorld()->SpawnActor<ACameraActor>(); Eye->GetCameraComponent()->bConstrainAspectRatio = false; Eye->GetCameraComponent()->SetFieldOfView(62);
	SetWeather(EAltWeather(FMath::Clamp(W, 0, 4))); SetQuality(Q >= 0 ? Q : Save->Quality); ApplySound(); if (Test.IsEmpty()) ApplyScreen(); Drone->ResetFlight(Start);
	if (Test.IsEmpty() || Test == TEXT("menu") || Test == TEXT("ui") || Test == TEXT("menus") || Test == TEXT("loop") || Test == TEXT("window") || Test == TEXT("sound") || Test == TEXT("clip")) ShowMenu(); else if (Test.StartsWith(TEXT("gun")) || Test == TEXT("perfgun")) { Save->Craft = 1; StartMission(EAltMission::FreeFlight); Drone->ResetFlight(FortStart(62, 9)); } else { StartMission(EAltMission::FreeFlight); }
}
void AAltGameMode::EndPlay(const EEndPlayReason::Type R) { CloseMenu(); Film.Close(); AltUi::Forget(); if (Front && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Front); AltInput::PlainClicks(false); Super::EndPlay(R); }

// Three levels. High keeps full Lumen; Low swaps it for cheaper light and draws at a lower size before upscaling.
void AAltGameMode::SetQuality(int32 Q)
{
	Q = FMath::Clamp(Q, 0, 2); Save->Quality = Q; const int32 L[] = { 1, 2, 3 }; Scalability::FQualityLevels X; X.SetFromSingleQualityLevel(L[Q]); const float Size[] = { 55, 64, 72 }; X.ResolutionQuality = Size[Q]; Scalability::SetQualityLevels(X, true);
	auto Set = [](const TCHAR* N, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(N)) C->Set(V, ECVF_SetByCode); };
	Set(TEXT("r.VolumetricFog.GridPixelSize"), 16); Set(TEXT("r.VolumetricFog.GridSizeZ"), Q == 2 ? 64 : 48); /* thin mist is smooth, so a coarse grid shows no difference and costs a fifth */ const float Cloud[] = { 0.4f, 0.65f, 1 }; Drawn = Finest(); Set(TEXT("r.ScreenPercentage"), Drawn); Set(TEXT("r.Lumen.Reflections.DownsampleFactor"), 2); Set(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), 768 * Cloud[Q]); Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), Q == 0 ? 1 : Q == 1 ? 0 : -0.5f); Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"), 1); Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), 4); Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"), Q == 2 ? 3 : 2); /* still sharp at the foot and soft further out, for 2 fps less */ Set(TEXT("r.Lumen.HardwareRayTracing"), 0); const float Edge[] = { 2.4f, 2.0f, 1.6f }; Set(TEXT("r.Nanite.MaxPixelsPerEdge"), Edge[Q]); // no visible loss at 1.6, and High keeps its slowest frames near 60 fps
}
void AAltGameMode::SetWeather(EAltWeather W) { Weather_ = W; if (Sky) Sky->Set(W, Drone); if (Arms) Arms->bNight = W == EAltWeather::Night; }
void AAltGameMode::CloseMenu() { if (Shown && GetWorld() && GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Shown.ToSharedRef()); Shown.Reset(); }
void AAltGameMode::Menu(int32 Page)
{
	CloseMenu(); UGameViewportClient* V = GetWorld()->GetGameViewport(); if (!V) return; SAssignNew(Shown, SAltMenu, this, EAltPage(Page)); V->AddViewportWidgetContent(Shown.ToSharedRef(), 10);
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); FInputModeGameAndUI M; M.SetWidgetToFocus(Shown); M.SetHideCursorDuringCapture(false); PC->SetInputMode(M); PC->bShowMouseCursor = true;
}
void AAltGameMode::ShowMenu() { State = EAltState::Menu; Director->Begin(Drone, 0, false); SetWeather(Weather_); Arms->Begin(); Drone->SetNightVision(false); Drone->bTorch = false; Drone->bHeld = true; Drone->SetActorHiddenInGame(true); Audio->bQuiet = true; Mission->Begin(EAltMission::FreeFlight, Drone, Director, Drone->HomeM); GetWorld()->GetFirstPlayerController()->SetViewTarget(Eye); Clock = 0; Menu(int32(EAltPage::Main)); }

void AAltGameMode::Fit()
{
	Drone->Airframe = FAltAirframe(); if (Save->Has("Motor")) Drone->Airframe.StaticThrust *= 1.25; if (Save->Has("Cells")) Drone->Battery.CapacityWh *= 1.35; if (Save->Has("Antenna")) Drone->Signal.RangeM *= 1.4; Drone->ScrapeFactor = Save->Has("Spar") ? 0.5 : 1; if (Save->Has("Heater")) { Drone->ExtraColdC = AltLook(Weather_).ColdC * 0.5 - 6; }
}
void AAltGameMode::StartMission(EAltMission M)
{
	CloseMenu(); Mission_ = M; State = EAltState::Flying; SinceStart = 0; Fade(0.7f); SinceCrash = -1; bWon = bRecord = false; SetWeather(Weather_); const bool bRaid = M == EAltMission::NightRaid, bGun = bRaid || M == EAltMission::FreeFlight && Save->Craft == 1; if (bRaid) { Sky->Set(EAltWeather::Night, Drone); Arms->bNight = true; } Drone->SetNightVision(false); Drone->bTorch = false; Drone->Craft = bGun ? EAltCraft::Gun : EAltCraft::Wing; bInside = false; Drone->bHeld = false; Drone->SetActorHiddenInGame(false); Drone->Controls.bAssisted = Save->bAssisted; ClearWreck(); Drone->ResetFlight(bRaid ? FortStart(150, 26, true) : Start); Fit();
	Director->Begin(Drone, AltMissionInfo(M).Danger, Test.IsEmpty() || Test == TEXT("perf")); Arms->Begin(); Mission->Begin(M, Drone, Director, Drone->HomeM); Audio->bQuiet = false;
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC->SetViewTarget(Drone); PC->SetInputMode(FInputModeGameOnly()); PC->bShowMouseCursor = false; if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocusToGameViewport(); if (AAltHUD* H = Cast<AAltHUD>(PC->GetHUD())) H->Announce(AltMissionInfo(M).Name, 3);
}
void AAltGameMode::Restart() { StartMission(Mission_); }
void AAltGameMode::Pause(bool bOn) { if (bOn == (State == EAltState::Paused)) return; if (bOn) PausedFrom = State; State = bOn ? EAltState::Paused : PausedFrom; GetWorld()->GetFirstPlayerController()->SetPause(bOn); Audio->bQuiet = bOn; if (bOn) Menu(int32(EAltPage::Pause)); else { CloseMenu(); APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC->SetInputMode(FInputModeGameOnly()); PC->bShowMouseCursor = false; if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocusToGameViewport(); Keep(); } }
void AAltGameMode::Crashed(float Speed) { SinceCrash = 0; Wreck(); if (State == EAltState::Flying) State = EAltState::Lost; }

void AAltGameMode::ClearWreck() { for (UStaticMeshComponent* C : WreckBits) if (IsValid(C) && Director && Director->Debris) Director->Debris->Remove(C); WreckBits.Reset(); if (Smoke) { Smoke->DestroyComponent(); Smoke = nullptr; } Drone->HideModel(false); }

// The airframe breaks where it is weakest: both wings, the hull, each flap, the motor and the propeller go their own way.
void AAltGameMode::Wreck()
{
	ClearWreck(); if (!Director || !Director->Debris) return; const FTransform T = Drone->HitPose; const FVector N = Drone->HitNormal, V = Drone->State.Vel, Off = (V - 1.35 * FVector::DotProduct(V, N) * N) * 0.42;
	auto Part = [&](UStaticMesh* M, const FVector& Out, double Kick) { if (!M) return; if (UStaticMeshComponent* C = Director->Debris->Add(M, T, Off + T.GetRotation().RotateVector(Out) * Kick + N * FMath::FRandRange(2.0, 6.0) + FMath::VRand() * 2.5, FMath::VRand() * FMath::FRandRange(180.0, 720.0), 25, false)) { C->BodyInstance.SetUseCCD(true); C->SetLinearDamping(0.12f); WreckBits.Add(C); } };
	const bool bGun = Drone->Gun(); if (bGun) for (const TCHAR* X : { TEXT("GD_Hull"), TEXT("GD_Rotor_FL"), TEXT("GD_Rotor_FR"), TEXT("GD_Rotor_RL"), TEXT("GD_Rotor_RR"), TEXT("GD_Gun_L"), TEXT("GD_Gun_R"), TEXT("GD_Camera"), TEXT("GD_Propeller_FL"), TEXT("GD_Propeller_RR") }) { const FString S(X); Part(Drone->PartMesh(X), FVector(S.Contains(TEXT("_F")) ? 0.8 : S.Contains(TEXT("_R")) && S.Len() > 9 ? -0.8 : 0, S.EndsWith(TEXT("L")) ? -1 : S.EndsWith(TEXT("R")) ? 1 : 0, 0.4), S == TEXT("GD_Hull") ? 0 : 5); }
	bool bCut = true; if (!bGun) for (const TCHAR* X : { TEXT("SM_Wreck_Hull"), TEXT("SM_Wreck_WingL"), TEXT("SM_Wreck_WingR") }) { UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/UAV/Wreck/%s.%s"), X, X)); bCut &= M != nullptr; const FString S(X); Part(M, S.EndsWith(TEXT("WingL")) ? FVector(-0.2, -1, 0.3) : S.EndsWith(TEXT("WingR")) ? FVector(-0.2, 1, 0.3) : FVector::ZeroVector, 6); }
	if (!bGun && !bCut) Part(Drone->PartMesh("UAV_Airframe"), FVector::ZeroVector, 0);
	if (!bGun) for (const TCHAR* X : { TEXT("UAV_Engine"), TEXT("UAV_Propeller"), TEXT("UAV_Elevon_L_Inner"), TEXT("UAV_Elevon_L_Outer"), TEXT("UAV_Elevon_R_Inner"), TEXT("UAV_Elevon_R_Outer") }) Part(Drone->PartMesh(X), FVector(-1, FString(X).Contains(TEXT("_L_")) ? -0.8 : FString(X).Contains(TEXT("_R_")) ? 0.8 : 0, 0.5), 7);
	Drone->HideModel(true); Drone->Jolt(2.6); const FVector At = Drone->HitAt;
	AltFx::Burst(GetWorld(), TEXT("NS_Sparks"), At + N * 0.4, N, 3.2); AltFx::Burst(GetWorld(), TEXT("NS_Impact"), At + N * 0.5, N, 2.2); Director->Debris->Chips(At, N, 26, FMath::Clamp(V.Size() * 0.5, 8.0, 26.0));
	if (WreckBits.Num()) Smoke = AltFx::Attach(TEXT("NS_Smoke"), WreckBits[0], 1); if (WreckBits.Num() && bGun && Arms) Arms->Ignite(At, 0.55, 14, WreckBits[0]);
	UE_LOG(LogAlt, Display, TEXT("Airframe broke into %d parts"), WreckBits.Num());
}
void AAltGameMode::Finish(bool bWin)
{
	bWon = bWin; State = EAltState::Result; LastTime = Mission->Time; LastPoints = int32(Drone->Skim.Score) + Director->Survived * 40 + Director->ShotDown * 260 + Smashed() + (bWin ? Mission->Bonus : 0); bRecord = false;
	if (bWin) bRecord = Save->Record(AltMissionInfo(Mission_).Id, LastTime, LastPoints); else Save->Points += LastPoints; Keep();
	if (bWin) { Audio->Voice(TEXT("V_Complete"), 1); Drone->bHeld = true; } Audio->bQuiet = true; Menu(int32(EAltPage::Result));
}

// ---- the menu, its background and the settings
void AAltGameMode::OpenPage(EAltPage P) { if (Shown) Shown->Go(P); }
void AAltGameMode::Keep() { if (Test.IsEmpty()) Save->Store(); }
void AAltGameMode::Fade(float Seconds) { if (APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager && Test.IsEmpty()) PC->PlayerCameraManager->StartCameraFade(1, 0, Seconds, FLinearColor(0.004f, 0.005f, 0.007f), false, false); }
// The film stands in for the world, so the world is not drawn behind it. That leaves the graphics chip almost idle in the menu.
void AAltGameMode::TendMenu()
{
	const bool bMenu = State == EAltState::Menu; Film.Want(bMenu && Save->bMotion && FApp::CanEverRender()); Film.Tick(); if (Audio) Audio->Menu(bMenu, Film.Moving()); if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->bDisableWorldRendering = bMenu && (Film.Moving() || AltUi::Picture(TEXT("title")));
}
void AAltGameMode::ApplySound() { AAltAudio::Levels(this, *Save); }
void AAltGameMode::ApplyScreen() { auto Set = [](const TCHAR* N, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(N)) C->Set(V, ECVF_SetByCode); }; Set(TEXT("r.VSync"), Save->bVSync); if (GEngine) GEngine->SetMaxFPS(Save->FpsLimit); }
void AAltGameMode::ResetSettings()
{
	const UAltSave* New = GetDefault<UAltSave>(); Save->bHints = New->bHints; Save->bMotion = New->bMotion; Save->bVSync = New->bVSync; Save->FpsLimit = New->FpsLimit; Save->PictureRows = New->PictureRows; Save->VolMaster = New->VolMaster; Save->VolMusic = New->VolMusic; Save->VolFx = New->VolFx; Save->VolVoice = New->VolVoice; Save->MouseSense = New->MouseSense; Save->PadSense = New->PadSense; Save->bInvertPitch = New->bInvertPitch; Save->bAssisted = New->bAssisted;
	AltInput::Tuning() = { Save->MouseSense, Save->PadSense, Save->bInvertPitch }; if (Drone) Drone->Controls.bAssisted = Save->bAssisted; SetQuality(New->Quality); ApplySound(); ApplyScreen(); Keep();
}
bool AAltGameMode::FullScreen() const { const UGameViewportClient* V = GetWorld()->GetGameViewport(); return V && V->Viewport && V->Viewport->IsFullscreen(); }
static const FIntPoint Windows[] = { { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } }; static const int32 Rows[] = { 0, 1440, 1080, 900, 720 };
static void Ask(FIntPoint To, EWindowMode::Type Mode) { UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr; if (!S) return; S->SetScreenResolution(To); S->SetFullscreenMode(Mode); S->ApplyResolutionSettings(false); S->ConfirmVideoMode(); S->SaveSettings(); }
void AAltGameMode::SetFullScreen(bool bOn) { if (!GEngine || !GEngine->GetGameUserSettings()) return; Ask(bOn ? GEngine->GetGameUserSettings()->GetDesktopResolution() : FIntPoint(1600, 900), bOn ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed); SetQuality(Save->Quality); }
FString AAltGameMode::SizeName() const
{
	FVector2D V(0, 0); if (const UGameViewportClient* G = GetWorld()->GetGameViewport()) G->GetViewportSize(V); if (!FullScreen()) return FString::Printf(TEXT("%.0f \u00D7 %.0f"), V.X, V.Y); return Save->PictureRows && Save->PictureRows < V.Y * 0.97 ? FString::Printf(TEXT("%dp"), Save->PictureRows) : FString(TEXT("Full"));
}
void AAltGameMode::NextSize(int32 By)
{
	FVector2D V(0, 0); GetWorld()->GetGameViewport()->GetViewportSize(V); if (FullScreen()) { TArray<int32> R; for (int32 X : Rows) if (X < V.Y * 0.97) R.Add(X); const int32 I = FMath::Max(0, R.Find(Save->PictureRows)); Save->PictureRows = R[(I - By + R.Num()) % R.Num()]; SetQuality(Save->Quality); Keep(); return; } // only sizes that change something on this screen
 int32 I = 0; for (int32 K = 0; K < UE_ARRAY_COUNT(Windows); ++K) if (FMath::Abs(Windows[K].X - V.X) < FMath::Abs(Windows[I].X - V.X)) I = K; Ask(Windows[(I + By + UE_ARRAY_COUNT(Windows)) % UE_ARRAY_COUNT(Windows)], EWindowMode::Windowed);
}
// The share of the screen's rows that the 3D picture is drawn with before it is scaled up.
float AAltGameMode::Finest() const { const float Full[] = { 55, 64, 72 }; float S = Full[FMath::Clamp(Save->Quality, 0, 2)]; FVector2D V(0, 0); if (const UGameViewportClient* G = GetWorld()->GetGameViewport()) G->GetViewportSize(V); if (Save->PictureRows > 0 && V.Y > Save->PictureRows) S = FMath::Max(30.f, S * Save->PictureRows / float(V.Y)); return S; }

// Holds 60 frames a second by drawing the 3D picture slightly smaller while a scene is heavy, and larger again when it is not. Text is not affected.
void AAltGameMode::KeepPace(float Dt)
{
	static const bool bFixed = FParse::Param(FCommandLine::Get(), TEXT("AltFixedSize")); const float Top = Finest();
	const float Ms = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); if (bFixed || Ms <= 0 || Ms > 200) return; GpuMs = GpuMs <= 0 ? Ms : FMath::Lerp(GpuMs, Ms, FMath::Clamp(Dt * 6, 0.f, 1.f)); DrawnSum += Drawn; ++DrawnN;
	if ((PaceClock += Dt) < 0.35f) return; PaceClock = 0; const float Was = Drawn; // steps far apart, so the picture never pumps
	if (GpuMs > 16.2f) Drawn -= GpuMs > 18.5f ? 4 : 2; else if (GpuMs < 15.3f) Drawn += 1; Drawn = FMath::Clamp(Drawn, Top * 0.8f, Top);
	if (Drawn != Was) if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))) C->Set(Drawn, ECVF_SetByCode);
}
void AAltGameMode::Tick(float Dt)
{
	Super::Tick(Dt); if (!Drone) return; TendMenu(); if (State == EAltState::Flying) SinceStart += Dt; if (State != EAltState::Menu) KeepPace(Dt); if (SinceCrash >= 0 && State != EAltState::Paused) SinceCrash += Dt; if (Arms) for (AAltFort* F : Arms->Forts) if (F && F->Plan == 0) F->Wind(Drone->Wind); if (Arms && Sky) { double In = 0; if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) for (const AAltRuins* R : Arms->Ruins) if (R) In = FMath::Max(In, R->Deep(PC->PlayerCameraManager->GetCameraLocation() / 100)); static bool bDeep = false; bDeep = bDeep ? In > 15 : In > 19; Sky->Shelter(FMath::Clamp(In / 8, 0.0, 1.0), bDeep); for (AAltRuins* R : Arms->Ruins) if (R) R->Daylight(bDeep && Weather_ != EAltWeather::Night && Mission_ != EAltMission::NightRaid); } if (Arms) { bool bIn = false; for (const AAltRuins* R : Arms->Ruins) bIn |= R && R->Within(Drone->State.Pos); if (bIn != Drone->bIndoors) { auto Set = [](const TCHAR* N, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(N)) C->Set(V, ECVF_SetByCode); }; Set(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), bIn ? 24 : 16); Drone->bIndoors = bIn; Arms->bNight = bIn || Weather_ == EAltWeather::Night || Mission_ == EAltMission::NightRaid; if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.EyeAdaptation.CachedLightingPreExposure"))) V->Set(bIn || Weather_ == EAltWeather::Night || Mission_ == EAltMission::NightRaid ? 3.f : 14.f, ECVF_SetByCode); } }
	if (Test == TEXT("crash"))
	{
		// photograph one crash: the hit, the parts, the smoke, the replay and the result
		Clock += Dt; if (Stage == 0 && Clock > 6) { ++Stage; const FVector From(1300, 675, 330), Rock(1750, 850, 330); Drone->ResetFlight(FTransform((Rock - From).Rotation(), From * 100), 45); }
		static const float When[] = { 0.10f, 0.45f, 1.1f, 2.7f }; if (Stage >= 1 && Stage <= 4 && Drone->bCrashed && SinceCrash >= When[Stage - 1]) { Shot(FString::Printf(TEXT("c%d"), Stage)); ++Stage; Clock = 0; }
		if (Stage == 5 && Drone->bReplay && Clock > 3) { Shot(TEXT("c5")); ++Stage; Clock = 0; } if (Stage == 6 && Clock > 5.8f) { Shot(TEXT("c6")); ++Stage; } if (Stage == 7 && State == EAltState::Result) { ++Stage; Clock = 0; } if (Stage == 8 && Clock > 3) { Shot(TEXT("c7")); ++Stage; Clock = 0; } if (Stage == 9 && Clock > 1) { ++Stage; UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); }
	}
	else if (Test == TEXT("zone")) RunZone(Dt); else if (Test.StartsWith(TEXT("ruins"))) { RunRuins(Dt); return; } else if (Test == TEXT("flow")) RunFlow(Dt); else if (Test.StartsWith(TEXT("keys"))) RunKeys(Dt); else if (Test == TEXT("sink")) RunSink(Dt); else if (Test == TEXT("film")) { RunFilm(Dt); return; } else if (Test == TEXT("pics")) { RunPics(Dt); return; } else if (Test == TEXT("ui")) RunUi(Dt); else if (Test == TEXT("menus")) RunMenus(Dt); else if (Test == TEXT("loop")) RunLoop(Dt); else if (Test == TEXT("window")) RunWindow(Dt); else if (Test == TEXT("sound")) RunSound(Dt); else if (Test == TEXT("clip")) RunClip(Dt); else if (Test.StartsWith(TEXT("guns"))) { RunGuns(Dt); return; } else if (!Test.IsEmpty() && Test != TEXT("menu")) { RunTest(Dt); return; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); auto Hit = [PC](EAltAct A) { return AltInput::Hit(PC, A); };
	if (State == EAltState::Menu)
	{
		Clock += Dt; const double A = 0.6 + Clock * 0.018; const FVector C(1750, 850, 300), P = C + FVector(FMath::Cos(A) * 1250, FMath::Sin(A) * 1250, 130); Eye->SetActorLocationAndRotation(P * 100, ((C + FVector(0, 0, 20)) - P).Rotation() + FRotator(0, -13, 0));
		if (Test == TEXT("menu")) { if (Clock > 7 && Stage == 0) { ++Stage; Shot(TEXT("menu")); } if (Clock > 8.5 && Stage == 1) { ++Stage; Shown->Go(EAltPage::Drones); } if (Clock > 9.5 && Stage == 2) { ++Stage; Shot(TEXT("drones")); } if (Clock > 11) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); } }
		return;
	}
	if (State == EAltState::Paused) return; // Esc, P and Menu are handled in Key()
	if (State == EAltState::Lost) { if (SinceCrash > 3.2 && !Drone->bReplay && !Drone->bReplayed) { ClearWreck(); Drone->StartReplay(); } if (SinceCrash > 2.0 && Drone->bReplayed || Hit(EAltAct::Skip) && SinceCrash > 0.6) Finish(false); if (Hit(EAltAct::Restart)) Restart(); return; }
	if (State != EAltState::Flying) return; if (Hit(EAltAct::Hints)) { Save->bHints = !Save->bHints; SinceStart = 100; Keep(); }
	if (Mission_ == EAltMission::FreeFlight)
	{
		// by hand at any time, and by itself at the fort: the wing cannot hover, so it gives way to the gun drone inside and takes over again outside
		if (Hit(EAltAct::ChangeDrone)) Swap(!Drone->Gun(), true); else if (const AAltFort* Fo = Save->Craft == 0 ? NearFort() : nullptr) { const FVector D = Drone->State.Pos - Fo->CentreM(); const double Far = D.Size2D(), In = -FVector::DotProduct(Drone->State.Vel, D.GetSafeNormal2D()), Early = 75 + FMath::Square(FMath::Max(0.0, In)) / 13; /* room to brake in */ const bool bNow = bInside ? (Far < 120 || Far < 290 && In > -2) && FMath::Abs(D.Z) < 100 : Far < Early && D.Z > -30 && D.Z < 60; if (bNow != bInside) { bInside = bNow; if (Drone->Gun() != bNow) Swap(bNow, false); } }
	}
	if (Hit(EAltAct::Restart)) Restart(); else if (!Drone->Gun() && Hit(EAltAct::DropPod)) Mission->ReleasePod(); if (Mission->bDone && Mission_ != EAltMission::FreeFlight) Finish(true);
}

void AAltGameMode::Shot(const FString& N) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("AltTests") / N + TEXT(".png"), true, false); }
void AAltGameMode::Say(const FString& W) { const FAltFlightState& S = Drone->State; UE_LOG(LogAlt, Display, TEXT("ALTTEST %s t=%.1f pos=(%.0f %.0f %.0f) speed=%.1f bank=%.0f climb=%.0f damage=%.2f battery=%.2f signal=%.2f"), *W, Clock, S.Pos.X, S.Pos.Y, S.Pos.Z, S.Airspeed, FMath::RadiansToDegrees(S.Bank()), FMath::RadiansToDegrees(S.ClimbAngle()), Drone->Damage.Total(), Drone->Battery.Left(0), Drone->Signal.Strength); }
void AAltGameMode::Autopilot(const FVector& To, double Thr) { Drone->Steer(To, Thr); }

void AAltGameMode::RunTest(float Dt)
{
	if (Test == TEXT("views")) { RunViews(Dt); return; }
	Clock += Dt; Drone->bScripted = true; FAltControls& C = Drone->Controls; auto At = [&](int32 S, float T) { if (Stage == S && Clock > T) { ++Stage; return true; } return false; }; auto Done = [] { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); };
	if (Test == TEXT("mission6")) { Raid(Dt); return; }
	if (Test == TEXT("leave")) { if (Clock > 1) { Done(); Test = TEXT("over"); } return; } // time for the last picture to be written
	if (Test == TEXT("fly"))
	{
		if (At(0, 3)) { Say(TEXT("level")); Shot(TEXT("1_level")); } if (At(1, 4)) { C.Roll = 0.7; C.Throttle = 0.7; } if (At(2, 7)) { Say(TEXT("right-turn")); Shot(TEXT("2_right")); C.Roll = -0.7; } if (At(3, 11)) { Say(TEXT("left-turn")); Shot(TEXT("3_left")); C.Roll = 0; C.Pitch = 0.6; } if (At(4, 14)) { Say(TEXT("climb")); Shot(TEXT("4_climb")); C.Pitch = 0; Drone->NextCamera(); } if (At(5, 16)) Shot(TEXT("5_nose")); if (At(6, 17)) Drone->NextCamera(); if (At(7, 19)) Shot(TEXT("6_cinematic"));
		if (At(8, 20)) { Drone->NextCamera(); const FVector From(1150, 600, 330), Rock(1750, 850, 330); Drone->ResetFlight(FTransform((Rock - From).Rotation(), From * 100), 45); C.Throttle = 0.8; } // straight at the Spire
		if (Stage == 9 && (Drone->bCrashed || Clock > 50)) { Say(Drone->bCrashed ? TEXT("crash-detected") : TEXT("CRASH-NOT-DETECTED")); Shot(TEXT("7_crash")); ++Stage; Clock = 100; }
		if (At(10, 102)) Drone->StartReplay(); if (At(11, 104)) { Say(Drone->bReplay ? TEXT("replay-running") : TEXT("REPLAY-FAILED")); Shot(TEXT("8_replay")); } if (At(12, 105)) Restart(); if (At(13, 107)) Say(Drone->bCrashed ? TEXT("RESTART-FAILED") : TEXT("restarted")); if (At(14, 108)) Done(); return;
	}
	if (Test == TEXT("impact"))
	{
		// a 45 m moon strikes the Massif ahead, then a smaller one breaks a floating shard
		static AActor* Shard = nullptr; Drone->bHeld = false; Autopilot(FVector(-600, -900, 420), 0.6);
		if (At(0, 1.5f)) { FHitResult H; if (GetWorld()->LineTraceSingleByChannel(H, FVector(-20000, -20000, 160000), FVector(-20000, -20000, -60000), ECC_WorldStatic)) Director->Send(H.ImpactPoint / 100, H.ImpactNormal, H.GetActor(), 45, 6); GetWorld()->GetFirstPlayerController()->GetHUD()->bShowHUD = false; GetWorld()->GetFirstPlayerController()->SetViewTarget(Eye); Eye->SetActorLocationAndRotation(FVector(-95000, -78000, 52000), (FVector(-20000, -20000, 30000) - FVector(-95000, -78000, 52000)).Rotation()); }
		if (At(1, 5)) Shot(TEXT("i1_incoming")); if (At(2, 7.9f)) Shot(TEXT("i2_hit")); if (At(3, 9.5f)) Shot(TEXT("i3_after")); if (At(4, 12)) { Shot(TEXT("i4_debris")); UE_LOG(LogAlt, Display, TEXT("ALTTEST debris=%d survived=%d"), Director->Debris->Live(), Director->Survived); }
		if (At(5, 13)) { double Best = 1e9; for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Shard")) { const double D = FVector::Dist(It->GetActorLocation() / 100, FVector(0, 0, 150)); if (D < Best && It->GetActorScale3D().X > 0.45) { Best = D; Shard = *It; } } if (Shard) { const FVector P = Shard->GetActorLocation() / 100; Director->Send(P + FVector(0, 0, 40), FVector::UpVector, Shard, 40, 4); const FVector E = P + FVector(-330, -200, 130); Eye->SetActorLocationAndRotation(E * 100, (P - E).Rotation()); } }
		if (At(6, 16.6f)) Shot(TEXT("i5_shard")); if (At(7, 18.4f)) Shot(TEXT("i6_break")); if (At(8, 21)) { Shot(TEXT("i7_fall")); UE_LOG(LogAlt, Display, TEXT("ALTTEST shard-hidden=%d debris=%d"), Shard && Shard->IsHidden(), Director->Debris->Live()); }
		if (At(9, 22)) { for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Collapse")) { const FVector P = It->GetActorLocation() / 100 + FVector(0, 0, 330), E = P + FVector(-750, -420, 60); Eye->SetActorLocationAndRotation(E * 100, (P - E).Rotation()); } } if (At(10, 23.5f)) { for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Collapse")) { Director->CollapsePeak(*It); break; } } if (At(11, 26)) Shot(TEXT("i8_collapse")); if (At(12, 28)) { UE_LOG(LogAlt, Display, TEXT("ALTTEST collapse debris=%d"), Director->Debris->Live()); Done(); } return;
	}
	if (Test == TEXT("poster"))
	{
		// one still for the title screen: a drone close by on the right, a moon breaking on the mountain behind it, nothing on the left
		static FVector E(-930, -760, 400), To(-330, -100, 330); const FVector F = (To - E).GetSafeNormal(), R = FVector(-F.Y, F.X, 0).GetSafeNormal(), U = FVector::CrossProduct(F, R);
		if (Stage == 0) { if (Clock < 1.5f) return; ++Stage; Clock = 0; Director->Difficulty = 0; GetWorld()->GetFirstPlayerController()->GetHUD()->bShowHUD = false; GetWorld()->GetFirstPlayerController()->SetViewTarget(Eye); Eye->SetActorLocationAndRotation(E * 100, F.Rotation()); FHitResult H; const FVector Hit = FVector(-200, -200, 0); if (GetWorld()->LineTraceSingleByChannel(H, FVector(Hit.X, Hit.Y, 1600) * 100, FVector(Hit.X, Hit.Y, -600) * 100, ECC_WorldStatic)) Director->Send(H.ImpactPoint / 100, H.ImpactNormal, H.GetActor(), 45, 6); }
		Drone->bHeld = false; const FVector P = E + F * (12.5 + Clock * 0.05) + R * 3.6 - U * 1.1; const FRotator Pose = (FRotationMatrix::MakeFromX(F * 0.75 + R * 0.62 + FVector(0, 0, 0.10)).ToQuat() * FRotator(0, 0, 24).Quaternion()).Rotator(); Drone->ResetFlight(FTransform(Pose, P * 100), 0); Drone->bHeld = true;
		if (At(1, 4)) Shot(TEXT("p1")); if (At(2, 6.6f)) Shot(TEXT("p2")); if (At(3, 7.4f)) Shot(TEXT("p3")); if (At(4, 8.6f)) Shot(TEXT("p4")); if (At(5, 10)) Shot(TEXT("p5")); if (At(6, 11)) Done(); return;
	}
	if (Test == TEXT("tunnel"))
	{
		// the delta wing flies through the tunnel in the Crag by hand-like steering, without the autopilot's fear of rock. Same numbers as SM_Mtn_Crag in Tools/Art/islands.py
		static TArray<FVector> Way; static int32 Next = 1, Roofed = 0, Ticks = 0; static double Tight = 1e9;
		if (Stage == 0)
		{
			if (Clock < 2) return; const AActor* Crag = nullptr; double Best = 1e18;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Mountain")) if (const UStaticMeshComponent* M = It->FindComponentByClass<UStaticMeshComponent>(); M && M->GetStaticMesh() && M->GetStaticMesh()->GetName() == TEXT("SM_Mtn_Crag") && It->GetActorLocation().SizeSquared() < Best) { Best = It->GetActorLocation().SizeSquared(); Crag = *It; }
			if (!Crag) { UE_LOG(LogAlt, Display, TEXT("ALTTEST FAIL no Crag in this level")); Done(); Test = TEXT("over"); return; }
			for (double G = -0.25; G < 1.3; G += 0.05) { const FVector Along(1240, 100, 0), Side = FVector(-100, 1240, 0).GetSafeNormal(); const double B = G > 0 && G < 1 ? 95 * FMath::Sin(PI * G) : 0; Way.Add(Crag->GetActorTransform().TransformPosition((FVector(-620, -60, 95 - 25 * G) + Along * G + Side * B) * 100) / 100); }
			Drone->ResetFlight(FTransform((Way[1] - Way[0]).Rotation(), Way[0] * 100), 40); C.bAssisted = true; Director->Difficulty = 0; ++Stage; Clock = 0; return;
		}
		const FVector P = Drone->State.Pos, V = Drone->State.Vel; while (Next < Way.Num() - 1 && FVector::DotProduct(Way[Next] - P, (Way[Next] - Way[Next - 1]).GetSafeNormal()) < 45) ++Next;
		const FVector D = Way[Next] - P; C.Roll = FMath::Clamp(FMath::FindDeltaAngleDegrees(V.Rotation().Yaw, D.Rotation().Yaw) / 22, -1.0, 1.0); C.Pitch = FMath::Clamp((D.Rotation().Pitch - V.Rotation().Pitch) / 9, -1.0, 1.0); C.Throttle = 0.5;
		FHitResult H; FCollisionQueryParams Q(TEXT("Tunnel"), true, Drone); if (GetWorld()->LineTraceSingleByChannel(H, P * 100, (P + FVector(0, 0, 90)) * 100, ECC_WorldStatic, Q)) { ++Roofed; for (int32 I = 0; I < 12; ++I) { const FVector R = FRotationMatrix::MakeFromX(V).TransformVector(FVector(0, FMath::Cos(I * PI / 6), FMath::Sin(I * PI / 6))); if (GetWorld()->LineTraceSingleByChannel(H, P * 100, (P + R * 90) * 100, ECC_WorldStatic, Q)) Tight = FMath::Min(Tight, double(H.Distance / 100)); } if (Roofed == 150) Shot(TEXT("tunnel")); } ++Ticks;
		const bool bThrough = Next >= Way.Num() - 2; if (bThrough || Drone->bCrashed || Clock > 70) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s flew the tunnel in the Crag: under rock for %.0f%% of the way, nearest wall %.0f m, %.0f m/s"), bThrough && !Drone->bCrashed && Roofed * 5 > Ticks ? TEXT("PASS") : TEXT("FAIL"), Ticks ? 100.0 * Roofed / Ticks : 0.0, Tight, V.Size()); Test = TEXT("leave"); Clock = 0; } return;
	}
	if (Test.StartsWith(TEXT("mission")))
	{
		// the autopilot must finish the mission: -AltTest=mission1 .. mission5
		if (Stage == 0) { ++Stage; StartMission(EAltMission(FMath::Clamp(FCString::Atoi(*Test.RightChop(7)), 1, 5))); Drone->bScripted = true; Drone->Controls.bAssisted = true; Clock = 0; } const FAltGoal* G = Mission->Goal(); static int32 Seen = -1; if (Mission->Step != Seen) { Seen = Mission->Step; Say(FString::Printf(TEXT("step-%d"), Seen)); if (Seen == 1) Shot(Test); }
		if (G) { FVector To = G->AtM; const FVector Off = Drone->State.Pos - G->AtM; if (G->Kind == EAltGoal::Beacon || G->Kind == EAltGoal::Scan) { const double Rad = G->RadiusM * 0.6, A = FMath::Atan2(Off.Y, Off.X) + 0.9; if (Off.Size2D() < G->RadiusM * 1.5) To = G->AtM + FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, 60); else To.Z += 70; } else if (G->Kind == EAltGoal::Gate && G->RadiusM < 100) { const double Al = FVector::DotProduct(Off, G->Dir); To = Al < -60 ? G->AtM - G->Dir * FMath::Min(130.0, -Al * 0.5) : G->AtM + G->Dir * 30; if (Al > 20) To = G->AtM - G->Dir * 220; } else if (G->Kind == EAltGoal::Drop) { To.Z += 75; if (FVector::Dist2D(AltGoal::FallTo(Drone->State.Pos, Drone->State.Vel * 0.95, G->AtM.Z), G->AtM) < 14) Mission->ReleasePod(); } Autopilot(To, 0.55); }
		if (Mission->bDone) { Say(TEXT("MISSION-COMPLETE")); UE_LOG(LogAlt, Display, TEXT("ALTTEST time=%.1f bonus=%d"), Mission->Time, Mission->Bonus); Done(); Test = TEXT("over"); } else if (Drone->bCrashed || Clock > 420) { Say(Drone->bCrashed ? TEXT("MISSION-CRASHED") : TEXT("MISSION-TIMEOUT")); Done(); Test = TEXT("over"); } return;
	}
	if (Test == TEXT("perfruins")) // in the middle of the cave, turning on the spot with both weapons firing
	{
		static bool bIn = false; if (!bIn && Clock > 1) { bIn = true; Drone->Craft = EAltCraft::Gun; Drone->SetCraft(EAltCraft::Gun, false); const FVector P = InRuins(57, -5, 31); Drone->ResetFlight(FTransform(FRotator::ZeroRotator, P * 100)); } if (bIn) { Drone->bTight = true; Drone->Steer(InRuins(57, -5, 31), 0.5); const double A = Clock * 0.35; Drone->AimAt(Drone->State.Pos + FVector(FMath::Cos(A), FMath::Sin(A), -0.12) * 20); Drone->bTrigger = Clock > 9 && FMath::Fmod(Clock, 2.f) < 1; static float Next = 12; if (Clock > Next) { Next = Clock + 5; Drone->bLaunch = true; } Drone->Damage = FAltDamage(); } if (Clock > 6) Frames.Add(Dt);
	}
	if (Test == TEXT("perf") || Test == TEXT("perfgun") || Test == TEXT("perfruins"))
	{
		const bool bGun = Test == TEXT("perfgun"); if (bGun) { const AAltFort* F = Arms->Forts.Num() ? Arms->Forts[0].Get() : nullptr; const FVector Mid = F ? F->CentreM() : FVector::ZeroVector; const double A = 3.7 + Clock * 0.21; Drone->Steer(Mid + FVector(FMath::Cos(A) * 34, FMath::Sin(A) * 34, 11), 0.7); Drone->AimAt(Mid + FVector(0, 0, 3)); if (Clock > 8) { Drone->bTrigger = FMath::Fmod(Clock, 2.f) < 1.2f; static float Next = 9; if (Clock > Next) { Next = Clock + 2.2f; Drone->bLaunch = true; } } if (Clock > 8) Frames.Add(Dt); }
		// 26 seconds of low flight round the main peaks with moons coming in; the first 8 seconds are warm-up
		static const FVector Path[] = { FVector(-700, 200, 260), FVector(200, 750, 260), FVector(1250, 500, 330), FVector(1700, 250, 330), FVector(900, -900, 300), FVector(-300, -800, 300) }; const FVector To = Path[Stage % 6]; if (!bGun && Test == TEXT("perf")) { if (FVector::Dist2D(To, Drone->State.Pos) < 160) ++Stage; Autopilot(To, 0.8); if (Clock > 8) Frames.Add(Dt); } if (static bool bShot = false; !bShot && Clock > 22 && FParse::Param(FCommandLine::Get(), TEXT("AltProfile"))) { bShot = true; GetWorld()->GetFirstPlayerController()->ConsoleCommand(TEXT("ProfileGPU")); } Director->Difficulty = 0.7; if (Drone->bCrashed) { Drone->ResetFlight(Start); }
		if (Clock > 34) { TArray<float> F = Frames; F.Sort(); double Sum = 0, Slow = 0; for (float X : F) Sum += X; const int32 N1 = FMath::Max(1, F.Num() / 100); for (int32 I = F.Num() - N1; I < F.Num(); ++I) Slow += F[I]; const FPlatformMemoryStats M = FPlatformMemory::GetStats(); FVector2D V; GetWorld()->GetGameViewport()->GetViewportSize(V); UE_LOG(LogAlt, Display, TEXT("ALTTEST perf quality=%d size=%.0fx%.0f frames=%d avg=%.1f fps low1=%.1f fps median=%.2f ms worst=%.1f ms drawn=%.0f memory=%.1f GB impacts=%d"), Save->Quality, V.X, V.Y, F.Num(), F.Num() / Sum, N1 / Slow, F[F.Num() / 2] * 1000, F.Last() * 1000, DrawnN ? DrawnSum / DrawnN : Drawn, M.UsedPhysical / 1073741824.0, Director->Impacts); Shot(TEXT("perf")); Test = TEXT("leave"); Clock = 0; }
	}
}

// Walks through the real game flow, with nobody at the keys: pause, crash, automatic replay, results, fly again, lost signal, return home.
void AAltGameMode::RunFlow(float Dt)
{
	Clock += Dt; static FVector Mark; static double FarM = 0; const double HomeAway = FVector::Dist2D(Drone->State.Pos, Drone->HomeM);
	static int32 Try = 0; static double FirstOff = 0, TurnedAt = -1; const double Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Drone->State.Vel.GetSafeNormal2D(), (Drone->HomeM - Drone->State.Pos).GetSafeNormal2D()), -1.0, 1.0)));
	auto Away = [&] { static const double Yaw[] = { 180, 90, -90, 135 }; Drone->ResetFlight(FTransform(FRotator(0, Yaw[Try], 0), FVector(Drone->HomeM.X - 6700, Drone->HomeM.Y, 400) * 100), 40); };
	auto Next = [&](bool bOk, const TCHAR* What) { Say(FString::Printf(TEXT("%s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), What)); ++Stage; Clock = 0; };
	switch (Stage)
	{
	case 0: if (Clock > 3) { Pause(true); Mark = Drone->State.Pos; ++Stage; Clock = 0; } break;
	case 1: if (Clock < 0.2f) Mark = Drone->State.Pos; /* the frame that pauses still finishes */ if (Clock > 2) { Shot(TEXT("f1_pause")); UE_LOG(LogAlt, Display, TEXT("ALTTEST moved %.3f m while paused, menu shown %d"), FVector::Dist(Mark, Drone->State.Pos), Shown.IsValid()); Next(State == EAltState::Paused && Shown.IsValid() && FVector::Dist(Mark, Drone->State.Pos) < 0.01, TEXT("pause-holds-still")); Mark = Drone->State.Pos; } break;
	case 2: if (Clock > 0.5f && State == EAltState::Paused) Pause(false); if (Clock > 2) { Next(State == EAltState::Flying && !Shown.IsValid() && FVector::Dist(Mark, Drone->State.Pos) > 10, TEXT("resume-flies-on")); const FVector From(1150, 600, 330), Rock(1750, 850, 330); Drone->ResetFlight(FTransform((Rock - From).Rotation(), From * 100), 45); } break;
	case 3: if (Drone->bCrashed || Clock > 40) Next(Drone->bCrashed && State == EAltState::Lost, TEXT("crash-ends-flight")); break;
	case 4: if (Drone->bReplay && Clock > 4 || Clock > 8) { Shot(TEXT("f2_replay")); Next(Drone->bReplay, TEXT("replay-starts-by-itself")); } break;
	case 5: if (State == EAltState::Result && Clock > 1 || Clock > 25) { Next(State == EAltState::Result && !bWon && Shown.IsValid(), TEXT("results-after-replay")); } break;
	case 6: if (Clock > 1.5f) { Shot(TEXT("f3_result")); ++Stage; Clock = 0; } break;
	case 7: if (Clock > 0.5f) { Restart(); ++Stage; Clock = 0; } break;
	case 8: if (Clock > 2) { Next(State == EAltState::Flying && !Drone->bCrashed && !Shown.IsValid() && Drone->Battery.UsedWh < 5, TEXT("fly-again")); Away(); } break;
	// four times out of range, each time facing another way: it must turn to face home, come closer and get the link back
	case 9: if (Clock > 0.5f && Drone->Signal.Link == EAltLink::Lost || Clock > 30) { Next(Drone->Signal.Link == EAltLink::Lost && Drone->bGoingHome, TEXT("signal-lost-return-home-on")); FarM = HomeAway; FirstOff = Off; TurnedAt = -1; if (!Try) Shot(TEXT("f4_lost")); } break;
	case 10:
		if (TurnedAt < 0 && Off < 12) { TurnedAt = Clock; if (!Try) Shot(TEXT("f5_home")); }
		if (Drone->Signal.Link != EAltLink::Lost || Drone->bCrashed || Clock > 120)
		{
			UE_LOG(LogAlt, Display, TEXT("ALTTEST started %.0f degrees off home, faced home after %.1f s, came from %.0f m to %.0f m"), FirstOff, TurnedAt, FarM, HomeAway);
			Next(!Drone->bCrashed && Drone->Signal.Link != EAltLink::Lost && TurnedAt >= 0 && HomeAway < FarM - 300, TEXT("turns-home-and-reconnects")); if (++Try < 4) { Away(); Stage = 9; }
		}
		break;
	case 11: UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); ++Stage; break;
	default: break;
	}
}

// Photograph the level: -AltTest=views -AltViews=x:y:z:tx:ty:tz;...  metres, camera then target. Files are view_0.png and so on.
void AAltGameMode::RunViews(float Dt)
{
	Clock += Dt;
	if (Views.IsEmpty()) { FString All; FParse::Value(FCommandLine::Get(), TEXT("AltViews="), All, false); TArray<FString> Each; All.ParseIntoArray(Each, TEXT(";")); for (const FString& V : Each) { TArray<FString> N; V.ParseIntoArray(N, TEXT(":")); TArray<double> D; for (const FString& X : N) D.Add(FCString::Atod(*X)); if (D.Num() >= 6) Views.Add(D); } if (Views.IsEmpty()) { FPlatformMisc::RequestExit(false); return; } GetWorld()->GetFirstPlayerController()->SetViewTarget(Eye); Clock = 0; Stage = 0; Drone->bHeld = true; Audio->bQuiet = true; if (AHUD* H = GetWorld()->GetFirstPlayerController()->GetHUD()) H->bShowHUD = false; }
	if (Views.IsValidIndex(Stage)) { const TArray<double>& V = Views[Stage]; const FVector A(V[0], V[1], V[2]), B(V[3], V[4], V[5]); Eye->SetActorLocationAndRotation(A * 100, (B - A).Rotation()); }
	if (Clock > (Stage == 0 ? 6 : 3)) { if (Views.IsValidIndex(Stage)) Shot(FString::Printf(TEXT("view_%d"), Stage)); ++Stage; Clock = 0; if (Stage > Views.Num()) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); FPlatformMisc::RequestExit(false); } }
}

// ---------------------------------------------------------------- the gun drone
const AAltFort* AAltGameMode::NearFort() const { const AAltFort* Best = nullptr; double D = 1e12; if (Arms) for (const AAltFort* F : Arms->Forts) if (F) if (const double X = FVector::DistSquared2D(F->CentreM(), Drone->State.Pos); X < D) { D = X; Best = F; } return Best; }
int32 AAltGameMode::Smashed() const { int32 N = 0; if (Arms) { for (const AAltFort* F : Arms->Forts) if (F) N += F->Broken * 2 + (F->CoresAtStart - F->Cores().Num()) * 250; for (const AAltRuins* R : Arms->Ruins) if (R) N += R->Broken * 2; } return N; }
FTransform AAltGameMode::FortStart(double Away, double Up, bool bRaid) const
{
	const AAltFort* F = !Arms || !Arms->Forts.Num() ? nullptr : bRaid ? Arms->Raid() : Arms->Forts[0].Get(); if (!F) return Start; const FVector Out = F->GetActorForwardVector(), P = F->CentreM() + Out * Away + FVector(0, 0, Up); return FTransform((-Out).Rotation(), P * 100);
}
void AAltGameMode::Swap(bool bGun, bool bByHand)
{
	Drone->SetCraft(bGun ? EAltCraft::Gun : EAltCraft::Wing, true); AltFx::Burst(GetWorld(), TEXT("NS_Hit"), Drone->State.Pos, FVector::UpVector, 1.6); Audio->Play(TEXT("S_Swap"), 0.7f); UE_LOG(LogAlt, Display, TEXT("Changed to the %s %s"), bGun ? TEXT("gun drone") : TEXT("delta wing"), bByHand ? TEXT("by hand") : TEXT("by itself"));
	if (AAltHUD* H = Cast<AAltHUD>(GetWorld()->GetFirstPlayerController()->GetHUD())) H->Announce(bGun ? TEXT("GUN DRONE") : TEXT("DELTA WING"), 2);
}

// Shows every weapon at work, one thing at a time, and checks each: -AltTest=guns, or gunsnight for the dark version.
void AAltGameMode::RunGuns(float Dt)
{
	Clock += Dt; Drone->bScripted = true; AAltFort* F = Arms->Forts.Num() ? Arms->Forts[0].Get() : nullptr; if (!F) { UE_LOG(LogAlt, Error, TEXT("ALTTEST no fort in this level")); FPlatformMisc::RequestExit(false); return; }
	const FTransform T = F->GetActorTransform(); auto At = [&](double X, double Y, double Z) { return T.TransformPosition(FVector(X, Y, Z) * 100) / 100; }; const bool bDark = Test.Contains(TEXT("night")); static int32 Before = 0, Fires = 0; static double Mark = 0; static FVector Spot;
	auto Next = [&](bool bOk, const FString& What) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What); ++Stage; Clock = 0; }; auto Pic = [&](const TCHAR* N) { Shot((bDark ? TEXT("n_") : TEXT("g_")) + FString(N)); }; auto Once = [&](float When) { return Clock >= When && Clock - Dt < When; };
	const FVector Post = At(40, 0, 7); const FAltFlightState& S = Drone->State; Drone->Lever.Forward = Drone->Lever.Right = Drone->Lever.Up = 0;
	switch (Stage)
	{
	case 0: if (Clock < Dt * 2) { if (bDark) SetWeather(EAltWeather::Night); Drone->ResetFlight(FTransform((At(0, 0, 4) - Post).Rotation(), Post * 100)); } Drone->AimAt(At(8, 0, 3)); if (Once(4)) { Pic(TEXT("1_hover")); Mark = FVector::Dist(S.Pos, Post); } if (Clock > 5) Next(Mark < 1.5, FString::Printf(TEXT("hover: drifted %.2f m, leaning %.1f degrees, throttle %.2f"), Mark, FMath::RadiansToDegrees(FMath::Acos(S.Rot.GetUpVector().Z)), Drone->Controls.Throttle)); break;
	case 1: Drone->AimAt(At(0, 0, 3)); Drone->Lever.Forward = Clock < 1.6f ? 1 : 0; if (Once(1.55f)) Mark = S.Vel.Size(); if (Clock > 5) Next(Mark > 8 && S.Vel.Size() < 0.8, FString::Printf(TEXT("moves and stops: %.1f m/s, then %.2f m/s"), Mark, S.Vel.Size())); break;
	case 2: if (Clock < Dt * 2) { Before = F->Standing(); Arms->Hits = 0; } Drone->AimAt(At(17, 6.5, 3.6)); Drone->bTrigger = Clock > 1 && Clock < 3.2f; if (Once(1.6f)) Pic(TEXT("2_guns")); if (Clock > 4) Next(Arms->Hits > 20 && F->Standing() < Before, FString::Printf(TEXT("guns: %d fired, %d hit, %d fort parts gone, heat %.2f"), Arms->Shots, Arms->Hits, Before - F->Standing(), Arms->Mag.Heat)); break;
	case 3: if (Clock < Dt * 2) { Before = F->Standing(); Mark = Arms->Blasts; } Drone->AimAt(At(17, 7.6, 3.4)); if (Once(0.6f)) Drone->bLaunch = true; if (Once(0.78f)) Pic(TEXT("3_rocket")); if (Arms->Blasts > Mark && Spot.IsZero()) { Spot = FVector(1); Clock = 10; } if (Once(10.10f)) Pic(TEXT("4_blast")); if (Once(10.9f)) Pic(TEXT("5_after")); if (Clock > 13.5f || Clock > 8 && Clock < 9) Next(Arms->Blasts > Mark && Before - F->Standing() > 8, FString::Printf(TEXT("rocket: %d fort parts gone, %d loose, %d fires"), Before - F->Standing(), Director->Debris->Live(), Arms->Fires())); break;
	case 4: if (Clock < Dt * 2) { Before = Arms->Blasts; const FVector P = At(12, -1, 10); Drone->ResetFlight(FTransform((At(7.6, 7.6, 1) - P).Rotation(), P * 100)); } Drone->AimAt(At(7.75, 7.7, 0.5)); Drone->bTrigger = Clock > 1.5f && Clock < 3.6f; if (Once(2.6f)) Pic(TEXT("6_drums")); if (Once(4.2f)) Pic(TEXT("7_fire")); if (Clock > 7) Next(Arms->Blasts > Before, FString::Printf(TEXT("fuel: %d explosions from bullets, %d fires, %d cores left"), Arms->Blasts - Before, Arms->Fires(), F->Cores().Num())); break;
	case 5: if (Clock < Dt * 2) { Before = F->Cores().Num(); const FVector P = At(12, 0, 3.2); Drone->ResetFlight(FTransform((At(-6.5, 0, 1.5) - P).Rotation(), P * 100)); } Drone->AimAt(At(-6.5, 0, 1.4)); if (Once(1.5f)) Pic(TEXT("8_core")); if (Once(2) || Once(2.7f) || Once(3.4f)) Drone->bLaunch = true; if (Once(4.4f)) Pic(TEXT("9_corehit")); if (Clock > 9) { Pic(TEXT("10_ruin")); Next(F->Cores().Num() < Before, FString::Printf(TEXT("core in the keep: %d left, %d parts of the fort still standing"), F->Cores().Num(), F->Standing())); } break;
	case 6: if (Clock < Dt * 2) { if (!bDark) SetWeather(EAltWeather::Night); const FVector P = At(46, 14, 9); Drone->ResetFlight(FTransform((At(0, 0, 3) - P).Rotation(), P * 100)); } Drone->AimAt(At(2, 0, 3)); if (Once(4)) Pic(TEXT("11_dark")); if (Once(4.5f)) Drone->SetNightVision(true); if (Once(7)) Pic(TEXT("12_nightvision")); if (Clock > 8) { const bool bOn = Drone->bNightVision; Drone->SetNightVision(false); Drone->bTorch = true; Next(bOn, TEXT("night vision switches on")); } break;
	case 7: Drone->AimAt(At(12, 4, 2)); if (Once(3)) Pic(TEXT("13_torch")); if (Clock > 4) { Before = Drone->State.Pos.Z; Drone->bTorch = false; Drone->SetCraft(EAltCraft::Wing, true); Next(!Drone->Gun(), TEXT("changes to the delta wing")); } break;
	case 8: Autopilot(FVector(-900, 0, 260), 0.8); if (Once(1.2f)) Pic(TEXT("14_wing")); if (Clock > 6) { const bool bOk = !Drone->bCrashed && S.Airspeed > 25; Drone->SetCraft(EAltCraft::Gun, true); Next(bOk, FString::Printf(TEXT("the wing flies away at %.0f m/s"), S.Airspeed)); } break;
	case 9: if (Clock > 5) Next(!Drone->bCrashed && S.Vel.Size() < 1, FString::Printf(TEXT("back to the gun drone, stopped in the air at %.2f m/s"), S.Vel.Size())); break;
	case 10: if (Clock < Dt * 2) { const FVector P = At(40, 6.5, 2.6); Drone->ResetFlight(FTransform((At(17, 6.5, 2.6) - P).Rotation(), P * 100)); Drone->State.Vel = -F->GetActorForwardVector() * 24; } Drone->Lever.Forward = 1; Drone->AimAt(At(0, 6.5, 2.6)); if (Drone->bCrashed && Mark != -7) { Mark = -7; Clock = 20; } if (Once(20.5f)) Pic(TEXT("15_crash")); if (Clock > 22 || Clock > 8 && Clock < 10) Next(Drone->bCrashed && WreckBits.Num() > 6, FString::Printf(TEXT("a fast hit breaks the gun drone into %d parts"), WreckBits.Num())); break;
	default: if (Clock > 1) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); } break;
	}
}

// The autopilot flies the whole raid by the player's rules: fly to a spot with a view of each core, then use rockets.
void AAltGameMode::Raid(float Dt)
{
	Clock += Dt; Drone->bScripted = true; if (Stage == 0) { ++Stage; StartMission(EAltMission::NightRaid); Clock = 0; return; } AAltFort* F = Arms->Raid(); if (!F || Test == TEXT("over")) return;
	const TArray<FVector> C = F->Cores(); static int32 Seen = -1; if (C.Num() != Seen) { Seen = C.Num(); Say(FString::Printf(TEXT("cores-%d"), Seen)); }
	if (F->Plan == 1)
	{
		// the way in, then a stop with a view of each core
		static int32 Leg = 0, Stop = 0; static TArray<FVector> Way; const FVector P = Drone->State.Pos, Stops[] = { InRuins(-24, 4.5, 34), InRuins(44, -2, 30), InRuins(57, -5, 31), InRuins(68, -4, 31), InRuins(76, -8, 31), InRuins(84, -5, 31) }; if (!Way.Num()) { Way = Stop == 0 ? TArray<FVector>{ Stops[0] } : Arms->Ruins[0]->Path(P, Stops[Stop], Drone); if (!Way.Num()) { UE_LOG(LogAlt, Display, TEXT("ALTTEST no way to stop %d"), Stop); Way = { P }; } Leg = 0; } int32 Best = -1; double Near = 32;
		for (int32 I = 0; I < C.Num(); ++I) { FHitResult H; FCollisionQueryParams Q(TEXT("Sight"), true, Drone); const double D = FVector::Dist(P, C[I]); if (D < Near && Stop >= 1 && Drone->bIndoors && (!GetWorld()->LineTraceSingleByChannel(H, P * 100, C[I] * 100, ECC_WorldDynamic, Q) || H.GetActor() == F)) { Near = D; Best = I; } }
		if (Best >= 0) { Drone->Steer(P, 0.5); Drone->AimAt(C[Best]); static double Next = 0; const bool bAimed = FVector::DotProduct((Drone->AimAtM - P).GetSafeNormal(), (C[Best] - P).GetSafeNormal()) > 0.995; Drone->bTrigger = Near < 16 && bAimed; if (Near >= 16 && bAimed && Clock > Next) { Next = Clock + 1.6; Drone->bLaunch = true; } static double Stuck = 0; static int32 Was = -1; if (Was != C.Num()) { Was = C.Num(); Stuck = Clock; } if (Clock - Stuck > 14) { Stuck = Clock + 6; if (Stop < 5) { ++Stop; Way.Reset(); } } if (Clock < Stuck) Follow(Way.Num() ? Way : TArray<FVector>{ P }, Leg); }
		else { Drone->bTrigger = false; if (Follow(Way, Leg, 2)) { Stop = Stop < 5 ? Stop + 1 : 2; Way.Reset(); } }
	}
	else if (C.Num()) { const FVector G = C[0]; const double A = FMath::DegreesToRadians(F->GetActorRotation().Yaw) + 0.5 * FMath::Sin(Clock * 0.05); const FVector Post = G + FVector(FMath::Cos(A) * 34, FMath::Sin(A) * 34, 24); Drone->Steer(Post, 0.8); if (FVector::Dist(Post, Drone->State.Pos) < 14) { Drone->AimAt(G); static double Next = 0; if (Clock > Next) { Next = Clock + 1.4; Drone->bLaunch = true; } } }
	if (Mission->bDone) { Say(TEXT("MISSION-COMPLETE")); UE_LOG(LogAlt, Display, TEXT("ALTTEST time=%.1f bonus=%d rockets=%d standing=%d"), Mission->Time, Mission->Bonus, Arms->Launched, F->Standing()); } else if (Drone->bCrashed || Clock > 260) Say(Drone->bCrashed ? TEXT("MISSION-CRASHED") : TEXT("MISSION-TIMEOUT")); else return;
	UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false);
}

// Free flight in the delta wing: near the fort it must become the gun drone by itself, and outside again the wing.
void AAltGameMode::RunZone(float Dt)
{
	Clock += Dt; Drone->bScripted = true; const AAltFort* F = Arms->Forts.Num() ? Arms->Forts[0].Get() : nullptr; if (!F) return; const FVector C = F->CentreM(), Out = F->GetActorForwardVector(); const double Far = FVector::Dist2D(Drone->State.Pos, C);
	auto Next = [&](bool bOk, const FString& What) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What); ++Stage; Clock = 0; };
	switch (Stage)
	{
	case 0: if (Clock < Dt * 2) Drone->ResetFlight(FTransform((-Out).Rotation(), (C + Out * 420 + FVector(0, 0, 40)) * 100), 42); Drone->Steer(C + FVector(0, 0, 32), 0.6); if (Drone->Gun() || Drone->bCrashed || Clock > 25) Next(Drone->Gun() && !Drone->bCrashed, FString::Printf(TEXT("became the gun drone %.0f m from the fort"), Far)); break;
	case 1: Drone->Steer(C + FVector(0, 0, 32), 0.6); if (const bool bThere = Drone->State.Vel.Size() < 1.5 && Far < 12; Clock > 9 && bThere || Drone->bCrashed || Clock > 25) /* it changes over 200 m out, so it needs time to arrive */ Next(!Drone->bCrashed && bThere, FString::Printf(TEXT("braked and is hovering %.0f m from the middle at %.1f m/s"), Far, Drone->State.Vel.Size())); break;
	case 2: Drone->Steer(C + Out * 400 + FVector(0, 0, 70), 0.8); if (!Drone->Gun() || Drone->bCrashed || Clock > 30) Next(!Drone->Gun() && !Drone->bCrashed, FString::Printf(TEXT("became the delta wing again at %.0f m"), Far)); break;
	case 3: Drone->Steer(C + Out * 900 + FVector(0, 0, 160), 0.8); if (Clock > 6) Next(!Drone->bCrashed && Drone->State.Airspeed > 26, FString::Printf(TEXT("and flies on at %.0f m/s"), Drone->State.Airspeed)); break;
	default: if (Clock > 0.5f) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Clock = -1e6; FPlatformMisc::RequestExit(false); } break;
	}
}

FVector AAltGameMode::InRuins(double X, double Y, double Z) const { const AAltFort* F = Arms ? Arms->Raid() : nullptr; return F ? F->GetActorTransform().TransformPosition(FVector(22 - X, 5 - Y, Z - 30) * 100) / 100 : FVector::ZeroVector; } // the sample level's own metres
bool AAltGameMode::Follow(const TArray<FVector>& Way, int32& At, double Near)
{
	const FVector P = Drone->State.Pos, To = Way[FMath::Min(At, Way.Num() - 1)]; Drone->bTight = true; Drone->Steer(To, 0.45); Drone->AimAt(To + (Way[FMath::Min(At + 1, Way.Num() - 1)] - To).GetSafeNormal() * 12); if (FVector::Dist(P, To) < Near) { if (At + 1 >= Way.Num()) return true; ++At; } return false;
}

// The Dark Ruins from the outside in: the wing arrives, turns into the gun drone at the door, flies in, and breaks things. -AltTest=ruins, or ruinsnight.
void AAltGameMode::RunRuins(float Dt)
{
	Clock += Dt; Drone->bScripted = true; AAltFort* F = Arms->Raid(); AAltRuins* R = Arms->Ruins.Num() ? Arms->Ruins[0].Get() : nullptr; if (!F || F->Plan != 1 || !R) { UE_LOG(LogAlt, Error, TEXT("ALTTEST no ruins in this level")); FPlatformMisc::RequestExit(false); return; }
	const bool bDark = Test.Contains(TEXT("night")); static int32 Before = 0, Leg = 0; static double Top = 0; static FVector Spot; static TArray<FVector> Way; auto Fly = [&](const FVector& To) { if (!Way.Num()) { Way = R->Path(Drone->State.Pos, To, Drone); FString W; for (const FVector& P : Way) { const FVector L = F->GetActorTransform().InverseTransformPosition(P * 100) / 100; W += FString::Printf(TEXT("(%.0f %.0f %.0f) "), 22 - L.X, 5 - L.Y, L.Z + 30); } UE_LOG(LogAlt, Display, TEXT("ALTTEST way in %d legs: %s"), Way.Num(), *W); if (!Way.Num()) return false; } return Follow(Way, Leg, 2); }; const FAltFlightState& S = Drone->State; const FVector Door = F->CentreM(), Out = F->GetActorForwardVector();
	auto Next = [&](bool bOk, const FString& What) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What); ++Stage; Clock = 0; Leg = 0; Way.Reset(); Drone->bTrigger = false; }; auto Pic = [&](const TCHAR* N) { Shot((bDark ? TEXT("rn_") : TEXT("r_")) + FString(N)); }; auto Once = [&](float When) { return Clock >= When && Clock - Dt < When; };
	switch (Stage)
	{
	case 0: if (Clock < Dt * 2) { if (bDark) SetWeather(EAltWeather::Night); Drone->ResetFlight(FTransform((-Out).Rotation(), (Door + Out * 380 + FVector(0, 0, 45)) * 100), 42); } Drone->Steer(Door + FVector(0, 0, 14), 0.6); if (Once(4)) Pic(TEXT("1_approach")); { const AAltFort* Fo = NearFort(); const double Far = FVector::Dist2D(S.Pos, Door); const double In = -FVector::DotProduct(S.Vel, (S.Pos - Door).GetSafeNormal2D()); if (Fo == F && Far < 75 + FMath::Square(FMath::Max(0.0, In)) / 13 && !Drone->Gun()) Swap(true, false); if (Drone->Gun() || Drone->bCrashed || Clock > 25) Next(Drone->Gun() && !Drone->bCrashed, FString::Printf(TEXT("the wing becomes the gun drone %.0f m from the door"), Far)); } break;
	case 1: { const bool bThere = Follow({ InRuins(-14, 4, 36), InRuins(10, 4.5, 31.5) }, Leg); if (Once(3.0f)) Pic(TEXT("2_front")); if (bThere || Clock > 25) { Pic(TEXT("3_door")); Next(bThere && !Drone->bCrashed && Drone->Damage.Total() < 0.01, FString::Printf(TEXT("hovers at the door after %.0f s, damage %.2f"), Clock, Drone->Damage.Total())); } } break;
	case 2: { Top = FMath::Max(Top, S.Vel.Size()); const bool bThere = Fly(InRuins(57, -5, 31)); if (Once(3.5f)) Pic(TEXT("4_corridor")); if (Drone->bCrashed || bThere || Clock > 40) { Pic(TEXT("5_cave")); Next(bThere && !Drone->bCrashed && Drone->bIndoors, FString::Printf(TEXT("flew through the corridor into the cave: %s, signal %.2f, wind %.1f m/s, top %.1f m/s"), Drone->bIndoors ? TEXT("indoors") : TEXT("NOT indoors"), Drone->Signal.Strength, Drone->Wind.Size(), Top)); } } break;
	case 3: if (Clock < Dt * 2) { Before = R->Broken; Spot = FVector::ZeroVector; } if (Spot.IsZero() && Clock > 0.1f) { double D = 1e9; FHitResult H; FCollisionQueryParams Q(TEXT("Aim"), true, Drone); for (int32 I = 0; I < 1500; ++I) { const FVector Dir = FMath::VRand(); if (GetWorld()->LineTraceSingleByChannel(H, S.Pos * 100, (S.Pos + Dir * 25) * 100, ECC_WorldDynamic, Q) && H.GetActor() == R && R->Tough(H.GetComponent()) > 0 && R->Tough(H.GetComponent()) < 90 && H.Distance > 400 && FMath::Abs(Dir.Z) < 0.5 && H.Distance < D) { D = H.Distance; Spot = H.ImpactPoint / 100; } } } Drone->Steer(InRuins(57, -5, 31), 0.5); Drone->AimAt(Spot); Drone->bTrigger = Clock > 1.6f && Clock < 4; if (Once(2.0f)) Pic(TEXT("6_guns")); if (Clock > 5) Next(R->Broken > Before, FString::Printf(TEXT("bullets break %d things in the ruins, %d of %d rounds hit"), R->Broken - Before, Arms->Hits, Arms->Shots)); break;
	case 4: if (Clock < Dt * 2) { Before = R->Broken + F->Cores().Num() * 1000; const TArray<FVector> C = F->Cores(); double D = 1e9; for (const FVector& P : C) if (const double X = FVector::Dist(P, S.Pos); X < D && X > 7) { D = X; Spot = P; } } Drone->Steer(InRuins(56, -4, 30.5), 0.5); Drone->AimAt(Spot); if (Once(1.4f) || Once(2.6f) || Once(3.8f)) Drone->bLaunch = true; if (Once(1.75f)) Pic(TEXT("7_rocket")); if (Once(4.6f)) Pic(TEXT("8_blast")); if (Clock > 8) { Pic(TEXT("9_after")); Next(R->Broken + F->Cores().Num() * 1000 != Before && F->Cores().Num() < 4, FString::Printf(TEXT("rockets: %d cores left, %d things broken, %d fires, %d loose parts"), F->Cores().Num(), R->Broken, Arms->Fires(), Director->Debris->Live())); } break;
	case 5: if (Once(0.2f)) Drone->SetNightVision(true); Drone->Steer(InRuins(60, -5, 31), 0.5); Drone->AimAt(InRuins(78, 2, 33)); if (Once(2.5f)) Pic(TEXT("10_nightvision")); if (Clock > 3.5f) { Drone->SetNightVision(false); Next(true, TEXT("night vision inside")); } break;
	case 6: { Drone->AimAt(InRuins(76, 4, 33)); Drone->Steer(InRuins(60, -5, 31), 0.5); if (Once(2)) Pic(TEXT("11_arch")); if (Clock > 3) Next(!Drone->bCrashed, TEXT("still flying")); } break;
	case 7: // rubble rained on it and blasts from above: whatever happens, it must still be in the room afterwards
	{
		static int32 Drops = 0, Landed = 0; if (Clock < Dt * 2) Drops = Landed = 0; Drone->Damage = FAltDamage(); Drone->Steer(InRuins(57, -5, 31), 0.5);
		if (Clock < 6 && Clock > Drops * 0.1f) { if (Director->Debris->Add(Director->Debris->Rock(Drops), FTransform(FMath::VRand().Rotation(), (S.Pos + FVector(FMath::FRandRange(-0.8, 0.8), FMath::FRandRange(-0.8, 0.8), 2.2)) * 100, FVector(FMath::FRandRange(0.5, 1.3))), FVector(0, 0, -9), FVector::ZeroVector, 8, true)) ++Landed; if (Drops % 12 == 6) Arms->Blast(S.Pos + FVector(0, 0, 6), FVector::UpVector, 6.2, nullptr); ++Drops; }
		if (Clock > 11) { const FVector In = R->GetActorTransform().InverseTransformPosition(S.Pos * 100) / 100; FHitResult H; FCollisionQueryParams Q(TEXT("Seen"), true, Drone); const bool bSeen = !GetWorld()->LineTraceSingleByObjectType(H, InRuins(57, -5, 31) * 100, S.Pos * 100, FCollisionObjectQueryParams(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic)), Q); const double Off = FVector::Dist(S.Pos, InRuins(57, -5, 31)); Next(bSeen && Off < 3 && !Drone->bCrashed && Landed > 40, FString::Printf(TEXT("%d rocks and 5 blasts on top of it: %.1f m from its place"), Landed, Off)); }
	} break;
	case 8: { const bool bThere = Fly(InRuins(-12, 4.5, 34)); if (Once(5)) Pic(TEXT("12_wayout")); if (bThere || Drone->bCrashed || Clock > 45) Next(bThere && !Drone->bCrashed && !Drone->bIndoors, FString::Printf(TEXT("flew out again in %.0f s"), Clock)); } break;
	default: if (Clock > 1) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); } break;
	}
}
