#include "AltGameMode.h"
#include "AltMenu.h"
#include "AltArms.h"
#include "AltAudio.h"
#include "AltDrone.h"
#include "AltFort.h"
#include "AltPlanet.h"
#include "AltRuins.h"
#include "AltSave.h"
#include "Altitude.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Films the title background in the real game: the drones fly, shoot and dodge with their own physics, only the camera is placed by hand.
// -AltTest=film -AltShot=1..9 writes raw frames to Saved/Film/shot<N>.bgra and the sounds that were played to the log. Tools/film.sh cuts it together.
struct FAltReel { TUniquePtr<FArchive> Out; int32 W = 0, H = 0, Frames = 0; };
static FAltReel Reel;

void AAltGameMode::RunFilm(float Dt)
{
	static int32 N = 1, Every = 1, Tick_ = 0; static double Length = 8, Lead = 2.5; static TArray<FVector> Way; static int32 Next = 1; static AActor* Rock = nullptr; static FVector Fixed = FVector::ZeroVector; static FDelegateHandle Got; if (Test == TEXT("over")) return;
	Drone->bScripted = true; Director->Difficulty = 0; Clock += Dt; const bool bFirst = Stage == 0; const FAltFlightState& S = Drone->State; const float Was = Clock - Dt; auto Once = [&](double T) { return Clock >= Lead + T && Was < Lead + T; }; const double T = Clock - Lead, U = FMath::Clamp(T / Length, 0.0, 1.0);
	auto Look = [&](const FVector& At, const FRotator& R, double Fov) { Eye->SetActorLocationAndRotation(At * 100, R); Eye->GetCameraComponent()->SetFieldOfView(Fov); };
	// beside the drone: metres ahead, to the right and above it, looking so many degrees off its heading
	auto Follow = [&](const FVector& A, const FVector& B, double YawA, double YawB, double Pitch, double Fov, double Head) { const double E = U * U * (3 - 2 * U); const FVector O = FMath::Lerp(A, B, E), F(FMath::Cos(Head), FMath::Sin(Head), 0), R(-F.Y, F.X, 0); const FVector P = S.Pos + F * O.X + R * O.Y + FVector(0, 0, O.Z); Look(P, FRotator(Pitch, FMath::RadiansToDegrees(Head) + FMath::Lerp(YawA, YawB, E), 0), Fov); };
	static double Head = 0; const double Real = FMath::Atan2(S.Vel.Y, S.Vel.X); if (!bFirst && !Drone->Gun()) Head += FMath::FindDeltaAngleRadians(Head, Real) * FMath::Min(1.0, Dt * 1.6);
	auto Wing = [&](const FVector& At, const FVector& To, double Speed) { Drone->ResetFlight(FTransform((To - At).Rotation(), At * 100), Speed); Head = FMath::Atan2((To - At).Y, (To - At).X); };
	const AAltFort* Fort = Arms->Forts.Num() ? Arms->Forts[0].Get() : nullptr; auto InFort = [&](double X, double Y, double Z) { return Fort ? Fort->GetActorTransform().TransformPosition(FVector(X, Y, Z) * 100) / 100 : FVector::ZeroVector; }; auto Aim = [&] { return Drone->AimYaw; };
	if (bFirst)
	{
		if (Clock < 1.2f) return; ++Stage; Clock = 0; FParse::Value(FCommandLine::Get(), TEXT("AltShot="), N); FParse::Value(FCommandLine::Get(), TEXT("AltEvery="), Every); N = FMath::Clamp(N, 1, 9); const double Lengths[] = { 8, 8, 6, 7, 7, 7, 8, 9, 5 }; Length = Lengths[N - 1]; const int32 Sky_[] = { 3, 0, 3, 3, 3, 4, 3, 3, 3 }; if (N == 2) Lead = 7.4; FPostProcessSettings& Lens = Eye->GetCameraComponent()->PostProcessSettings; if (N == 6) { Lens.bOverride_AutoExposureBias = true; Lens.AutoExposureBias = 2.4f; }
		const bool bGun = N == 3 || N == 4 || N == 6 || N == 9; Save->Craft = bGun; Drone->SetCraft(bGun ? EAltCraft::Gun : EAltCraft::Wing, false); SetWeather(EAltWeather(Sky_[N - 1])); APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC->GetHUD()->bShowHUD = false; PC->SetViewTarget(Eye);
		for (const TCHAR* C : { TEXT("r.ScreenPercentage"), TEXT("r.MotionBlur.TargetFPS") }) if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(C)) V->Set(C[2] == 'S' ? 100.f : 30.f, ECVF_SetByCode); AAltAudio::bNotes = true;
		if (N == 1) Wing(FVector(830, -800, 365), FVector(-1400, -790, 385), 40);
		if (N == 2)
		{
			const AActor* Crag = nullptr; double Best = 1e18; for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Mountain")) if (const UStaticMeshComponent* M = It->FindComponentByClass<UStaticMeshComponent>(); M && M->GetStaticMesh() && M->GetStaticMesh()->GetName() == TEXT("SM_Mtn_Crag") && It->GetActorLocation().SizeSquared() < Best) { Best = It->GetActorLocation().SizeSquared(); Crag = *It; }
			if (Crag) for (double G = -0.25; G < 1.3; G += 0.05) { const FVector Along(1240, 100, 0), Side = FVector(-100, 1240, 0).GetSafeNormal(); const double B = G > 0 && G < 1 ? 95 * FMath::Sin(PI * G) : 0; Way.Add(Crag->GetActorTransform().TransformPosition((FVector(-620, -60, 95 - 25 * G) + Along * G + Side * B) * 100) / 100); } if (Way.Num()) Wing(FMath::Lerp(Way[3], Way[4], 0.5), Way[6], 44); Next = 5;
		}
		if (N == 3 || N == 9) Drone->ResetFlight(FTransform((InFort(17, 6, 3) - InFort(33, -5, 6)).Rotation(), InFort(33, -5, 6) * 100));
		if (N == 4) Drone->ResetFlight(FTransform((InFort(17, 6, 3) - InFort(50, 4, 8)).Rotation(), InFort(50, 4, 8) * 100));
		if (N == 5) { double Best = 1e9; for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Shard")) { const double D = FVector::Dist(It->GetActorLocation() / 100, FVector(0, 0, 150)); if (D < Best && It->GetActorScale3D().X > 0.45) { Best = D; Rock = *It; } } if (Rock) { Fixed = Rock->GetActorLocation() / 100; Fixed.Z += 0; const FVector E = Fixed + FVector(330, -270, 92), F = FVector(-0.774, 0.633, 0), R(-F.Y, F.X, 0), V = R * 0.93 + F * 0.36, P = E + F * 62 + FVector(0, 0, -7); Wing(P - V * 40 * 5.2, P, 40); Way.Add(P + V * 900); } }
		if (N == 6) { Drone->ResetFlight(FTransform((InRuins(57, -5, 31) - InRuins(41, -2, 30.6)).Rotation(), InRuins(41, -2, 30.6) * 100)); Drone->bTorch = true; Arms->bNight = true; }
		if (N == 7) { for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag("Collapse")) Rock = *It; if (Rock) { Fixed = Rock->GetActorLocation() / 100 + FVector(0, 0, 330); Wing(Fixed + FVector(-390, -430, -35), Fixed + FVector(180, 60, 10), 42); } }
		if (N == 8) Wing(FVector(-1500, -1500, 300), FVector(1500, -1900, 330), 38);
		UE_LOG(LogAlt, Display, TEXT("FILM shot %d, %.1f s"), N, Length); return;
	}
	Drone->bTrigger = false; FAltControls& C = Drone->Controls;
	switch (N)
	{
	case 1: { Autopilot(FVector(-1400, -790, 385), 0.62); if (Clock >= Lead - 1.6 && Was < Lead - 1.6) { FHitResult H; const FVector Hit(-160, -230, 0); if (GetWorld()->LineTraceSingleByChannel(H, FVector(Hit.X, Hit.Y, 1600) * 100, FVector(Hit.X, Hit.Y, -600) * 100, ECC_WorldStatic)) Director->Send(H.ImpactPoint / 100, H.ImpactNormal, H.GetActor(), 45, 5.4); } Follow(FVector(-11.5, 5.2, 1.5), FVector(-9.5, 6.4, 2.0), -43, -47, -4, 60, Head); } break;
	case 2: if (Way.Num()) { while (Next < Way.Num() - 1 && FVector::DotProduct(Way[Next] - S.Pos, (Way[Next] - Way[Next - 1]).GetSafeNormal()) < 45) ++Next; const FVector D = Way[Next] - S.Pos; C.bAssisted = true; C.Roll = FMath::Clamp(FMath::FindDeltaAngleDegrees(S.Vel.Rotation().Yaw, D.Rotation().Yaw) / 22, -1.0, 1.0); C.Pitch = FMath::Clamp((D.Rotation().Pitch - S.Vel.Rotation().Pitch) / 9, -1.0, 1.0); C.Throttle = 0.6; Follow(FVector(-10, -2.6, 1.3), FVector(-8.5, -3.2, 1.7), 4, 2, -3, 72, Head); } break;
	case 3: Drone->AimAt(FMath::Lerp(InFort(17, 7.5, 3.4), InFort(17, 0.5, 3.6), U)); Drone->Lever.Right = 0.10; Drone->bTrigger = T > 0.5 && T < 3.0 || T > 3.7 && T < 6.2; Follow(FVector(-8.4, -2.7, 1.5), FVector(-7.2, -3.1, 2.0), 1, 3, -6, 58, Aim()); break;
	case 9: { Drone->AimAt(FMath::Lerp(InFort(17, 7.5, 3.4), InFort(17, 2.5, 3.6), U)); Drone->bTrigger = T > 0.3 && T < 2.4 || T > 2.9 && T < 4.7; const FVector E = FMath::Lerp(InFort(26.4, -6.8, 4.3), InFort(27.0, -8.6, 4.9), U); Look(E, FRotator((S.Pos - E).Rotation().Pitch + 1, (S.Pos - E).Rotation().Yaw - 11, 0), 56); } break;
	case 4: { Drone->AimAt(T < 1.4 ? InFort(17, 7.6, 3.4) : T < 2.8 ? InFort(17, 1.5, 3.2) : InFort(7.6, 7.6, 1.2)); Drone->Lever.Right = -0.06; if (Once(0.5) || Once(1.0) || Once(2.0) || Once(2.5) || Once(3.7) || Once(4.2)) Drone->bLaunch = true; const FVector E = FMath::Lerp(InFort(36, 25, 4.0), InFort(31, 27, 5.2), U); FRotator L = (InFort(20, 4.5, 4.6) - E).Rotation(); L.Yaw -= 8; L.Pitch += 3; Look(E, L, 64); } break;
	case 5: if (Rock) { Autopilot(Way[0], 0.7); if (Clock >= Lead - 0.6 && Was < Lead - 0.6) Director->Send(Fixed + FVector(0, 0, 40), FVector::UpVector, Rock, 40, 3.6); const FVector E = Fixed + FMath::Lerp(FVector(336, -262, 90), FVector(318, -280, 98), U); Look(E, FRotator((Fixed - E).Rotation().Pitch + 5, (Fixed - E).Rotation().Yaw - 9, 0), 56); } break;
	case 6: { const TArray<FVector> Cores = Arms->Raid() ? Arms->Raid()->Cores() : TArray<FVector>(); FVector Best = InRuins(60, -5, 31); double D0 = 40; for (const FVector& X : Cores) if (const double D = FVector::Dist(X, S.Pos); D < D0) { D0 = D; Best = X; } if (T < 0.2 || Fixed.IsZero()) Fixed = Best; Drone->AimAt(Fixed); Drone->Lever.Forward = T < 3 ? 0.06 : 0; Drone->Lever.Right = 0; Drone->Lever.Up = 0; Drone->bTrigger = T > 0.8 && T < 2.8 || T > 3.4 && T < 4.4; if (Once(5.0)) Drone->bLaunch = true; Follow(FVector(-4.2, -1.5, 1.0), FVector(-3.8, -1.7, 1.2), 3, 4, -4, 70, Aim()); } break;
	case 7: if (Rock) { Autopilot(Fixed + FVector(420, -20, 20), 0.75); if (Once(1.6)) Director->CollapsePeak(Rock); Follow(FVector(-12, -4.8, 1.0), FVector(-10.5, -5.6, 1.6), 9, 14, 4, 62, Head); } break;
	default: Autopilot(FVector(1500, -1900, 330), 0.55); Follow(FVector(-12, -6.5, 1.2), FVector(-3.5, -10.5, 1.0), 24, 62, -2, 56, Head); break;
	}
	if (Clock < Lead) return; static bool bRoll = false; if (!bRoll) { bRoll = true; IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("Film")), true); Reel.Out.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Film/shot%d.bgra"), N)))); Got = UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W, int32 H, const TArray<FColor>& P) { if (!Reel.Out) return; Reel.W = W; Reel.H = H; ++Reel.Frames; Reel.Out->Serialize((void*)P.GetData(), int64(P.Num()) * 4); }); AAltAudio::NotesFrom = GetWorld()->GetTimeSeconds(); }
	if (T < Length) { if (Tick_++ % Every == 0) FScreenshotRequest::RequestScreenshot(false); }
	else if (T > Length + 0.2) { UGameViewportClient::OnScreenshotCaptured().Remove(Got); Reel.Out.Reset(); UE_LOG(LogAlt, Display, TEXT("FILM %d frames of %dx%d, drone %s"), Reel.Frames, Reel.W, Reel.H, Drone->bCrashed ? TEXT("CRASHED") : TEXT("fine")); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); }
}

// Takes the pictures on the mission cards, the weather choice and the Drones page. -AltTest=pics writes them to Saved/AltTests/pic_*.png; Tools/film.sh pictures crops them for the menu.
void AAltGameMode::RunPics(float Dt)
{
	static int32 I = -1; static FVector From = FVector::ZeroVector, To = FVector::ZeroVector; static double Speed = 40; if (Test == TEXT("over")) return; Drone->bScripted = true; Director->Difficulty = 0; Clock += Dt; const FAltFlightState& S = Drone->State; APlayerController* PC = GetWorld()->GetFirstPlayerController();
	auto Look = [&](const FVector& At, const FVector& Of, double Fov, double Yaw = 0, double Pitch = 0) { FRotator R = (Of - At).Rotation(); R.Yaw += Yaw; R.Pitch += Pitch; Eye->SetActorLocationAndRotation(At * 100, R); Eye->GetCameraComponent()->SetFieldOfView(Fov); };
	auto Fly = [&](const FVector& At, const FVector& Dir, double V, double Secs) { Speed = V; To = At; From = At - Dir.GetSafeNormal() * V * Secs; Drone->ResetFlight(FTransform(Dir.Rotation(), From * 100), V); To = At + Dir.GetSafeNormal() * 900; };
	const AAltFort* Fort = Arms->Forts.Num() ? Arms->Forts[0].Get() : nullptr; auto InFort = [&](double X, double Y, double Z) { return Fort ? Fort->GetActorTransform().TransformPosition(FVector(X, Y, Z) * 100) / 100 : FVector::ZeroVector; }; const double Shoot = 3.4; static FVector Goal = FVector::ZeroVector; static FVector Dir = FVector::ForwardVector;
	static const TCHAR* Names[] = { TEXT("w0"), TEXT("w1"), TEXT("w2"), TEXT("w3"), TEXT("w4"), TEXT("RingRun"), TEXT("ScanRuin"), TEXT("SensorPod"), TEXT("Rescue"), TEXT("NightRaid"), TEXT("Wing"), TEXT("Gun"), TEXT("FreeFlight") };
	if (I < 0 && Clock < 1.5f) return; const bool bNew = I < 0 || Clock > Shoot + 0.5;
	if (bNew)
	{
		if (++I >= UE_ARRAY_COUNT(Names)) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); return; } Clock = 0; Save->Craft = I == 11; const EAltMission M = I == 5 ? EAltMission::RingRun : I == 6 ? EAltMission::ScanRuin : I == 7 ? EAltMission::SensorPod : I == 8 ? EAltMission::Rescue : I == 9 ? EAltMission::NightRaid : EAltMission::FreeFlight;
		const int32 Skies[] = { 0, 1, 2, 3, 4, 3, 0, 0, 3, 4, 3, 3, 0 }; Weather_ = EAltWeather(Skies[I]); StartMission(M); Director->Difficulty = 0; PC->GetHUD()->bShowHUD = false; PC->SetViewTarget(Eye); Drone->bScripted = true; Drone->CameraMode = EAltCamera::Chase; Goal = Mission->Goals.Num() ? Mission->Goals[0].AtM : FVector::ZeroVector; Dir = FVector(0.8, 0.6, 0);
		if (I < 5) Drone->SetActorHiddenInGame(true); if (I == 5) Fly(Goal + FVector(-46, -20, 6), FVector(1, 0.25, 0), 40, Shoot); if (I == 6) { Dir = FVector(0.7, -0.7, 0); Fly(Goal + FVector(-18, 34, 17), Dir, 38, Shoot); } if (I == 7) { Dir = FVector(0.9, 0.4, 0); Fly(Goal + FVector(-70, -30, 62), Dir, 40, Shoot); } if (I == 8) { Dir = FVector(0.75, 0.66, 0); Fly(Goal + FVector(-26, -46, 26), Dir, 38, Shoot); }
		if (I == 9) { Drone->bTorch = true; Drone->ResetFlight(FTransform((InRuins(4, 4, 34) - InRuins(-30, 3, 39)).Rotation(), InRuins(-30, 3, 39) * 100)); } if (I == 10) Fly(FVector(-900, -1500, 330), FVector(0.93, -0.36, 0.02), 40, Shoot); if (I == 11) Drone->ResetFlight(FTransform((InFort(17, 6, 5) - InFort(38, -7, 11)).Rotation(), InFort(38, -7, 11) * 100)); if (I == 12) Fly(FVector(-1200, -900, 330), FVector(0.9, 0.42, 0), 42, Shoot);
	}
	const FVector V = S.Vel.GetSafeNormal2D(), R(-V.Y, V.X, 0);
	if (I < 5) Look(FVector(-1250, -900, 380), FVector(300, 200, 250), 58); else if (I == 5) { Autopilot(To, 0.6); Look(S.Pos - V * 11 - R * 5 + FVector(0, 0, 2.6), S.Pos + V * 26 + FVector(0, 0, 0.5), 62); }
	else if (I == 6) { Autopilot(To, 0.55); Look(Goal + FVector(-58, 62, 20), Goal + FVector(4, -2, 5), 52); } else if (I == 7) { Autopilot(To, 0.55); Look(S.Pos - V * 13 - R * 6 + FVector(0, 0, 6), S.Pos + V * 40 - FVector(0, 0, 15), 64); } else if (I == 8) { Autopilot(To, 0.55); Look(S.Pos - V * 15 - R * 6 + FVector(0, 0, 4), S.Pos + V * 30, 64); }
	else if (I == 9) { Drone->AimAt(InRuins(6, 4, 33)); Drone->Lever.Forward = Drone->Lever.Right = Drone->Lever.Up = 0; Look(S.Pos + (InRuins(-8, -4, 2) - InRuins(0, 0, 0)), S.Pos + (InRuins(6, 2, -1.2) - InRuins(0, 0, 0)), 66); } else if (I == 10) { Autopilot(To, 0.55); Look(S.Pos - FVector(0.88, 0.47, 0) * 7.4 + FVector(0, 0, 1.6), S.Pos, 40); }
	else if (I == 11) { Drone->AimAt(InFort(17, 6, 5)); Drone->Lever.Forward = Drone->Lever.Right = Drone->Lever.Up = 0; Look(S.Pos - FVector(0.30, 0.95, 0) * 6.6 + FVector(0, 0, 1.3), S.Pos + FVector(0, 0, -0.1), 38); } else { Autopilot(To, 0.6); Look(S.Pos - V * 13 - R * 6.5 + FVector(0, 0, 2.2), S.Pos + V * 22 + FVector(0, 0, 1), 60, 6); }
	if (Clock >= Shoot && Clock - Dt < Shoot) { UE_LOG(LogAlt, Display, TEXT("PICTURE %s %s"), Names[I], Drone->bCrashed ? TEXT("CRASHED") : TEXT("ok")); Shot(FString(TEXT("pic_")) + Names[I]); }
}

// Opens every page, looks for words or buttons that leave the screen or lie on each other, and takes a picture of each. -AltTest=ui, at any window size.
void AAltGameMode::RunUi(float Dt)
{
	static float Run = 0; Run += Dt; static int32 Bad = 0; static const FString Name = [] { FString S(TEXT("ui")); FParse::Value(FCommandLine::Get(), TEXT("AltName="), S); return S; }(); auto Go = [&](float T) { if (Run > T) { ++Stage; Run = 0; return true; } return false; };
	static int32 Did = -1; auto Once = [&] { if (Run <= 0.4f || Did == Stage) return false; Did = Stage; return true; };
	auto Look = [&](const TCHAR* Page)
	{
		Shot(Name + TEXT("_") + Page); if (!Shown) { ++Bad; UE_LOG(LogAlt, Display, TEXT("ALTTEST FAIL %s is not shown"), Page); return; } const FVector2f S = Shown->Size; int32 Out = 0, Over = 0; const TArray<FBox2f>& B = Shown->Seen;
		for (const FBox2f& X : B) if (X.Min.X < 20 || X.Min.Y < 10 || X.Max.X > S.X - 20 || X.Max.Y > S.Y - 8) { ++Out; UE_LOG(LogAlt, Display, TEXT("ALTTEST   words leave the screen at %.0f %.0f to %.0f %.0f"), X.Min.X, X.Min.Y, X.Max.X, X.Max.Y); }
		for (int32 I = 0; I < B.Num(); ++I) for (int32 K = I + 1; K < B.Num(); ++K) { const FBox2f O = B[I].Overlap(B[K]); if (O.bIsValid && O.GetSize().X > 2 && O.GetSize().Y > 2) { ++Over; UE_LOG(LogAlt, Display, TEXT("ALTTEST   words overlap at %.0f %.0f, %.0f x %.0f"), O.Min.X, O.Min.Y, O.GetSize().X, O.GetSize().Y); } }
		for (const FBox2f& X : B) for (const SAltMenu::FItem& I : Shown->Items) if (I.R.IsInside(X.GetCenter()) && (X.Min.X < I.R.Min.X - 1 || X.Max.X > I.R.Max.X + 1)) { ++Out; UE_LOG(LogAlt, Display, TEXT("ALTTEST   words are wider than button %s"), *I.Id); }
		for (int32 I = 0; I < Shown->Items.Num(); ++I) { const FBox2f& R = Shown->Items[I].R; if (R.Min.X < 0 || R.Min.Y < 0 || R.Max.X > S.X || R.Max.Y > S.Y) { ++Out; UE_LOG(LogAlt, Display, TEXT("ALTTEST   button %s leaves the screen"), *Shown->Items[I].Id); } for (int32 K = I + 1; K < Shown->Items.Num(); ++K) { const FBox2f O = R.Overlap(Shown->Items[K].R); if (O.bIsValid && O.GetSize().X > 2 && O.GetSize().Y > 2) { ++Over; UE_LOG(LogAlt, Display, TEXT("ALTTEST   buttons %s and %s overlap"), *Shown->Items[I].Id, *Shown->Items[K].Id); } } }
		Bad += Out + Over; UE_LOG(LogAlt, Display, TEXT("ALTTEST %s %s at %.0f x %.0f units: %d words, %d buttons, %d off the screen, %d overlapping"), Out + Over ? TEXT("FAIL") : TEXT("PASS"), Page, S.X, S.Y, B.Num(), Shown->Items.Num(), Out, Over);
	};
	auto Fresh = [&] { Drone->bScripted = false; Director->Difficulty = 0; };
	switch (Stage)
	{
	case 0: if (Run > 3.4f && Film.Moving() || Run > 9) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s the film is moving"), Film.Moving() ? TEXT("PASS") : TEXT("FAIL")); Look(TEXT("1_home")); ++Stage; Run = 0; } break;
	case 1: if (Once()) { Save->Points = 4310; Save->Parts = { "Heater" }; Save->BestTime.Add("RingRun", 141.6f); Save->BestScore.Add("RingRun", 1240); Shown->Go(EAltPage::Missions); Shown->Aim(TEXT("m_ScanRuin")); } if (Go(1.4f)) Look(TEXT("2_missions")); break;
	case 2: if (Once()) { Shown->Chosen = EAltMission::FreeFlight; Shown->Go(EAltPage::Brief); } if (Go(1.4f)) Look(TEXT("3_briefing")); break;
	case 3: if (Once()) { Shown->Back(); Shown->Chosen = EAltMission::NightRaid; Shown->Go(EAltPage::Brief); } if (Run > 0.7f && Shown) Shown->Aim(TEXT("b_wing")); if (Go(1.4f)) Look(TEXT("4_briefing_raid")); break;
	case 4: if (Once()) { Shown->Back(); Shown->Back(); Shown->Go(EAltPage::Drones); } if (Go(1.4f)) Look(TEXT("5_drones")); break;
	case 5: if (Once()) { Shown->Back(); Shown->Go(EAltPage::Settings); Shown->Aim(TEXT("s_music")); } if (Go(1.4f)) Look(TEXT("6_settings")); break;
	case 6: if (Once()) { Shown->Back(); Shown->Go(EAltPage::Controls); Shown->Aim(TEXT("k_Up")); } if (Go(1.4f)) Look(TEXT("7_controls")); break;
	case 7: if (Once()) { Weather_ = EAltWeather::Dusk; StartMission(EAltMission::RingRun); Fresh(); } if (Go(4.4f)) Shot(Name + TEXT("_8_flight_wing")); break;
	case 8: if (Once()) SinceStart = 30; if (Run > 0.5f) { Drone->bMouseFly = true; Drone->MouseYaw = FMath::Atan2(Drone->State.Vel.Y, Drone->State.Vel.X) + 0.20; Drone->MousePitch = Drone->State.ClimbAngle() + 0.05; } if (Go(2)) { Shot(Name + TEXT("_9_flight_hints")); } break;
	case 9: if (Once()) Pause(true); if (Go(1.4f)) Look(TEXT("10_pause")); break;
	case 10: if (Once()) { Pause(false); Mission->Time = 128.4; Drone->Skim.Score = 640; Finish(true); } if (Go(2)) Look(TEXT("11_complete")); break;
	case 11: if (Once()) { Save->Craft = 1; StartMission(EAltMission::NightRaid); Fresh(); bPadLast = true; } if (Go(4.4f)) Shot(Name + TEXT("_12_flight_gun")); break;
	case 12: if (Once()) { bPadLast = false; Drone->Hurt(50, FVector::ForwardVector); } if (Go(1.6f)) Shot(Name + TEXT("_13_crash")); break;
	case 13: if (Once()) { Drone->CrashSpeed = 41; Finish(false); } if (Go(2)) Look(TEXT("14_lost")); break;
	default: if (Run > 1.5f && Test == TEXT("ui")) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %d faults in the pages"), Bad); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("leave"); FPlatformMisc::RequestExit(false); } break;
	}
}

// Watches the point where the title film starts again: every frame there is compared with the one before. A black frame, a stop or a jump shows up as a number. -AltTest=loop
void AAltGameMode::RunLoop(float Dt)
{
	static TArray<FColor> Old; static TArray<float> Step; static float Dark = 1e9f; static double Began = 0; static FDelegateHandle Got; static bool bOn = false; if (Test == TEXT("over")) return; if (Began == 0) Began = FPlatformTime::Seconds();
	if (!bOn && Film.At() > 47.5) { bOn = true; UE_LOG(LogAlt, Display, TEXT("ALTTEST watching from %.2f s"), Film.At()); Got = UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W, int32 H, const TArray<FColor>& P) { double D = 0, L = 0; int32 N = 0; for (int32 I = 0; I < P.Num(); I += 37) { L += P[I].G; if (Old.Num() == P.Num()) D += FMath::Abs(int32(P[I].G) - Old[I].G); ++N; } if (Old.Num() == P.Num()) Step.Add(D / N); Dark = FMath::Min(Dark, float(L / N)); Old = P; }); }
	const bool bNear = Film.At() > 47.5 || Film.Turns > 0 && Film.At() < 1.5; if (bOn && Film.Turns < 2 && !bNear) { Old.Reset(); return; } if (bOn && bNear) { FScreenshotRequest::RequestScreenshot(FString(TEXT("loop")), true, false); return; }
	if (!bOn && FPlatformTime::Seconds() - Began < 130) return; UGameViewportClient::OnScreenshotCaptured().Remove(Got); TArray<float> S = Step; S.Sort(); const float Mid = S.Num() ? S[S.Num() / 2] : 0, Most = S.Num() ? S.Last() : 0; int32 Still = 0, Run = 0; for (float X : Step) { Run = X < 0.02f ? Run + 1 : 0; Still = FMath::Max(Still, Run); }
	UE_LOG(LogAlt, Display, TEXT("ALTTEST %s the loop: %d frames, usual change %.2f, largest %.2f, longest stop %d frames, darkest %.0f, film started again %d times"), Step.Num() > 40 && Most < FMath::Max(4.f, Mid * 4) && Still <= 3 && Film.Turns == 2 ? TEXT("PASS") : TEXT("FAIL"), Step.Num(), Mid, Most, Still, Dark, Film.Turns); FString L; for (float X : Step) L += FString::Printf(TEXT("%.1f "), X); UE_LOG(LogAlt, Display, TEXT("ALTTEST steps %s"), *L); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false);
}

// Changes window, full screen, size and frame limit on the real screen and measures what comes of it. -AltTest=window, with a real window.
void AAltGameMode::RunWindow(float Dt)
{
	static float Run = 0; static int32 At_ = 0, N = 0; static double From = 0; static FVector2D Was; if (Test == TEXT("over")) return; Run += Dt; ++N; FVector2D V(0, 0); GetWorld()->GetGameViewport()->GetViewportSize(V); auto Tell = [&](bool bOk, const FString& T) { UE_LOG(LogAlt, Display, TEXT("ALTTEST %s %s | %.0f x %.0f, %s, drawn at %.0f%%"), bOk ? TEXT("PASS") : TEXT("FAIL"), *T, V.X, V.Y, FullScreen() ? TEXT("full screen") : TEXT("window"), Finest()); ++At_; Run = 0; N = 0; From = FPlatformTime::Seconds(); Was = V; };
	const float Rate = N / FMath::Max(0.001, FPlatformTime::Seconds() - From); static float Top0 = 0;
	switch (At_)
	{
	case 0: if (Run > 3) { Tell(!FullScreen(), TEXT("starts in a window")); NextSize(1); } break;
	case 1: if (Run > 2.5f) { Tell(V != Was && !FullScreen(), TEXT("the next window size")); SetFullScreen(true); } break;
	case 2: if (Run > 4) { Tell(FullScreen() && V.X > 1400, TEXT("full screen")); Top0 = Finest(); Save->PictureRows = 0; NextSize(-1); } break;
	case 3: if (Run > 1) { Tell(Save->PictureRows > 0 && Save->PictureRows < V.Y && Finest() < Top0, TEXT("a coarser picture in full screen: ") + SizeName()); NextSize(1); Save->FpsLimit = 30; ApplyScreen(); } break;
	case 4: if (Run > 1 && N > 5 && From > 0 && Run < 1.1f) { N = 0; From = FPlatformTime::Seconds(); } if (Run > 4) { Tell(FMath::Abs(Rate - 30) < 2, FString::Printf(TEXT("a limit of 30 gives %.1f fps"), Rate)); Save->FpsLimit = 0; ApplyScreen(); } break;
	case 5: if (Run > 1 && Run < 1.05f) { N = 0; From = FPlatformTime::Seconds(); } if (Run > 4) { Tell(Rate > 55, FString::Printf(TEXT("no limit, with VSync, gives %.1f fps in the menu"), Rate)); SetFullScreen(false); } break;
	default: if (Run > 3) { Tell(!FullScreen(), TEXT("back in a window")); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); }
	}
}

// Records what the speakers get: the menu with music, with each volume at zero, the menu's own sounds, and a flight. -AltTest=sound, without -nosound. Tools/Art/listen.py reads the files.
void AAltGameMode::RunSound(float Dt)
{
	static float Run = 0; static int32 N = -1; if (Test == TEXT("over")) return; Run += Dt; struct FPart { const TCHAR* Name; float Secs; TFunction<void()> Do; }; const FPart Parts[] = {
		{ TEXT("1_menu"), 5, [] {} }, { TEXT("2_no_music"), 3, [this] { Save->VolMusic = 0; ApplySound(); } }, { TEXT("3_no_effects"), 3, [this] { Save->VolMusic = 0.7f; Save->VolFx = 0; ApplySound(); } }, { TEXT("4_nothing"), 3, [this] { Save->VolMusic = 0.7f; Save->VolFx = 1; Save->VolMaster = 0; ApplySound(); } },
		{ TEXT("5_clicks"), 2, [this] { Save->VolMaster = 1; Save->VolMusic = 0; ApplySound(); for (int32 I = 0; I < 4; ++I) { FTimerHandle H; GetWorldTimerManager().SetTimer(H, [this, I] { if (Shown) Shown->Press(I == 3 ? EKeys::Enter : EKeys::Down, false); }, 0.3f + 0.4f * I, false); } } }, { TEXT("6_flight"), 4, [this] { StartMission(EAltMission::FreeFlight); } }, { TEXT("7_flight_half"), 3, [this] { Save->VolFx = 0.25f; ApplySound(); } }, { TEXT("8_paused"), 2, [this] { Pause(true); } } };
	if (N < 0 && Run < 4) return; if (N >= 0 && Run < Parts[N].Secs) return; const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AltTests/"));
	if (N >= 0) UAudioMixerBlueprintLibrary::StopRecordingOutput(this, EAudioRecordingExportType::WavFile, FString(TEXT("sound_")) + Parts[N].Name, Dir); if (++N >= UE_ARRAY_COUNT(Parts)) { UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FTimerHandle H; GetWorldTimerManager().SetTimer(H, [] { FPlatformMisc::RequestExit(false); }, 1, false); if (State == EAltState::Paused) Pause(false); return; }
	Parts[N].Do(); Run = 0; UAudioMixerBlueprintLibrary::StartRecordingOutput(this, Parts[N].Secs);
}

// Films the menu itself while keys are pressed, for showing it to others. -AltTest=clip writes Saved/Film/menu.bgra; Tools/film.sh clip makes the video.
void AAltGameMode::RunClip(float Dt)
{
	static double Began = 0, Next = 0; static int32 Step = 0; static FDelegateHandle Got; if (Test == TEXT("over") || !Shown || !Film.Moving()) return; const double Now = FPlatformTime::Seconds(); if (Began == 0) { if (Film.At() < 6.2) return; Began = Next = Now; IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("Film")), true); Reel.Out.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir() / TEXT("Film/menu.bgra")))); Got = UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W, int32 H, const TArray<FColor>& P) { if (!Reel.Out) return; Reel.W = W; Reel.H = H; ++Reel.Frames; Reel.Out->Serialize((void*)P.GetData(), int64(P.Num()) * 4); }); }
	const double T = Now - Began; if (Now >= Next) { Next += 1.0 / 30; FScreenshotRequest::RequestScreenshot(FString(TEXT("clip")), true, false); } using E = EKeys; struct FTap { double At; FKey K; };
	static const TArray<FTap> L = { { 12, E::Down }, { 12.7, E::Down }, { 13.4, E::Down }, { 14.1, E::Up }, { 14.6, E::Up }, { 15.1, E::Up }, { 16, E::Enter }, { 17.4, E::Right }, { 18.1, E::Right }, { 18.8, E::Down }, { 19.6, E::Enter }, { 21.6, E::Left }, { 22.6, E::Escape }, { 23.3, E::Escape }, { 24.3, E::Down }, { 24.7, E::Down }, { 25.3, E::Enter }, { 26.4, E::Right }, { 27, E::Down }, { 27.4, E::Down }, { 28.6, E::Escape }, { 29.4, E::Down }, { 30, E::Enter }, { 31, E::Down }, { 31.4, E::Down }, { 32.6, E::Escape } };
	if (Step < L.Num() && T >= L[Step].At) { bPadLast = false; if (L[Step].K == E::Escape) GoBack(); else Shown->Press(L[Step].K, false); ++Step; }
	if (T > 36) { UGameViewportClient::OnScreenshotCaptured().Remove(Got); Reel.Out.Reset(); UE_LOG(LogAlt, Display, TEXT("FILM %d frames of %dx%d in %.2f s"), Reel.Frames, Reel.W, Reel.H, T); UE_LOG(LogAlt, Display, TEXT("ALTTEST done")); Test = TEXT("over"); FPlatformMisc::RequestExit(false); }
}
