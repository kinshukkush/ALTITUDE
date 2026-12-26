#include "AltHUD.h"
#include "AltArms.h"
#include "AltDrone.h"
#include "AltFort.h"
#include "AltGameMode.h"
#include "AltInput.h"
#include "AltSave.h"
#include "AltUi.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"

static const FLinearColor Ink(AltUi::Paper.CopyWithNewOpacity(0.96f)), Dim(AltUi::Paper.CopyWithNewOpacity(0.86f)), Cool(AltUi::Blue.CopyWithNewOpacity(0.95f)), Amber(AltUi::Amber), Red(1.0f, 0.13f, 0.08f, 1), Dark(AltUi::Coal.CopyWithNewOpacity(0.52f));

// Unreal wants some font object on canvas words even though the real font comes from the information beside it.
static void Ready(FCanvasTextItem& I) { static UFont* F = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")); I.Font = F; I.BlendMode = SE_BLEND_Translucent; }
void AAltHUD::Announce(const FString& T, float Seconds, bool bDanger) { Note = T; NoteUntil = GetWorld()->GetTimeSeconds() + Seconds; bNoteDanger = bDanger; }

void AAltHUD::Say(const FString& T, float X, float Y, float Size, const FLinearColor& C, float AlignX)
{
	// every word on the display carries a dark edge, so it reads over snow and cloud
	const float Px = FMath::Max(12.f, Size * U * 1.08f); FSlateFontInfo Info = AltUi::Font(Size >= 40 ? EAltFont::MenuBold : Size >= 21 ? EAltFont::Bold : EAltFont::Text, Px, FMath::Clamp(FMath::RoundToInt(Size * U * 0.07f), 1, 4), 0.86f * C.A); Y -= Px * 0.21f; // Saira stands lower in its line than the old font
	if (AlignX > 0) X -= FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, Info).X * AlignX;
	FCanvasTextItem I(FVector2D(X, Y), FText::FromString(T), Info, C); Ready(I); Canvas->DrawItem(I);
}

void AAltHUD::Seg(float X0, float Y0, float X1, float Y1, const FLinearColor& C, float Wd, bool bEdge)
{
	if (bEdge) { FCanvasLineItem S(FVector2D(X0, Y0), FVector2D(X1, Y1)); S.LineThickness = (Wd * 1.25f + 3.0f) * U; S.SetColor(FLinearColor(0, 0, 0, 0.55f * C.A)); S.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(S); }
	FCanvasLineItem L(FVector2D(X0, Y0), FVector2D(X1, Y1)); L.LineThickness = Wd * 1.25f * U; L.SetColor(C); L.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(L);
}

void AAltHUD::Bar(float X, float Y, float Wd, float Ht, float Fill, const FLinearColor& C)
{
	DrawRect(FLinearColor(0, 0, 0, 0.35f), X, Y, Wd, Ht); DrawRect(C, X, Y, Wd * FMath::Clamp(Fill, 0.f, 1.f), Ht);
}

void AAltHUD::Tape(float X, float V, float Step, float Per, bool bLeft, const FString& Label, const FString& Unit)
{
	const float Mid = H * 0.5f, Half = 170 * U, Sgn = bLeft ? -1.f : 1.f;
	for (float T = FMath::FloorToFloat((V - 170 / Per) / Step) * Step; T <= V + 170 / Per; T += Step)
	{
		const float Y = Mid - (T - V) * Per * U; if (FMath::Abs(Y - Mid) > Half || T < 0) continue;
		const float Fade = 1 - FMath::Square((Y - Mid) / Half); const bool bBig = FMath::RoundToInt(T / Step) % 5 == 0; FLinearColor C = Dim; C.A *= Fade;
		Seg(X, Y, X + Sgn * (bBig ? 16 : 9) * U, Y, C, 1.2f);
		if (bBig && FMath::Abs(Y - Mid) > 52 * U) Say(FString::FromInt(FMath::RoundToInt(T)), X + Sgn * 24 * U, Y - 12 * U, 20, C, bLeft ? 1 : 0);
	}
	Say(FString::FromInt(FMath::RoundToInt(V)), X + Sgn * 22 * U, Mid - 28 * U, 46, Ink, bLeft ? 1 : 0);
	Say(Label, X + Sgn * 22 * U, Mid + Half + 8 * U, 19, Dim, bLeft ? 1 : 0); Say(Unit, X + Sgn * 22 * U, Mid + 26 * U, 19, Dim, bLeft ? 1 : 0);
}

void AAltHUD::Horizon(const AAltDrone& D)
{
	const float Cx = W * 0.5f, Cy = H * 0.5f, Per = 9 * U, B = D.State.Bank(), Pt = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(D.State.Rot.GetForwardVector().Z, -1.0, 1.0)));
	const FVector2D Rt(FMath::Cos(-B), FMath::Sin(-B)), Dn(-Rt.Y, Rt.X);
	for (int32 A = -60; A <= 60; A += 10)
	{
		const float Off = (Pt - A) * Per; if (FMath::Abs(Off) > 210 * U) continue;
		const FVector2D M = FVector2D(Cx, Cy) + Dn * Off; const float In = 70 * U, Out = (A == 0 ? 190 : 110) * U; FLinearColor C = A == 0 ? Ink : Dim; C.A *= 1 - FMath::Square(Off / (210 * U));
		for (const float S : { -1.f, 1.f }) { const FVector2D P = M + Rt * In * S, Q = M + Rt * Out * S; Seg(P.X, P.Y, Q.X, Q.Y, C, A == 0 ? 1.8f : 1.2f); }
		if (A) Say(FString::FromInt(A), (M + Rt * (Out + 8 * U)).X, (M + Rt * (Out + 8 * U)).Y - 11 * U, 18, C);
	}
}

void AAltHUD::Static(const AAltDrone& D)
{
	const float Bad = FMath::Clamp((0.45f - float(D.Signal.Strength)) / 0.4f, 0.f, 1.f); if (Bad <= 0) return;
	FRandomStream R(int32(GetWorld()->GetTimeSeconds() * 30) * 7919);
	for (int32 I = 0; I < int32(26 + 150 * Bad); ++I) { const float Y = R.FRand() * H, L = W * R.FRandRange(0.03f, 0.35f), G = R.FRand(); DrawRect(FLinearColor(G, G, G, Bad * R.FRandRange(0.05f, 0.40f)), R.FRandRange(-0.1f, 1.f) * W, Y, L, R.FRandRange(1, 4) * U); }
	if (D.Signal.Link == EAltLink::Lost) DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, 0.45f), 0, 0, W, H);
}

void AAltHUD::DrawHUD()
{
	Super::DrawHUD();
	const AAltGameMode* G = GetWorld()->GetAuthGameMode<AAltGameMode>(); const AAltDrone* D = G ? G->Drone.Get() : nullptr;
	if (!Canvas || !D || G->State == EAltState::Menu || G->State == EAltState::Result || G->State == EAltState::Paused) return;
	W = Canvas->ClipX; H = Canvas->ClipY; U = H / 1080.f; const float Now = GetWorld()->GetTimeSeconds(), Cx = W * 0.5f; const bool bBlink = FMath::Fmod(Now, 0.6f) < 0.36f;
	if (D->CameraMode == EAltCamera::Cinematic && !D->bCrashed) return;
	const bool bNose = D->CameraMode == EAltCamera::Nose;
	if (bNose) Static(*D);
	if (!D->bCrashed)
	{
		if (D->Gun()) Sight(*G); else if (bNose) Horizon(*D); else { Seg(Cx - 14 * U, H * 0.5f, Cx - 5 * U, H * 0.5f, Dim); Seg(Cx + 5 * U, H * 0.5f, Cx + 14 * U, H * 0.5f, Dim); }
		// under mouse or trackpad the wing flies to this ring
		if (!D->Gun() && D->bMouseFly && D->Controls.bAssisted) { const FVector Dir(FMath::Cos(D->MouseYaw) * FMath::Cos(D->MousePitch), FMath::Sin(D->MouseYaw) * FMath::Cos(D->MousePitch), FMath::Sin(D->MousePitch)), P = Project((D->State.Pos + Dir * 900) * 100, false); if (P.Z > 0) { const float Rx_ = FMath::Clamp(float(P.X), W * 0.08f, W * 0.92f), Ry_ = FMath::Clamp(float(P.Y), H * 0.12f, H * 0.88f); const FVector2D Mid(Cx, H * 0.5f), Ring(Rx_, Ry_), Gap = Ring - Mid; const double Len = Gap.Size(); if (Len > 24 * U && Len < H * 0.42f) { const FVector2D Step = Gap / Len; Seg(Mid.X + Step.X * 16 * U, Mid.Y + Step.Y * 16 * U, Ring.X - Step.X * 17 * U, Ring.Y - Step.Y * 17 * U, Amber.CopyWithNewOpacity(0.30f), 1.0f, false); } for (int32 K = 0; K < 16; ++K) { const float X0 = K * PI / 8, X1 = X0 + PI / 8; Seg(Rx_ + FMath::Cos(X0) * 15 * U, Ry_ + FMath::Sin(X0) * 15 * U, Rx_ + FMath::Cos(X1) * 15 * U, Ry_ + FMath::Sin(X1) * 15 * U, Amber, 2); } Seg(Rx_ - 2.5f * U, Ry_, Rx_ + 2.5f * U, Ry_, Amber, 2); } }
		Tape(Cx - 420 * U, (D->Gun() ? D->State.Vel.Size() : D->State.Airspeed) * 3.6f, 10, 2.2f, true, D->Gun() ? TEXT("Speed") : TEXT("Airspeed"), TEXT("km/h"));
		Tape(Cx + 420 * U, D->AltitudeM(), 20, 0.9f, false, TEXT("Altitude"), TEXT("m"));
		// heading: follows where the gun drone aims while hovering, and the flight path on the wing
		const double HeadRad = D->Gun() ? D->AimYaw : (D->State.Vel.SizeSquared2D() > 1 ? FMath::Atan2(D->State.Vel.Y, D->State.Vel.X) : FMath::DegreesToRadians(D->State.Rot.Rotator().Yaw));
		const float Hd = FMath::Fmod(FMath::RadiansToDegrees(HeadRad) + 360, 360);
		for (int32 A = -180; A < 540; A += 10) { const float X = Cx + (A - Hd) * 7 * U; if (FMath::Abs(X - Cx) > 230 * U) continue; FLinearColor C = Dim; C.A *= 1 - FMath::Square((X - Cx) / (230 * U)); const int32 N = (A + 360) % 360; Seg(X, 58 * U, X, (N % 30 ? 64 : 70) * U, C, 1.2f); if (N % 30 == 0) Say(N == 0 ? TEXT("N") : N == 90 ? TEXT("E") : N == 180 ? TEXT("S") : N == 270 ? TEXT("W") : FString::FromInt(N), X, 26 * U, 21, C, 0.5f); }
		Seg(Cx, 76 * U, Cx, 88 * U, Ink, 2);
	}
	if (!D->bCrashed && !D->bReplay)
	{
	// left: power and radio
	const float L = 48 * U, B = H - 256 * U, Wd0 = 270 * U; DrawRect(Dark, L - 18 * U, B - 16 * U, Wd0 + 36 * U, 194 * U); const float Temp = AltAir::TemperatureC(D->AltitudeM()), Bat = D->Battery.Left(Temp), Sig = D->Signal.Strength;
	const FLinearColor BatC = Bat < 0.12f ? (bBlink ? Red : Dim) : Bat < 0.3f ? Amber : Ink, SigC = Sig < 0.2f ? (bBlink ? Red : Dim) : Sig < 0.45f ? Amber : Ink;
	Say(TEXT("Battery"), L, B, 20, Dim); Say(FString::Printf(TEXT("%.0f%%"), Bat * 100), L + Wd0, B - 3 * U, 24, BatC, 1); Bar(L, B + 32 * U, Wd0, 8 * U, Bat, BatC);
	Say(TEXT("Signal"), L, B + 58 * U, 20, Dim); Say(D->Signal.Link == EAltLink::Lost ? TEXT("Lost") : *FString::Printf(TEXT("%.0f%%"), Sig * 100), L + Wd0, B + 55 * U, 24, SigC, 1); Bar(L, B + 90 * U, Wd0, 8 * U, Sig, SigC);
	Say(TEXT("Throttle"), L, B + 116 * U, 20, Dim); Say(FString::Printf(TEXT("%.0f%%"), D->Controls.Throttle * 100), L + Wd0, B + 113 * U, 24, Ink, 1); Bar(L, B + 148 * U, Wd0, 8 * U, D->Controls.Throttle, Ink);
	// right: wind, drawn relative to where the camera looks
	const float Rx = W - 136 * U, Ry = H - 194 * U, Ws = D->Wind.Size(); const double LookRad = D->Gun() ? D->AimYaw : (D->State.Vel.SizeSquared2D() > 1 ? FMath::Atan2(D->State.Vel.Y, D->State.Vel.X) : FMath::DegreesToRadians(D->State.Rot.Rotator().Yaw)); const FVector Wd = D->Wind.GetSafeNormal2D(), Fw(FMath::Cos(LookRad), FMath::Sin(LookRad), 0);
	DrawRect(Dark, Rx - 104 * U, Ry - 62 * U, 208 * U, 186 * U);
	const FVector2D Dir(FVector::DotProduct(Wd, FVector(-Fw.Y, Fw.X, 0)), -FVector::DotProduct(Wd, Fw)), Side(-Dir.Y, Dir.X); const FLinearColor WC = Ws > 14 ? Amber : Ink;
	for (int32 K = 0; K < 32; ++K) { const float A0 = K * 2 * PI / 32, A1 = (K + 0.5f) * 2 * PI / 32; Seg(Rx + FMath::Cos(A0) * 44 * U, Ry + FMath::Sin(A0) * 44 * U, Rx + FMath::Cos(A1) * 44 * U, Ry + FMath::Sin(A1) * 44 * U, Dim, 1.2f); }
	const FVector2D Tip = FVector2D(Rx, Ry) + Dir * 34 * U, Tail = FVector2D(Rx, Ry) - Dir * 34 * U; Seg(Tail.X, Tail.Y, Tip.X, Tip.Y, WC, 2.2f);
	for (const float S : { -1.f, 1.f }) { const FVector2D Q = Tip - Dir * 13 * U + Side * 9 * U * S; Seg(Tip.X, Tip.Y, Q.X, Q.Y, WC, 2.2f); }
	Say(FString::Printf(TEXT("Wind %.0f m/s"), Ws), Rx, Ry + 52 * U, 23, WC, 0.5f);
	Say(FString::Printf(TEXT("%.0f \u00B0C   %s"), Temp, D->Controls.bAssisted ? TEXT("Assisted") : TEXT("Manual")), Rx, Ry + 86 * U, 19, Dim, 0.5f);
	// damage
	const float Dm = D->Damage.Total(); if (Dm > 0.02f) Say(FString::Printf(TEXT("Damage %.0f%%"), Dm * 100), L + Wd0 + 40 * U, B + 140 * U, 26, Dm > 0.5f ? Red : Amber);
	}
	// near-miss score
	if (D->Skim.Score + D->Skim.Pending > 0.5) Say(FString::Printf(TEXT("%.0f"), D->Skim.Score), W - 48 * U, 36 * U, 38, Ink, 1);
	if (D->Skim.Pending > 1 && !D->bCrashed) Say(FString::Printf(TEXT("Close flying  +%.0f  \u00D7%.1f"), D->Skim.Pending, D->Skim.Combo), Cx, H * 0.5f + 190 * U, 28, Amber, 0.5f);
	if (D->bNightVision && !D->bCrashed) Say(TEXT("Night vision"), Cx, H - 108 * U, 22, Ink, 0.5f);
	Marks(*G);
	const float Bat = D->Battery.Left(AltAir::TemperatureC(D->AltitudeM()));
	// warnings, worst first
	FString Warn; if (!D->bCrashed) { if (D->State.bStalled) Warn = TEXT("Stall"); else if (D->bTerrainAhead) Warn = TEXT("Pull up"); else if (Bat < 0.12f) Warn = TEXT("Battery critical"); }
	if (!Warn.IsEmpty() && bBlink) Say(Warn, Cx, H * 0.5f - 262 * U, 42, Red, 0.5f);
	// losing the link is the one thing the pilot cannot fix, so it says plainly what the drone is doing about it, and it does not blink away
	if (!D->bCrashed && D->Signal.Link == EAltLink::Lost)
	{
		const float Top = 158 * U, Wb = 760 * U; DrawRect(FLinearColor(0.010f, 0.012f, 0.016f, 0.80f), Cx - Wb / 2, Top, Wb, 138 * U); DrawRect(bBlink ? Red : Red * 0.45f, Cx - Wb / 2, Top, Wb, 8 * U); Say(TEXT("Signal lost"), Cx, Top + 20 * U, 48, Red, 0.5f);
		const double Away = FVector::Dist2D(D->State.Pos, D->HomeM), Miss = FMath::Abs(FMath::RadiansToDegrees(FMath::FindDeltaAngleRadians(FMath::Atan2(D->State.Vel.Y, D->State.Vel.X), FMath::Atan2(D->HomeM.Y - D->State.Pos.Y, D->HomeM.X - D->State.Pos.X))));
		if (D->bGoingHome) Say(FString::Printf(TEXT("Return home is on    %s    %.1f km"), Miss > 35 ? TEXT("turning back") : TEXT("heading home"), Away / 1000), Cx, Top + 88 * U, 27, Ink, 0.5f); else Say(TEXT("No power to return home"), Cx, Top + 88 * U, 27, Amber, 0.5f);
	}
	if (Now < NoteUntil && D->Signal.Link != EAltLink::Lost) Say(Note, Cx, 122 * U, 33, bNoteDanger ? Red : Ink, 0.5f);
	if (D->bReplay) { Say(TEXT("Replay"), 48 * U, 40 * U, 34, bBlink ? Red : Dim); } else if (D->bCrashed) Say(TEXT("Aircraft lost"), Cx, H * 0.38f, 68, Ink, 0.5f);
	Hints(*G);
}

// Goal and danger markers: a small frame when on screen, an arrow at the edge when not.
void AAltHUD::Marks(const AAltGameMode& G)
{
	const AAltDrone& D = *G.Drone; if (D.bCrashed) return; const float Cx = W * 0.5f, Cy = H * 0.5f, Now = GetWorld()->GetTimeSeconds();
	auto Tag = [&](const FString& T, float X, float Y, const FLinearColor& C) { if (T.IsEmpty()) return; const float Wd = AltUi::Wide(T, EAltFont::Bold, 21 * 1.08f * U) + 20 * U; DrawRect(AltUi::Coal.CopyWithNewOpacity(0.62f), X - Wd / 2, Y, Wd, 30 * U); Say(T, X, Y + 4 * U, 21, C, 0.5f); };
	auto Mark = [&](const FVector& AtM, const FLinearColor& C, const FString& T, float Sz)
	{
		FVector P = Project(AtM * 100, false); const bool bAhead = P.Z > 0; FVector2D S(P.X, P.Y); const float Mx = W * 0.40f, My = H * 0.34f; FVector2D O = S - FVector2D(Cx, Cy); if (!bAhead) O = -O;
		if (bAhead && FMath::Abs(O.X) < Mx * 1.15f && FMath::Abs(O.Y) < My * 1.2f) { const float K = Sz * U; for (const float A : { -1.f, 1.f }) for (const float B : { -1.f, 1.f }) { Seg(S.X + A * K, S.Y + B * K, S.X + A * K * 0.45f, S.Y + B * K, C, 1.8f); Seg(S.X + A * K, S.Y + B * K, S.X + A * K, S.Y + B * K * 0.45f, C, 1.8f); } Tag(T, S.X, S.Y + K + 7 * U, C); }
		else { if (O.SizeSquared() < 1) O = FVector2D(0, 1); const float F = FMath::Min(Mx / FMath::Max(1.0, FMath::Abs(O.X)), My / FMath::Max(1.0, FMath::Abs(O.Y))); const FVector2D E = FVector2D(Cx, Cy) + O * F, N = O.GetSafeNormal(), Q(-N.Y, N.X); for (const float A : { -1.f, 1.f }) { const FVector2D B = E - N * 20 * U + Q * 13 * U * A; Seg(E.X, E.Y, B.X, B.Y, C, 3); } Tag(T, (E - N * 62 * U).X, (E - N * 62 * U).Y - 14 * U, C); }
	};
	if (const AAltMission* M = G.Mission) if (const FAltGoal* Go = M->Goal())
	{
		const double Dist = FVector::Dist(Go->AtM, D.State.Pos); auto Far = [](double M_) { return M_ < 1000 ? FString::Printf(TEXT("%.0f m"), M_) : FString::Printf(TEXT("%.1f km"), M_ / 1000); }; static const TCHAR* What[] = { TEXT("Gate"), TEXT("Scan here"), TEXT("Drop here"), TEXT("Beacon"), TEXT("Home pad"), TEXT("Power core") }; FVector Next = Go->AtM; double Near = Dist;
		if (Go->Kind == EAltGoal::Destroy && M->Target()) { Near = 1e9; for (const FVector& C : M->Target()->Cores()) { const double X = FVector::Dist(C, D.State.Pos); if (X < Near) { Near = X; Next = C; } } for (const FVector& C : M->Target()->Cores()) if (!C.Equals(Next)) Mark(C, Dim, FString(), 9); }
		Mark(Next, Amber, FString(What[FMath::Clamp(int32(Go->Kind), 0, 5)]) + TEXT("  ") + Far(Near), 18);
		// the same place on the compass at the top
		{ const double To = FMath::Atan2(Next.Y - D.State.Pos.Y, Next.X - D.State.Pos.X), Hd = D.Gun() ? D.AimYaw : (D.State.Vel.SizeSquared2D() > 1 ? FMath::Atan2(D.State.Vel.Y, D.State.Vel.X) : FMath::DegreesToRadians(D.State.Rot.Rotator().Yaw)); const float X = Cx + FMath::Clamp(float(FMath::RadiansToDegrees(FMath::FindDeltaAngleRadians(Hd, To))) * 7 * U, -238 * U, 238 * U), Y = 50 * U; Seg(X, Y, X - 8 * U, Y - 12 * U, Amber, 2.4f); Seg(X, Y, X + 8 * U, Y - 12 * U, Amber, 2.4f); Seg(X - 8 * U, Y - 12 * U, X + 8 * U, Y - 12 * U, Amber, 2.4f); }
		const float Tw = FMath::Max(300 * U, AltUi::Wide(Go->Text, EAltFont::Bold, 28 * U * 1.08f) + 6 * U); DrawRect(Dark, 30 * U, 28 * U, Tw + 36 * U, (M->Progress > 0 ? 122 : 104) * U); DrawRect(Amber, 30 * U, 28 * U, 3 * U, (M->Progress > 0 ? 122 : 104) * U);
		Say(FString::Printf(TEXT("Objective %d of %d"), M->Step + 1, M->Goals.Num()), 48 * U, 36 * U, 18, Cool); Say(Go->Text, 48 * U, 60 * U, 28, Ink); Say(FString::Printf(TEXT("%d:%04.1f    %s away"), int32(M->Time) / 60, FMath::Fmod(M->Time, 60.0), *Far(Near)), 48 * U, 100 * U, 20, Dim); if (M->Progress > 0) Bar(48 * U, 132 * U, Tw, 6 * U, M->Progress, Amber);
		if (Go->Kind == EAltGoal::Drop && !M->bPodAway) { const FVector P = Project(AltGoal::FallTo(D.State.Pos, D.State.Vel * 0.95, Go->AtM.Z) * 100, false); if (P.Z > 0) { Seg(P.X - 12 * U, P.Y, P.X + 12 * U, P.Y, Amber, 2); Seg(P.X, P.Y - 12 * U, P.X, P.Y + 12 * U, Amber, 2); } }
	}
	if (!G.Director) return;
	for (const AAltPlanet* P : G.Director->Planets) if (P)
	{
		const double Gap = FVector::Dist(P->AimM, D.State.Pos), Danger = AltFair::DangerRadius(P->RadiusM); const bool bIn = Gap < Danger; const FLinearColor C = bIn ? Red : FLinearColor(1, 0.30f, 0.16f, 0.95f);
		if (P->TimeLeft < 14 || bIn) Mark(P->AimM, C, FString::Printf(TEXT("Impact in %.0f s"), FMath::Max(0.0, P->TimeLeft)), 24);
		if (bIn && FMath::Fmod(Now, 0.6f) < 0.36f) Say(TEXT("Move clear"), Cx, Cy - 205 * U, 34, Red, 0.5f);
	}
}

float AAltHUD::KeyCap(const FString& T, float X, float Y, float Px, const FLinearColor& C)
{
	const float Ht = Px * 1.75f, Wd = FMath::Max(Ht, AltUi::Wide(T, EAltFont::Text, Px) + Px * 1.0f), K = Px * 0.26f, T0 = Y - Ht / 2, B0 = Y + Ht / 2, R = X + Wd; DrawRect(AltUi::Coal.CopyWithNewOpacity(0.72f * C.A), X, T0, Wd, Ht);
	const FVector2D P[] = { { X + K, T0 }, { R - K, T0 }, { R, T0 + K }, { R, B0 - K }, { R - K, B0 }, { X + K, B0 }, { X, B0 - K }, { X, T0 + K } }; for (int32 I = 0; I < 8; ++I) { FCanvasLineItem L(P[I], P[(I + 1) % 8]); L.LineThickness = FMath::Max(1.f, 1.3f * U); L.SetColor(C.CopyWithNewOpacity(0.65f * C.A)); L.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(L); }
	if (const FVector2f A = AltUi::Way(T); !A.IsZero()) { const FVector2D D = FVector2D(A) * Px * 0.42f, S(-D.Y, D.X), M(X + Wd / 2, Y); auto Bit = [&](const FVector2D& P0, const FVector2D& P1) { FCanvasLineItem L(P0, P1); L.LineThickness = FMath::Max(1.4f, Px * 0.11f); L.SetColor(C); L.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(L); }; Bit(M - D, M + D); Bit(M + D, M + S * 0.75f + D * 0.2f); Bit(M + D, M - S * 0.75f + D * 0.2f); return Wd; }
	FCanvasTextItem I(FVector2D(X + Wd / 2 - AltUi::Wide(T, EAltFont::Text, Px) / 2, Y - Px * 0.787f), FText::FromString(T), AltUi::Font(EAltFont::Text, Px), C); Ready(I); Canvas->DrawItem(I); return Wd;
}
// The keys that matter now, for this drone and this mission, as keys or as gamepad buttons, whichever was used last. All of it comes from the table the game itself reads.
TArray<AAltHUD::FHint> AAltHUD::Useful(const AAltGameMode& G, bool bAll) const
{
	const AAltDrone& D = *G.Drone; const bool bPad = G.bPadLast; auto K = [&](EAltAct A) { const FAltBind& B = AltInput::Of(A); return AltUi::Cap(bPad && B.Pad.IsValid() ? B.Pad : B.Key); }; TArray<FHint> L;
	auto Add = [&](const TCHAR* What, const TArray<FString>& Caps) { L.Add({ What, Caps }); }; auto One = [&](EAltAct A, const TCHAR* What) { if (!bPad || AltInput::Of(A).Pad.IsValid()) Add(What, { K(A) }); };
	if (D.bCrashed) { One(EAltAct::Skip, TEXT("Skip the replay")); One(EAltAct::Restart, TEXT("Fly again")); One(EAltAct::Pause, TEXT("Pause")); return L; }
	if (D.Gun())
	{
		if (bPad) { Add(TEXT("Move"), { TEXT("Left stick") }); Add(TEXT("Aim"), { TEXT("Right stick") }); } else { Add(TEXT("Move"), { K(EAltAct::Forward), K(EAltAct::SlideLeft), K(EAltAct::Back), K(EAltAct::SlideRight) }); Add(TEXT("Aim"), { TEXT("Mouse") }); }
		Add(TEXT("Up, down"), { K(EAltAct::Up), K(EAltAct::Down) }); One(EAltAct::Fire, TEXT("Guns")); One(EAltAct::Rocket, TEXT("Rocket")); if (bAll) One(EAltAct::Zoom, TEXT("Zoom")); if (bAll || G.Arms && G.Arms->bNight) { One(EAltAct::NightVision, TEXT("Night vision")); if (bAll) One(EAltAct::Lamp, TEXT("Lamp")); }
	}
	else
	{
		if (bPad) { Add(TEXT("Steer"), { TEXT("Right stick") }); Add(TEXT("Throttle, rudder"), { TEXT("Left stick") }); } else { Add(TEXT("Steer"), { TEXT("Mouse") }); if (bAll) Add(TEXT("Steer with keys"), { K(EAltAct::NoseDown), K(EAltAct::RollLeft), K(EAltAct::NoseUp), K(EAltAct::RollRight) }); Add(TEXT("Throttle"), { K(EAltAct::Faster), K(EAltAct::Slower) }); if (bAll) Add(TEXT("Rudder"), { K(EAltAct::RudderLeft), K(EAltAct::RudderRight) }); }
		if (G.Mission_ == EAltMission::SensorPod && G.Mission && !G.Mission->bPodAway) One(EAltAct::DropPod, TEXT("Release the pod")); if (bAll && G.Arms && G.Arms->bNight) One(EAltAct::NightVision, TEXT("Night vision"));
	}
	One(EAltAct::Camera, TEXT("Camera")); if (G.Mission_ == EAltMission::FreeFlight) One(EAltAct::ChangeDrone, TEXT("Change drone")); if (bAll) One(EAltAct::Restart, TEXT("Restart")); One(EAltAct::Pause, TEXT("Pause")); return L;
}
void AAltHUD::Hints(const AAltGameMode& G)
{
	const AAltDrone& D = *G.Drone; const bool bOn = G.Save && G.Save->bHints; if (D.Craft != Was) { if (G.SinceStart > 1) PanelFrom = G.SinceStart; Was = D.Craft; } if (G.SinceStart < 0.5f) PanelFrom = 0; if (!bOn && !D.bCrashed) return;
	// the line at the bottom
	const float Px = 18 * U, Y = H - 26 * U; TArray<FHint> L = Useful(G, false); if (!D.bCrashed) L.Add({ TEXT("Hide"), { AltUi::Cap(G.bPadLast ? AltInput::Of(EAltAct::Hints).Pad : AltInput::Of(EAltAct::Hints).Key) } });
	auto CapW = [&](const FString& T) { return FMath::Max(Px * 1.75f, AltUi::Wide(T, EAltFont::Text, Px) + Px); }; float Wd = 0; for (const FHint& X : L) { for (const FString& C : X.Caps) Wd += CapW(C) + 5 * U; Wd += AltUi::Wide(X.What, EAltFont::Text, Px) + 33 * U; } Wd -= 28 * U;
	float X = (W - Wd) / 2; DrawRect(AltUi::Coal.CopyWithNewOpacity(0.50f), X - 20 * U, Y - 21 * U, Wd + 40 * U, 42 * U); auto Word = [&](const FString& T, float Wx, float Wy, const FLinearColor& C, float P) { FCanvasTextItem I(FVector2D(Wx, Wy - P * 0.787f), FText::FromString(T), AltUi::Font(EAltFont::Text, P), C); Ready(I); Canvas->DrawItem(I); };
	for (const FHint& Hi : L) { for (const FString& C : Hi.Caps) X += KeyCap(C, X, Y, Px, Ink) + 5 * U; X += 5 * U; Word(Hi.What, X, Y, Ink, Px); X += AltUi::Wide(Hi.What, EAltFont::Text, Px) + 28 * U; }
	// for the first seconds of a flight, and after a change of drone, everything this drone can do here
	const float Age = G.SinceStart - PanelFrom, Show = FMath::Min(FMath::Clamp(Age / 0.5f, 0.f, 1.f), FMath::Clamp((11 - Age) / 0.9f, 0.f, 1.f)); if (D.bCrashed || D.bReplay || Show <= 0) return;
	const TArray<FHint> A = Useful(G, true); const float P2 = 20 * U, Row = 43 * U, Pw = 384 * U, Px0 = 30 * U, Py = 176 * U, Ph = A.Num() * Row + 62 * U; DrawRect(AltUi::Coal.CopyWithNewOpacity(0.74f * Show), Px0, Py, Pw, Ph); Say(D.Gun() ? TEXT("Flying the gun drone") : TEXT("Flying the delta wing"), Px0 + 18 * U, Py + 14 * U, 21, Cool.CopyWithNewOpacity(Show));
	float Ry = Py + 62 * U + Row * 0.4f; for (const FHint& Hi : A) { Word(Hi.What, Px0 + 18 * U, Ry, Ink.CopyWithNewOpacity(Show), P2); float Cw = 0; auto Big = [&](const FString& T) { return FMath::Max(P2 * 1.75f, AltUi::Wide(T, EAltFont::Text, P2) + P2); }; for (const FString& C : Hi.Caps) Cw += Big(C) + 6 * U; float Cx0 = Px0 + Pw - 12 * U - Cw; for (const FString& C : Hi.Caps) Cx0 += KeyCap(C, Cx0, Ry, P2, Ink.CopyWithNewOpacity(Show)) + 6 * U; Ry += Row; }
}

// Gun sight: a ring where the pilot looks, a dot where the barrels really point, and what is left in the magazine.
void AAltHUD::Sight(const AAltGameMode& G)
{
	const AAltDrone& D = *G.Drone; const AAltArms* A = G.Arms; if (!A || D.bReplay) return; const float Cx = W * 0.5f, Cy = H * 0.5f, Now = GetWorld()->GetTimeSeconds(), R = (D.bTrigger ? 24 : 20) * U; const FAltMagazine& M = A->Mag; const bool bBlink = FMath::Fmod(Now, 0.4f) < 0.24f;
	for (int32 K = 0; K < 4; ++K) { const float A0 = K * PI / 2 + 0.42f; for (int32 I = 0; I < 5; ++I) { const float X = A0 + I * 0.146f, Y = X + 0.146f; Seg(Cx + FMath::Cos(X) * R, Cy + FMath::Sin(X) * R, Cx + FMath::Cos(Y) * R, Cy + FMath::Sin(Y) * R, Ink, 1.6f); } }
	Seg(Cx - 1.5f * U, Cy, Cx + 1.5f * U, Cy, Ink, 2);
	FVector P[2], Dir[2]; D.Barrel(0, P[0], Dir[0]); D.Barrel(1, P[1], Dir[1]); const FVector Mid = (P[0] + P[1]) / 2; const FVector S = Project((Mid + (Dir[0] + Dir[1]).GetSafeNormal() * FMath::Max(20.0, FVector::Dist(D.AimAtM, Mid))) * 100, false); if (S.Z > 0 && FVector2D::Distance(FVector2D(S.X, S.Y), FVector2D(Cx, Cy)) > 7 * U) for (int32 K = 0; K < 8; ++K) { const float X = K * PI / 4, Y = X + PI / 4; Seg(S.X + FMath::Cos(X) * 5 * U, S.Y + FMath::Sin(X) * 5 * U, S.X + FMath::Cos(Y) * 5 * U, S.Y + FMath::Sin(Y) * 5 * U, Amber, 1.5f); }
	if (const float Since = Now - A->LastHit; Since < 0.16f) for (const float X : { -1.f, 1.f }) for (const float Y : { -1.f, 1.f }) Seg(Cx + X * 9 * U, Cy + Y * 9 * U, Cx + X * 17 * U, Cy + Y * 17 * U, FLinearColor(1, 1, 1, 1 - Since / 0.16f), 2.4f);
	const double Far = FVector::Dist(D.AimAtM, D.State.Pos); if (Far < 850) Say(FString::Printf(TEXT("%.0f m"), Far), Cx + 34 * U, Cy + 14 * U, 18, Dim);
	// magazine
	const float Wd = 350 * U, X = W - 136 * U - 104 * U - 42 * U - Wd, Y = H - 150 * U; DrawRect(Dark, X - 18 * U, Y - 12 * U, Wd + 36 * U, 78 * U); const FLinearColor Hc = M.bHot ? (bBlink ? Red : Dim) : M.Heat > 0.7 ? Amber : Ink;
	Say(TEXT("Rounds"), X, Y, 18, Dim); Say(FString::FromInt(M.Rounds), X, Y + 20 * U, 30, M.Rounds < 150 ? Amber : Ink); Say(M.bHot ? TEXT("Too hot") : TEXT("Heat"), X + 96 * U, Y, 18, Hc); Bar(X + 96 * U, Y + 34 * U, 96 * U, 8 * U, M.Heat, Hc);
	Say(TEXT("Rockets"), X + Wd, Y, 18, Dim, 1); for (int32 K = 0; K < 8; ++K) { const float Px = X + Wd - (8 - K) * 17 * U + 5 * U; DrawRect(FLinearColor(0, 0, 0, 0.4f), Px, Y + 26 * U, 11 * U, 24 * U); if (K < M.Rockets) DrawRect(Ink, Px, Y + 26 * U, 11 * U, 24 * U); else if (K == M.Rockets) { const float F = M.Reload / FAltMagazine::ReloadTime; DrawRect(Amber, Px, Y + (26 + 24 * (1 - F)) * U, 11 * U, 24 * F * U); } }
}
