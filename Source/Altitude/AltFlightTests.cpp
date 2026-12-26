#include "AltFlightModel.h"
#include "AltInput.h"
#include "AltSave.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
static constexpr auto AltFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

static FAltFlightState Fly(double Seconds, FAltControls C, FAltFlightState S = {}, FAltDamage D = {}, FVector Wind = FVector::ZeroVector, double Base = 3000)
{
	const FAltAirframe A;
	for (double T = 0; T < Seconds; T += 1.0 / 240) S.Step(1.0 / 240, A, C, D, Wind, Base + S.Pos.Z, 1);
	return S;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltAirTest, "Altitude.Flight.Atmosphere", AltFlags)
bool FAltAirTest::RunTest(const FString&)
{
	TestEqual(TEXT("sea level density"), AltAir::Density(0), 1.225, 0.001);
	TestEqual(TEXT("density at 5000 m"), AltAir::Density(5000), 0.736, 0.005); // published ISA value
	TestTrue(TEXT("stall speed rises with height"), AltAir::StallSpeed({}, AltAir::Density(5000)) > AltAir::StallSpeed({}, AltAir::Density(0)) * 1.2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltLevelTest, "Altitude.Flight.AssistedHoldsLevel", AltFlags)
bool FAltLevelTest::RunTest(const FString&)
{
	const FAltFlightState S = Fly(40, {});
	AddInfo(FString::Printf(TEXT("speed %.1f height change %.1f bank %.2f alpha %.3f"), S.Airspeed, S.Pos.Z, S.Bank(), S.Alpha));
	TestTrue(TEXT("stays near its height"), FMath::Abs(S.Pos.Z) < 15);
	TestTrue(TEXT("wings level"), FMath::Abs(S.Bank()) < 0.03);
	TestTrue(TEXT("speed is sensible"), S.Airspeed > 25 && S.Airspeed < 80);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltTurnTest, "Altitude.Flight.TurnsBothWays", AltFlags)
bool FAltTurnTest::RunTest(const FString&)
{
	for (const double Side : { -1.0, 1.0 })
	{
		FAltControls C; C.Roll = 0.7 * Side; C.Throttle = 0.7;
		const FAltFlightState S = Fly(4, C);
		AddInfo(FString::Printf(TEXT("side %.0f bank %.2f heading %.1f height %.1f"), Side, S.Bank(), FMath::RadiansToDegrees(FMath::Atan2(S.Vel.Y, S.Vel.X)), S.Pos.Z));
		TestTrue(TEXT("banks into the turn"), S.Bank() * Side > 0.6);
		TestTrue(TEXT("path curves the same way"), S.Pos.Y * Side > 10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltStallTest, "Altitude.Flight.StallAndRecover", AltFlags)
bool FAltStallTest::RunTest(const FString&)
{
	FAltControls C; C.bAssisted = false; C.Pitch = 1; C.Throttle = 0;
	FAltFlightState S; bool bStalled = false; const FAltAirframe A;
	for (int32 I = 0; I < 240 * 12 && !bStalled; ++I) { S.Step(1.0 / 240, A, C, {}, FVector::ZeroVector, 3000, 1); bStalled = S.bStalled; }
	TestTrue(TEXT("manual full pull with no power stalls"), bStalled);
	FAltControls Out; Out.Throttle = 1;
	S = Fly(15, Out, S);
	AddInfo(FString::Printf(TEXT("after recovery: speed %.1f height %.1f bank %.2f"), S.Airspeed, S.Pos.Z, S.Bank()));
	TestTrue(TEXT("assisted mode recovers"), !S.bStalled && FMath::Abs(S.Bank()) < 0.2 && S.Airspeed > 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltDamageTest, "Altitude.Flight.DamagePullsToOneSide", AltFlags)
bool FAltDamageTest::RunTest(const FString&)
{
	FAltControls C; C.bAssisted = false; FAltDamage L, R; L.LeftWing = 0.8; R.RightWing = 0.8;
	const FAltFlightState A = Fly(1.5, C, {}, L), B = Fly(1.5, C, {}, R);
	AddInfo(FString::Printf(TEXT("left hurt bank %.2f, right hurt bank %.2f"), A.Bank(), B.Bank()));
	TestTrue(TEXT("rolls toward the damaged wing"), A.Bank() < -0.05 && B.Bank() > 0.05);
	return true;
}
#endif

#include "AltSystems.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltBatteryTest, "Altitude.Systems.Battery", AltFlags)
bool FAltBatteryTest::RunTest(const FString&)
{
	auto Minutes = [](double Thr, double Climb, double Temp) { FAltBattery B; double T = 0; while (B.Left(Temp) > 0 && T < 7200) { B.Step(0.5, Thr, Climb, Temp, 0); T += 0.5; } return T / 60; };
	const double Cruise = Minutes(0.5, 0, 0), Full = Minutes(1, 0, 0), Climb = Minutes(0.5, 8, 0), Cold = Minutes(0.5, 0, -30);
	AddInfo(FString::Printf(TEXT("minutes: cruise %.1f full %.1f climb %.1f cold %.1f"), Cruise, Full, Climb, Cold));
	TestTrue(TEXT("throttle, climb and cold each shorten the flight"), Full < Cruise && Climb < Cruise && Cold < Cruise);
	TestTrue(TEXT("cruise lasts long enough for a mission"), Cruise > 8 && Cruise < 40);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltSignalTest, "Altitude.Systems.Signal", AltFlags)
bool FAltSignalTest::RunTest(const FString&)
{
	TestTrue(TEXT("falls with distance"), FAltSignal::Target(4000, 5200, 0) < FAltSignal::Target(500, 5200, 0));
	TestTrue(TEXT("rock halves the signal"), FAltSignal::Target(1000, 6500, 500) < FAltSignal::Target(1000, 6500, 0) * 0.55);
	TestTrue(TEXT("one mountain in the way is noisy but not lost at mission range"), FAltSignal::Target(3300, 6500, 800) > 0.12 && FAltSignal::Target(3300, 6500, 800) < 0.45);
	FAltSignal S; bool bNoisyFirst = false;
	for (int32 I = 0; I < 200 && S.Link != EAltLink::Lost; ++I) { S.Step(0.1, 6500, 500); bNoisyFirst |= S.Link == EAltLink::Noisy; }
	TestTrue(TEXT("video gets noisy before control is lost"), bNoisyFirst && S.Link == EAltLink::Lost);
	for (int32 I = 0; I < 100; ++I) S.Step(0.1, 200, 0);
	TestTrue(TEXT("link comes back"), S.Link == EAltLink::Good);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltSkimTest, "Altitude.Systems.NearMiss", AltFlags)
bool FAltSkimTest::RunTest(const FString&)
{
	FAltSkim K; for (int32 I = 0; I < 30; ++I) K.Step(0.1, 5, 40);
	TestTrue(TEXT("combo grows while skimming"), K.Combo > 1.5 && K.Pending > 0 && K.Score == 0);
	FAltSkim Bad = K; Bad.Break(); TestEqual(TEXT("a crash loses the unbanked points"), Bad.Pending, 0.0);
	for (int32 I = 0; I < 20; ++I) K.Step(0.1, 100, 40);
	TestTrue(TEXT("points bank after leaving the rock"), K.Score > 0 && K.Pending == 0);
	return true;
}
#endif

#include "AltPlanet.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltFairTest, "Altitude.Planets.AlwaysEscapable", AltFlags)
bool FAltFairTest::RunTest(const FString&)
{
	// every size, distance, speed and difficulty: the warning must outlast the time needed to fly clear
	int32 Checked = 0;
	for (double R = 10; R <= 150; R += 10) for (double D = 0; D <= 900; D += 60) for (double V = 20; V <= 80; V += 10) for (double K = 0; K <= 1; K += 0.25, ++Checked)
		if (AltFair::ApproachTime(D, AltFair::DangerRadius(R), V, K) < AltFair::EscapeTime(D, AltFair::DangerRadius(R), V) + 3) { AddError(FString::Printf(TEXT("no escape: radius %.0f distance %.0f speed %.0f difficulty %.2f"), R, D, V, K)); return false; }
	AddInfo(FString::Printf(TEXT("%d cases checked"), Checked));
	return true;
}
#endif

#include "AltArms.h"
#include "AltFort.h"
#if WITH_DEV_AUTOMATION_TESTS
static FAltFlightState FlyRotor(double Seconds, const FAltRotorControls& C, FAltFlightState S, FVector Wind = FVector::ZeroVector, FAltDamage D = {}, double* Most = nullptr)
{
	const FAltRotorFrame A; for (double T = 0; T < Seconds; T += 1.0 / 240) { S.StepRotor(1.0 / 240, A, C, D, Wind, 3300 + S.Pos.Z, 1); if (Most) *Most = FMath::Max(*Most, FMath::Acos(S.Rot.GetUpVector().Z)); } return S;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltHoverTest, "Altitude.Gun.HoversAndStops", AltFlags)
bool FAltHoverTest::RunTest(const FString&)
{
	FAltFlightState Still; Still.Vel = FVector::ZeroVector; FAltRotorControls C; double Lean = 0; const FAltFlightState H = FlyRotor(10, C, Still, FVector(8, 3, 0)); AddInfo(FString::Printf(TEXT("ten seconds in an 8.5 m/s wind: moved %.2f m"), H.Pos.Size())); TestTrue(TEXT("holds its place in wind"), H.Pos.Size() < 2.5);
	C.Forward = 1; const FAltFlightState F = FlyRotor(6, C, Still, FVector::ZeroVector, {}, &Lean); AddInfo(FString::Printf(TEXT("forward: %.1f m/s after 6 s, leaned %.0f degrees, height change %.1f m"), F.Vel.X, FMath::RadiansToDegrees(Lean), F.Pos.Z)); TestTrue(TEXT("flies the way it faces"), F.Vel.X > 15 && FMath::Abs(F.Vel.Y) < 0.5); TestTrue(TEXT("lean stays inside its limit"), Lean < 0.75); TestTrue(TEXT("keeps its height"), FMath::Abs(F.Pos.Z) < 4);
	C.Forward = 0; const FAltFlightState B = FlyRotor(5, C, F); TestTrue(TEXT("stops when the stick is let go"), B.Vel.Size() < 0.5);
	C.Right = 1; const FAltFlightState R = FlyRotor(4, C, Still); TestTrue(TEXT("slides right without turning"), R.Vel.Y > 9 && FMath::Abs(R.Rot.Rotator().Yaw) < 3); C.Right = 0; C.YawTo = 2; const FAltFlightState Y = FlyRotor(3, C, Still); TestTrue(TEXT("turns to the wanted heading"), FMath::Abs(FMath::DegreesToRadians(Y.Rot.Rotator().Yaw) - 2) < 0.05);
	C.YawTo = 0; C.Up = 1; TestTrue(TEXT("climbs"), FlyRotor(4, C, Still).Pos.Z > 22); C.Up = 0; FAltDamage Bad; Bad.LeftWing = Bad.RightWing = 0.7; TestTrue(TEXT("still flies when hurt"), FMath::Abs(FlyRotor(6, C, Still, FVector::ZeroVector, Bad).Pos.Z) < 3); return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltShotTest, "Altitude.Gun.BulletsAndRockets", AltFlags)
bool FAltShotTest::RunTest(const FString&)
{
	FVector P(0), V(AltShot::Muzzle, 0, 0); double T = 0; while (P.X < 300) { AltShot::Bullet(P, V, 0.001, FVector::ZeroVector); T += 0.001; } AddInfo(FString::Printf(TEXT("bullet at 300 m: %.2f s, dropped %.2f m, %.0f m/s left"), T, -P.Z, V.Size())); TestTrue(TEXT("a bullet slows and drops"), P.Z < -0.5 && P.Z > -1.2 && V.Size() < 800 && V.Size() > 500);
	FVector Q(0), N(1, 0, 0), U(38, 0, 0); const FVector Aim(260, 45, -12); double Best = 1e9, Top = 0; for (double A = 0; A < 6; A += 0.004) { AltShot::Rocket(Q, U, N, A, 0.004, Aim, FVector::ZeroVector); Best = FMath::Min(Best, FVector::Dist(Q, Aim)); Top = FMath::Max(Top, U.Size()); } AddInfo(FString::Printf(TEXT("rocket passed %.2f m from the mark, top speed %.0f m/s"), Best, Top)); TestTrue(TEXT("a rocket turns onto its mark"), Best < 2.5); TestTrue(TEXT("rocket speed is sensible"), Top > 120 && Top < 260);
	FAltMagazine M; int32 Shot = 0; double Hot = 0; for (double A = 0; A < 6; A += 1.0 / 60) { M.Step(1.0 / 60); for (int32 K = 0; K < 4 && M.Fire(); ++K) ++Shot; if (M.bHot && !Hot) Hot = A; } AddInfo(FString::Printf(TEXT("%d rounds in 6 s, overheated after %.1f s"), Shot, Hot)); TestTrue(TEXT("a long burst overheats the gun"), Hot > 2 && Hot < 6); int32 Fired = 0; for (int32 K = 0; K < 20; ++K) { M.Step(0.33); Fired += M.Launch(); } TestTrue(TEXT("rockets run out and reload slowly"), Fired >= 8 && Fired <= 11); return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltStackTest, "Altitude.Gun.WallsFallWhenUndercut", AltFlags)
bool FAltStackTest::RunTest(const FString&)
{
	// a wall of twelve courses with staggered joints
	FAltStack S; for (int32 K = 0; K < 12; ++K) for (int32 I = 0; I < 10; ++I) { FAltStack::FPart P; P.At = FVector(I * 1.1 + (K & 1) * 0.55, 0, (K + 0.5) * 0.55); P.Half = FVector(.55, .4, .275); P.bGround = K == 0; S.Parts.Add(P); } S.Join(); TestEqual(TEXT("a whole wall stands"), S.Loose().Num(), 0);
	S.Parts[54].bThere = false; TestEqual(TEXT("one missing block brings nothing down"), S.Loose().Num(), 0); for (int32 I = 0; I < 10; ++I) S.Parts[20 + I].bThere = false; const int32 Fell = S.Loose().Num(); AddInfo(FString::Printf(TEXT("with one course cut out, %d parts fall"), Fell)); TestEqual(TEXT("everything above a cut falls"), Fell, 89); return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltBindTest, "Altitude.Input.KeysCanBeChanged", AltFlags)
bool FAltBindTest::RunTest(const FString&)
{
	using namespace AltInput; const TArray<FAltBind>& D = Defaults(); UAltSave* S = NewObject<UAltSave>(); FString From;
	// as shipped, no key does two things on the same aircraft
	for (int32 I = 0; I < D.Num(); ++I) for (int32 J = I + 1; J < D.Num(); ++J) { if (EAltAct(J) == EAltAct::Skip || D[I].For != EAltFor::Both && D[J].For != EAltFor::Both && D[I].For != D[J].For) continue; for (const FKey& A : { D[I].Key, D[I].Alt, D[I].Pad }) for (const FKey& B : { D[J].Key, D[J].Alt, D[J].Pad }) if (A.IsValid()) TestFalse(FString::Printf(TEXT("%s and %s share %s"), D[I].Name, D[J].Name, *Label(A)), A == B); }
	Reset(S); TestTrue(TEXT("a free key is taken"), Rebind(EAltAct::Down, EKeys::V, S, From) && Is(EAltAct::Down, EKeys::V) && !Is(EAltAct::Down, EKeys::X) && From.IsEmpty());
	TestTrue(TEXT("a used key changes places"), Rebind(EAltAct::Camera, EKeys::N, S, From) && Is(EAltAct::Camera, EKeys::N) && Is(EAltAct::NightVision, EKeys::C) && From == TEXT("Night vision"));
	TestTrue(TEXT("the other aircraft keeps its key"), Rebind(EAltAct::RollLeft, EKeys::Z, S, From) && Is(EAltAct::Zoom, EKeys::Z)); TestFalse(TEXT("a fixed second key cannot be taken"), Rebind(EAltAct::Camera, EKeys::P, S, From));
	TestTrue(TEXT("pad buttons change apart from keys"), Rebind(EAltAct::Down, EKeys::Gamepad_RightShoulder, S, From) && Is(EAltAct::Up, EKeys::Gamepad_LeftShoulder) && Is(EAltAct::Down, EKeys::V)); TestFalse(TEXT("a stick is not a button"), Rebind(EAltAct::Down, EKeys::Gamepad_LeftX, S, From));
	S->MouseSense = 2; S->bInvertPitch = true; Load(S); TestTrue(TEXT("all of it comes back from the saved file"), Is(EAltAct::Down, EKeys::V) && Is(EAltAct::Camera, EKeys::N) && Is(EAltAct::Up, EKeys::Gamepad_LeftShoulder) && Tuning().Mouse == 2 && Tuning().bInvertPitch);
	S->MouseSense = 0; S->PadSense = 9; Load(S); TestTrue(TEXT("sensitivity is clamped to a safe range"), Tuning().Mouse == 0.2f && Tuning().Pad == 2.0f);
	Reset(S); Load(NewObject<UAltSave>()); TestTrue(TEXT("reset brings the usual keys back"), Is(EAltAct::Down, EKeys::X) && Is(EAltAct::Camera, EKeys::C) && !Tuning().bInvertPitch); return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltSettingsTest, "Altitude.Save.SettingsAreKept", AltFlags)
bool FAltSettingsTest::RunTest(const FString&)
{
	const FString Slot(TEXT("AltitudeTest")); UAltSave* S = NewObject<UAltSave>(); S->VolMusic = 0.35f; S->VolMaster = 0.8f; S->VolFx = 0.5f; S->VolVoice = 0; S->bHints = false; S->bMotion = false; S->bVSync = false; S->FpsLimit = 90; S->PictureRows = 1080; S->MouseSense = 1.4f; S->bInvertPitch = true; S->Keys.Add("Down", EKeys::V); S->Pads.Add("Up", EKeys::Gamepad_LeftThumbstick); S->Store(Slot);
	const UAltSave* L = UAltSave::Load(Slot); TestTrue(TEXT("volumes"), L->VolMusic == 0.35f && L->VolMaster == 0.8f && L->VolFx == 0.5f && L->VolVoice == 0); TestTrue(TEXT("switches"), !L->bHints && !L->bMotion && !L->bVSync && L->bInvertPitch); TestTrue(TEXT("numbers"), L->FpsLimit == 90 && L->PictureRows == 1080 && L->MouseSense == 1.4f); TestTrue(TEXT("keys"), L->Keys.FindRef("Down") == EKeys::V && L->Pads.FindRef("Up") == EKeys::Gamepad_LeftThumbstick); UGameplayStatics::DeleteGameInSlot(Slot, 0); return true;
}
#endif
