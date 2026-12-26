#include "AltMenu.h"
#include "AltAudio.h"
#include "AltDrone.h"
#include "AltGameMode.h"
#include "AltSave.h"
#include "Altitude.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SWidget.h"
using namespace AltUi;
static const float Edge = 120; // the margin left and right
static FString Clock(float T) { return FString::Printf(TEXT("%d:%05.2f"), int32(T) / 60, FMath::Fmod(T, 60.f)); }
static FString Thousands(int32 N) { return FString::FormatAsNumber(N); }
static FLinearColor Mix(const FLinearColor& A, const FLinearColor& B, float T) { return FMath::Lerp(A, B, T); }
static FLinearColor Thin(const FLinearColor& C, float A) { return C.CopyWithNewOpacity(A); }
static FString Label(const FKey& K) { return AltInput::Label(K); }
static float Smooth(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); }

// what the briefing says about each mission, and which drone it needs (0 the wing, 1 the gun drone, 2 either)
struct FAltBrief { int32 Craft; const TCHAR* Steps; const TCHAR* Moons; };
static const FAltBrief& Brief(EAltMission M)
{
	static const FAltBrief B[] = { { 2, TEXT("Fly where you like, in any weather. You can change drone in the air. There is a fort to shoot at and a tunnel through the mountain."), TEXT("Few, then more") }, { 0, TEXT("Ten light gates in order, then back to the home pad."), TEXT("A few") }, { 0, TEXT("Reach the chapel, circle it while the scanner works, then come home."), TEXT("A few") },
		{ 0, TEXT("Release the pod so that it lands inside the ring. An amber cross shows where it would fall."), TEXT("Some") }, { 0, TEXT("Follow the beacon to the climber, circle until the team has the position, then come home."), TEXT("Some") }, { 0, TEXT("Read the gauge at the summit and be gone when the peak lets go."), TEXT("Many") }, { 1, TEXT("Fly in through the temple door and shoot the four power cores. Night vision and the lamp help."), TEXT("None") } };
	return B[FMath::Clamp(int32(M), 0, 6)];
}

void SAltMenu::Construct(const FArguments&, AAltGameMode* G, EAltPage P) { Game = G; Page = P; Opened = Last = FPlatformTime::Seconds(); Chosen = G->Mission_; ForceVolatile(true); }
void SAltMenu::Sound(const TCHAR* N, float V) { if (AAltGameMode* G = Game.Get(); G && G->Audio) G->Audio->Ui(N, V); }
void SAltMenu::Go(EAltPage P) { Left.Add(Page, At); Trail.Push(Page); Page = P; At = Left.FindRef(P); Items.Reset(); Opened = FPlatformTime::Seconds(); bInward = true; Needle = -1; }
bool SAltMenu::Back()
{
	if (Waiting()) { Ask = EAltAct::Count; Sound(TEXT("S_UiBack")); return true; } if (!Trail.Num()) return false; if (AAltGameMode* G = Game.Get()) G->Keep(); Left.Add(Page, At); Page = Trail.Pop(); At = Left.FindRef(Page); Items.Reset(); Opened = FPlatformTime::Seconds(); bInward = false; Needle = -1; Sound(TEXT("S_UiBack")); return true;
}
void SAltMenu::Lit(const FString& Id, bool bSound) { if (At == Id) return; At = Id; if (bSound) Sound(TEXT("S_UiMove"), 0.9f); }
void SAltMenu::Deny(const FString& Id, const FString& Msg) { DeniedId = Id; DeniedAt = FPlatformTime::Seconds(); Sound(TEXT("S_UiBack"), 0.85f); Note(Msg, true); }
float SAltMenu::DeniedGlow(const FString& Id) const { if (DeniedId != Id) return 0.f; const float T = float(FPlatformTime::Seconds() - DeniedAt); return T >= 0 && T < 0.7f ? FMath::Exp(-T * 5.0f) : 0.f; }
void SAltMenu::Use(const FString& Id)
{
	const TSharedRef<SWidget> Me = AsShared(); const FItem* I = Find(Id); if (!I) return;
	if (I->bDisabled && !I->bCustomDeny) { Deny(Id, I->Error.IsEmpty() ? I->Say : I->Error); return; }
	if (I->Do) { const TFunction<void()> Do = I->Do; if (!I->bCustomDeny) Sound(TEXT("S_UiPick"), 0.8f); Do(); } else if (I->Step) { const TFunction<void(int32)> Step = I->Step; Sound(TEXT("S_UiMove")); Step(1); }
}
// The nearest thing in the direction that was pressed, in the same column or row if there is one. Off the end of a list it comes round to the other side.
void SAltMenu::Move(int32 X, int32 Y)
{
	const FItem* Me = Find(At); if (!Me) { if (Items.Num()) Lit(Items[0].Id); return; } if (X && Me->Step) { const TFunction<void(int32)> Step = Me->Step; Sound(TEXT("S_UiMove"), 0.8f); Step(X); return; }
	auto Look = [&](bool bRound, bool bNear)
	{
		const FItem* Best = nullptr; float Least = 1e9f; const FBox2f& M = Me->R; const int32 Sx = bRound ? -X : X, Sy = bRound ? -Y : Y;
		for (const FItem& I : Items)
		{
			if (&I == Me) continue; const FBox2f& R = I.R; const float Along = X ? (Sx > 0 ? R.Min.X - M.Max.X : M.Min.X - R.Max.X) : (Sy > 0 ? R.Min.Y - M.Max.Y : M.Min.Y - R.Max.Y), Gap = X ? FMath::Max3(0.f, R.Min.Y - M.Max.Y, M.Min.Y - R.Max.Y) : FMath::Max3(0.f, R.Min.X - M.Max.X, M.Min.X - R.Max.X), Side = X ? FMath::Abs(R.GetCenter().Y - M.GetCenter().Y) : FMath::Abs(R.GetCenter().X - M.GetCenter().X);
			if (Along < -6 || bNear && Gap > 1) continue; const float S = (bRound ? -3 * Along + 9000 : Along) + Gap * 2.6f + Side * 0.18f; if (S < Least) { Least = S; Best = &I; }
		}
		return Best;
	};
	const FItem* N = Look(false, true); if (!N && Y) N = Look(true, true); if (!N) N = Look(false, false); if (N) Lit(N->Id);
}
bool SAltMenu::Press(const FKey& K, bool bRepeat)
{
	AAltGameMode* G = Game.Get(); if (!G) return false; using E = EKeys;
	if (Waiting())
	{
		if (bRepeat) return true; const EAltAct A = Ask; if (K == E::Escape) { Back(); return true; } if (K == E::LeftCommand || K == E::RightCommand || K.IsAxis1D() || K.IsAxis2D() || K == E::Gamepad_LeftStick_Up || K == E::Gamepad_LeftStick_Down || K == E::Gamepad_LeftStick_Left || K == E::Gamepad_LeftStick_Right || K == E::Gamepad_RightStick_Up || K == E::Gamepad_RightStick_Down || K == E::Gamepad_RightStick_Left || K == E::Gamepad_RightStick_Right) return true;
		FString From; const FString Was = AltInput::Of(A).Name; const bool bOk = AltInput::Rebind(A, K, G->Save, From); Ask = EAltAct::Count; Sound(bOk ? TEXT("S_UiPick") : TEXT("S_UiBack")); G->Keep();
		if (!bOk) Note(K.IsGamepadKey() ? Was + TEXT(" works with a stick, so it has no button.") : Label(K) + TEXT(" is already a second key for another control."), true); else if (PLATFORM_MAC && (K == E::LeftControl || K == E::RightControl)) Note(TEXT("Set. On a Mac, Ctrl with an arrow key moves between desktops, so do not steer with the arrows while you hold it."), false); else Note(From.IsEmpty() ? Was + TEXT(" is now ") + Label(K) + TEXT(".") : Was + TEXT(" is now ") + Label(K) + TEXT(". ") + From + TEXT(" took the old one."), false); return true;
	}
	if (K == E::Up || K == E::Gamepad_DPad_Up || K == E::Gamepad_LeftStick_Up) { Move(0, -1); return true; } if (K == E::Down || K == E::Gamepad_DPad_Down || K == E::Gamepad_LeftStick_Down) { Move(0, 1); return true; } if (K == E::Left || K == E::Gamepad_DPad_Left || K == E::Gamepad_LeftStick_Left) { Move(-1, 0); return true; } if (K == E::Right || K == E::Gamepad_DPad_Right || K == E::Gamepad_LeftStick_Right) { Move(1, 0); return true; }
	if (K == E::Enter || K == E::SpaceBar || K == E::Gamepad_FaceButton_Bottom) { if (!bRepeat) Use(At); return true; } return false;
}

FReply SAltMenu::OnMouseMove(const FGeometry& G, const FPointerEvent& E)
{
	const FVector2f M = FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / U; if (!Drag.IsEmpty()) { if (const FItem* I = Find(Drag); I && I->Slide) { const TFunction<void(float)> Set = I->Slide; Set(FMath::Clamp((M.X - I->Bar.Min.X) / (I->Bar.Max.X - I->Bar.Min.X), 0.f, 1.f)); } return FReply::Handled(); }
	if (E.GetCursorDelta().IsNearlyZero() || Waiting()) return FReply::Handled(); for (int32 K = Items.Num() - 1; K >= 0; --K) if (Items[K].R.IsInside(M)) { Lit(Items[K].Id); break; } return FReply::Handled();
}
FReply SAltMenu::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Handled(); const TSharedRef<SWidget> Me = AsShared(); const FVector2f M = FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / U;
	for (int32 K = Items.Num() - 1; K >= 0; --K) if (Items[K].R.IsInside(M))
	{
		const FItem I = Items[K]; Lit(I.Id, false); if (I.Slide) { Drag = I.Id; if (M.X > I.Bar.Min.X - 12) I.Slide(FMath::Clamp((M.X - I.Bar.Min.X) / (I.Bar.Max.X - I.Bar.Min.X), 0.f, 1.f)); return FReply::Handled().CaptureMouse(Me); } if (I.Step && !I.Do) { Sound(TEXT("S_UiMove")); I.Step(I.Bar.bIsValid && M.X < I.Bar.GetCenter().X ? -1 : 1); return FReply::Handled(); } Use(I.Id); return FReply::Handled();
	}
	return FReply::Handled();
}
FReply SAltMenu::OnMouseButtonUp(const FGeometry&, const FPointerEvent&) { if (Drag.IsEmpty()) return FReply::Handled(); Drag.Reset(); Sound(TEXT("S_UiPick"), 0.5f); return FReply::Handled().ReleaseMouseCapture(); }
FCursorReply SAltMenu::OnCursorQuery(const FGeometry& G, const FPointerEvent& E) const { const FVector2f M = FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / U; for (const FItem& I : Items) if (I.R.IsInside(M)) return FCursorReply::Cursor(I.bDisabled ? EMouseCursor::Default : EMouseCursor::Hand); return FCursorReply::Cursor(EMouseCursor::Default); }

int32 SAltMenu::OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	SAltMenu* Me = const_cast<SAltMenu*>(this); if (!Game.IsValid()) return Layer; const FVector2f S(G.GetLocalSize()); if (S.X < 8 || S.Y < 8) return Layer; Me->U = FMath::Min(S.X / 1920, S.Y / 1080); Me->W = S.X / U; Me->H = S.Y / U; Me->Size = FVector2f(W, H);
	const double Now = FPlatformTime::Seconds(); Me->Dt = FMath::Clamp(float(Now - Last), 0.f, 0.1f); Me->Last = Now; const FGeometry C = G.MakeChild(FVector2f(W, H), FSlateLayoutTransform(U)); Me->Items.Reset(); Me->Seen.Reset(); FAltPen P{ Out, C, Layer }; P.Seen = &Me->Seen; Me->Draw(P); return P.L + 1;
}
float SAltMenu::Item(const FString& Id, float X, float Y, float Wd, float Ht, const FString& Say, TFunction<void()> Do, TFunction<void(int32)> Step, TFunction<void(float)> Slide, const FBox2f& Bar, bool bDisabled, const FString& Error, bool bCustomDeny)
{
	Items.Add({ Id, Say, Error, FBox2f(FVector2f(X, Y), FVector2f(X + Wd, Y + Ht)), Bar, MoveTemp(Do), MoveTemp(Step), MoveTemp(Slide), bDisabled, bCustomDeny }); if (At.IsEmpty()) At = Id; float& L = Glow.FindOrAdd(Id, 0); L = FMath::FInterpTo(L, At == Id ? 1.f : 0.f, Dt, 16); return L;
}
void SAltMenu::Draw(FAltPen& P)
{
	Backdrop(P); P.L += 3; const float In = Smooth((FPlatformTime::Seconds() - Opened) / 0.24); P.A = In; P.Dx = (1 - In) * (bInward ? 22 : -22);
	switch (Page) { case EAltPage::Main: PageMain(P); break; case EAltPage::Missions: PageMissions(P); break; case EAltPage::Brief: PageBrief(P); break; case EAltPage::Drones: PageDrones(P); break; case EAltPage::Settings: PageSettings(P); break; case EAltPage::Controls: PageControls(P); break; case EAltPage::Pause: PagePause(P); break; default: PageResult(P); }
	if (!Find(At) && Items.Num()) At = Items[0].Id; P.Dx = 0; Foot(P);
}
// The film, or the still, or the frozen flight behind a pause; and the dark over it that makes the words easy to read.
void SAltMenu::Backdrop(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); const bool bHome = Page == EAltPage::Main || Page == EAltPage::Pause || Page == EAltPage::Result, bOver = G->State != EAltState::Menu; Shade = FMath::FInterpTo(Shade, bHome ? 0.f : 1.f, Dt, 9);
	if (!bOver)
	{
		const FSlateBrush *Film = G->Save->bMotion ? G->Film.Frame() : nullptr, *Still = Picture(TEXT("title")); FilmIn = Film ? FMath::Min(1.f, FilmIn + Dt * 1.6f) : 0; if (Still || Film) { P.Pic(0, 0, W, H, Still); if (Film) { ++P.L; P.A = FilmIn; P.Pic(0, 0, W, H, Film); P.A = 1; } } P.L += 1;
	}
	else P.Box(0, 0, W, H, Thin(Coal, 0.30f));
	++P.L; P.Fade(0, 0, W, H, Coal, { { 0, .93f }, { .24f, .84f }, { .48f, .34f }, { .66f, 0 }, { 1, 0 } }); ++P.L; P.Fade(0, H - 300, W, 300, Coal, { { 0, 0 }, { .6f, .70f }, { 1, .92f } }, true); if (Page == EAltPage::Main) { P.Fade(0, 0, W, 300, Coal, { { 0, .45f }, { 1, 0 } }, true); ++P.L; P.Corner(W - 960, 0, 960, 560, Coal, { { 0, 0 }, { .15f, .14f }, { .32f, .56f }, { .48f, .92f }, { .58f, 1 }, { 1, 1 } }, { { 0, .74f }, { .38f, .72f }, { .52f, .54f }, { .68f, .28f }, { .84f, .08f }, { 1, 0 } }); } if (Shade > 0.004f) { ++P.L; P.Box(0, 0, W, H, Thin(Coal, Shade * 0.80f)); }
}
void SAltMenu::Head(FAltPen& P, const FString& T, const FString& Under) { P.Say(T, Edge - 3, 112, EAltFont::Title, 62, Paper); P.Say(Under, Edge, 172, EAltFont::Text, 25, Blue); }
// The line at the bottom: what the chosen thing does, and which keys or buttons to use, for whichever was used last.
void SAltMenu::Foot(FAltPen& P)
{
	const float Y = H - 114, M = Y + 42; P.A = 1; P.Box(Edge, Y, W - 2 * Edge, 1.2f, Thin(Paper, 0.2f)); const AAltGameMode* G = Game.Get(); const bool bPad = G->bPadLast, bFirst = !Trail.Num() && Page != EAltPage::Pause;
	float X = W - Edge; auto Hint = [&](const TArray<FString>& Caps, const TCHAR* What) { X -= Wide(What, EAltFont::Text, 23); P.Say(What, X, M, EAltFont::Text, 23, Thin(Paper, 0.82f)); X -= 10; for (int32 I = Caps.Num() - 1; I >= 0; --I) X -= P.KeyCap(Caps[I], X, M, 19, Paper, 0, true) + 8; X -= 26; };
	if (Waiting()) Hint({ TEXT("Esc") }, TEXT("Cancel")); else { if (!bFirst || Page == EAltPage::Result) Hint({ bPad ? TEXT("B") : TEXT("Esc") }, Trail.Num() ? TEXT("Back") : Page == EAltPage::Pause ? TEXT("Resume") : TEXT("Main menu")); Hint({ bPad ? TEXT("A") : TEXT("Enter") }, TEXT("Select")); if (bPad) Hint({ TEXT("D-pad") }, TEXT("Choose")); else Hint({ TEXT("\u2191"), TEXT("\u2193") }, TEXT("Choose")); }
	const float Since = FPlatformTime::Seconds() - ToldAt; const FItem* I = Find(At); const bool bNews = Since >= 0 && Since < 5.5f; const float ToastA = bNews ? FMath::Min(FMath::Clamp(Since / 0.14f, 0.f, 1.f), FMath::Clamp((5.5f - Since) / 0.9f, 0.f, 1.f)) : 1.f;
	const bool bErrFocus = !Waiting() && !bNews && I && I->bDisabled;
	const FString T = Waiting() ? FString::Printf(TEXT("Press the key or button for \u201C%s\u201D."), AltInput::Of(Ask).Name) : bNews ? Told : bErrFocus ? (I->Error.IsEmpty() ? I->Say : I->Error) : I ? I->Say : FString();
	const bool bRed = !Waiting() && (bNews && bToldErr || bErrFocus);
	const FLinearColor MsgCol = Waiting() ? Amber : bRed ? Paper : bNews ? Amber : Paper;
	const TArray<FString> L = Wrap(T, EAltFont::Text, 23, X - Edge - 44);
	if (bRed && L.Num()) { const float Ph = L.Num() > 1 ? 66.f : 40.f; float Tw = 0; for (int32 K = 0; K < FMath::Min(2, L.Num()); ++K) Tw = FMath::Max(Tw, Wide(L[K], EAltFont::Text, L.Num() > 1 ? 21 : 23)); P.Box(Edge, M - Ph / 2, Tw + 34, Ph, Thin(Red, 0.16f * ToastA), 3); P.Box(Edge, M - Ph / 2, 4, Ph, Thin(Red, 0.92f * ToastA), 2); ++P.L; }
	for (int32 K = 0; K < FMath::Min(2, L.Num()); ++K) P.Say(L[K], Edge + (bRed ? 18 : 0), M + (L.Num() > 1 ? (K - 0.5f) * 29 : 0), EAltFont::Text, L.Num() > 1 ? 21 : 23, Thin(MsgCol, ToastA));
	if (bRed && L.Num()) --P.L;
}
// A list that hangs on an altitude tape, like the one in flight. The amber needle slides to the chosen line.
void SAltMenu::List(FAltPen& P, float Y, const TArray<FLine>& L)
{
	const float Row = 76, X = Edge, Ht = Row * L.Num(); P.Box(X, Y, 2, Ht, Thin(Paper, 0.5f)); for (int32 I = 0; I < L.Num() * 5; ++I) { const bool bBig = I % 5 == 2; P.Box(X, Y + 7.6f + I * 15.2f - 1, bBig ? 18 : 9, bBig ? 2 : 1.5f, Thin(Paper, bBig ? 0.55f : 0.32f)); }
	++P.L; for (int32 I = 0; I < L.Num(); ++I) { const float Wd = Wide(L[I].Name, EAltFont::MenuBold, 42), G = Item(L[I].Id, X, Y + I * Row, 54 + Wd + 60, Row, L[I].Say, L[I].Do); P.Say(L[I].Name, X + 54 + 12 * G, Y + (I + 0.5f) * Row, G > 0.5f ? EAltFont::MenuBold : EAltFont::Menu, 42, Mix(Paper, Amber, G)); }
	const int32 On = L.IndexOfByPredicate([&](const FLine& N) { return N.Id == At; }); if (On < 0) return; const float To = Y + (On + 0.5f) * Row; Needle = Needle < 0 ? To : FMath::FInterpTo(Needle, To, Dt, 17); const float A = X - 1; ++P.L; P.Tri({ A + 34, Needle }, { A, Needle - 10 }, { A + 7, Needle }, Amber); P.Tri({ A + 34, Needle }, { A + 7, Needle }, { A, Needle + 10 }, Amber);
}

void SAltMenu::PageMain(FAltPen& P)
{
	P.Say(TEXT("ALTITUDE"), Edge - 6, 152, EAltFont::Title, 112, Paper); P.Say(TEXT("High-altitude flight. Zero room for error."), Edge, 236, EAltFont::Text, 27, Blue);
	List(P, 262 + (H - 114 - 262 - 380) / 2, { { TEXT("play"), TEXT("Play"), TEXT("Choose a mission, your drone and the weather."), [this] { Go(EAltPage::Missions); } }, { TEXT("drones"), TEXT("Drones"), TEXT("Look over both drones and fit the parts you have earned."), [this] { Go(EAltPage::Drones); } }, { TEXT("settings"), TEXT("Settings"), TEXT("Graphics, sound, sensitivity."), [this] { Go(EAltPage::Settings); } }, { TEXT("controls"), TEXT("Controls"), TEXT("Every key and button, and how to change them."), [this] { Go(EAltPage::Controls); } }, { TEXT("quit"), TEXT("Quit"), TEXT("Leave the game."), [] { FPlatformMisc::RequestExit(false); } } });
	// who made it, with links that open in the browser
	const float R = W - Edge; P.Say(TEXT("Designed and developed by"), R, 112, EAltFont::Text, 21, Thin(Paper, 0.86f), 1); P.Say(TEXT("Kinshuk Saxena"), R, 148, EAltFont::MenuBold, 34, Paper, 1); float X = R;
	auto Link = [&](const TCHAR* Id, const TCHAR* Name, const TCHAR* Say, const TCHAR* Url) { const float Wd = Wide(Name, EAltFont::Text, 24); X -= Wd; const float G = Item(Id, X - 14, 172, Wd + 28, 48, Say, [Url] { FPlatformProcess::LaunchURL(Url, nullptr, nullptr); }); P.Say(Name, X, 196, EAltFont::Text, 24, Mix(Blue, Amber, G)); P.Box(X, 214, Wd, 1.4f, Thin(Mix(Blue, Amber, G), 0.45f + 0.55f * G)); X -= 36; };
	Link(TEXT("github"), TEXT("GitHub"), TEXT("Opens github.com/kinshukkush in your browser."), TEXT("https://github.com/kinshukkush")); Link(TEXT("linkedin"), TEXT("LinkedIn"), TEXT("Opens linkedin.com/in/kinshuk-saxena- in your browser."), TEXT("https://www.linkedin.com/in/kinshuk-saxena-/")); Link(TEXT("email"), TEXT("Email"), TEXT("Writes a mail to Kinshuksaxena3@gmail.com."), TEXT("mailto:Kinshuksaxena3@gmail.com?subject=ALTITUDE"));
}

void SAltMenu::PageMissions(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); Head(P, TEXT("Missions"), TEXT("Choose where to fly.")); P.Say(Thousands(G->Save->Points) + TEXT(" points"), W - Edge, 172, EAltFont::Text, 25, Thin(Paper, 0.86f), 1);
	const float Gap = 24, Cw = (W - 2 * Edge - 3 * Gap) / 4, Top = 214, Room = H - 114 - 26 - Top, Ch = FMath::Min((Room - Gap) / 2, 440.f), Y0 = Top + (Room - Ch * 2 - Gap) / 2; int32 Cell = 0; const TCHAR* Craft[] = { TEXT("Delta wing"), TEXT("Gun drone"), TEXT("Either drone") };
	for (int32 I = 0; I < int32(EAltMission::Count); ++I)
	{
		const EAltMission M = EAltMission(I); const FAltMissionInfo& Info = AltMissionInfo(M); const int32 Span = I == 0 ? 2 : 1; const float X = Edge + (Cell % 4) * (Cw + Gap), Y = Y0 + (Cell / 4) * (Ch + Gap), Wd = Cw * Span + Gap * (Span - 1); Cell += Span; const float* T = G->Save->BestTime.Find(Info.Id); const int32* Sc = G->Save->BestScore.Find(Info.Id);
		const float L = Item(TEXT("m_") + Info.Id.ToString(), X, Y, Wd, Ch, Brief(M).Steps, [this, M] { Chosen = M; Go(EAltPage::Brief); }), Ph = Ch - 158; P.Box(X, Y, Wd, Ch, Thin(Coal, 0.72f)); ++P.L; P.Pic(X, Y, Wd, Ph, Picture(Info.Id.ToString()), Mix(FLinearColor(0.72f, 0.72f, 0.74f), FLinearColor::White, L), 0.05f * L, FVector2f(0.5f, Span == 2 ? 0.62f : 0.5f)); ++P.L; P.Fade(X, Y + Ph - 60, Wd, 60, Coal, { { 0, 0 }, { 1, .72f } }, true); ++P.L;
		P.Say(Info.Name, X + 20, Y + Ph + 24, EAltFont::MenuBold, 29, Mix(Paper, Amber, L)); P.Tell(Info.Brief, X + 20, Y + Ph + 56, Wd - 40, EAltFont::Text, 19, Thin(Paper, 0.86f), 1.32f); const float By = Y + Ch - 22; P.Say(M == EAltMission::FreeFlight ? FString(TEXT("No clock")) : T ? TEXT("Best ") + Clock(*T) + (Sc ? TEXT("  \u00B7  ") + Thousands(*Sc) : FString()) : FString(TEXT("Not flown yet")), X + 20, By, EAltFont::Bold, 19, T ? Amber : Thin(Blue, 0.95f)); P.Say(Craft[Brief(M).Craft], X + Wd - 20, By, EAltFont::Text, 19, Thin(Paper, 0.80f), 1);
		P.Box(X, Y, Wd, Ch, FLinearColor::Transparent, 3, Mix(Thin(Paper, 0.18f), Amber, L), 1.2f + 1.3f * L); P.L -= 3;
	}
	P.L += 4;
}
void SAltMenu::PageBrief(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); const FAltMissionInfo& Info = AltMissionInfo(Chosen); const FAltBrief& B = Brief(Chosen); Head(P, Info.Name, Info.Brief); const float Rw = 640, Rx = W - Edge - Rw, Lw = Rx - Edge - 70, Top = 232; const bool bNight = Chosen == EAltMission::NightRaid;
	const int32 Craft = B.Craft == 2 ? G->Save->Craft : B.Craft; if (First != Info.Id.ToString()) { First = Info.Id.ToString(); At = TEXT("b_start"); } const float Dw = (Lw - 24) / 2, Rest = H - 114 - 34 - (Top + 28) - 78, Wh = FMath::Min(Rest * 0.30f, 220.f), Dh = FMath::Min(Rest - Wh, 470.f); P.Say(TEXT("Drone"), Edge, Top, EAltFont::Bold, 23, Blue); if (B.Craft != 2) P.Say(TEXT("This mission is built for one drone."), Edge + Lw, Top, EAltFont::Text, 21, Thin(Paper, 0.8f), 1);
	for (int32 I = 0; I < 2; ++I)
	{
		const FString Id = I ? TEXT("b_gun") : TEXT("b_wing"); const bool bCan = B.Craft == 2 || B.Craft == I, bOn = Craft == I; const FString ErrMsg = I ? TEXT("The gun drone cannot fly this mission. Choose Free flight or Night raid to fly it.") : TEXT("The delta wing cannot fly this mission. Choose another mission to fly it.");
		const float X = Edge + I * (Dw + 24), Y = Top + 28, L = Item(Id, X, Y, Dw, Dh, !bCan ? ErrMsg : FString(I ? TEXT("Hovers, turns on the spot, carries two guns and eight rockets.") : TEXT("Fast and far, but it can never stop in the air.")), [G, I, bCan] { if (bCan && G->Save->Craft != I) { G->Save->Craft = I; G->Keep(); } }, nullptr, nullptr, FBox2f(ForceInit), !bCan, ErrMsg);
		const float Den = DeniedGlow(Id), ShakeX = Den > 0.05f ? FMath::Sin(Den * 26.f) * Den * 7.f : 0.f;
		P.Box(X + ShakeX, Y, Dw, Dh, Thin(Coal, bCan ? 0.72f : 0.50f)); ++P.L;
		P.Pic(X + ShakeX, Y, Dw, Dh, Picture(I ? TEXT("Gun") : TEXT("Wing")), bCan ? Mix(FLinearColor(0.7f, 0.7f, 0.72f), FLinearColor::White, bOn ? 1 : L) : FLinearColor(0.18f, 0.19f, 0.21f, 0.48f), 0, FVector2f(I ? 0.58f : 0.40f, 0.5f)); ++P.L;
		P.Fade(X + ShakeX, Y + Dh - 120, Dw, 120, Coal, { { 0, 0 }, { 1, bCan ? .9f : .78f } }, true); ++P.L;
		P.Say(I ? TEXT("Gun drone") : TEXT("Delta wing"), X + ShakeX + 20, Y + Dh - 32, EAltFont::MenuBold, 28, bOn ? Amber : Thin(Paper, bCan ? 1 : 0.48f));
		P.Say(bOn ? TEXT("Chosen") : bCan ? TEXT("") : TEXT("Not for this mission"), X + ShakeX + Dw - 20, Y + Dh - 32, EAltFont::Text, 20, bOn ? Amber : Mix(Thin(Paper, 0.50f), Paper, FMath::Max(L * 0.75f, Den)), 1);
		if (!bCan && (L > 0.05f || Den > 0.05f)) { const float EA = FMath::Clamp(FMath::Max(L * 0.92f, Den), 0.f, 0.96f); P.Box(X + ShakeX + 14, Y + Dh - 110, Dw - 28, 56, Thin(Coal, 0.88f * EA), 3, Thin(Red, 0.72f * EA), 1.2f); P.Box(X + ShakeX + 14, Y + Dh - 110, 4, 56, Thin(Red, 0.92f * EA), 2); ++P.L; P.Tell(ErrMsg, X + ShakeX + 28, Y + Dh - 93, Dw - 52, EAltFont::Text, 17, Thin(Paper, EA), 1.22f); --P.L; }
		const FLinearColor EdgeC = bCan ? Mix(Thin(bOn ? Amber : Paper, bOn ? 0.6f : 0.18f), Amber, L) : Mix(Thin(Paper, 0.10f), Thin(Red, 0.75f), FMath::Max(L * 0.55f, Den));
		P.Box(X + ShakeX, Y, Dw, Dh, FLinearColor::Transparent, 3, EdgeC, 1.2f + (bCan ? 1.3f * L : 0.8f * FMath::Max(L, Den))); P.L -= 3;
	}
	const float Wy = Top + 28 + Dh + 50, Ww = (Lw - 4 * 16) / 5; P.Say(TEXT("Weather"), Edge, Wy, EAltFont::Bold, 23, Blue); if (bNight) P.Say(TEXT("The raid is always flown at night."), Edge + Lw, Wy, EAltFont::Text, 21, Thin(Paper, 0.8f), 1); const TCHAR* Say[] = { TEXT("Light wind and a long view."), TEXT("You see a few hundred metres. Fly by the instruments."), TEXT("Hard wind and driving snow. The battery drains faster in the cold."), TEXT("Low sun and strong wind."), TEXT("Moonlight only. Use night vision and the lamp.") };
	for (int32 I = 0; I < 5; ++I)
	{
		const FString Id = FString::Printf(TEXT("b_w%d"), I); const EAltWeather We = EAltWeather(I); const bool bOn = bNight ? I == 4 : G->Weather_ == We, bCan = !bNight || I == 4; const FString ErrMsg = TEXT("Locked to Night for this mission. Choose another mission to change the weather.");
		const float X = Edge + I * (Ww + 16), Y = Wy + 28, L = Item(Id, X, Y, Ww, Wh, bCan ? Say[I] : ErrMsg, [G, We, bCan] { if (bCan) G->SetWeather(We); }, nullptr, nullptr, FBox2f(ForceInit), !bCan, ErrMsg);
		const float Den = DeniedGlow(Id), ShakeX = Den > 0.05f ? FMath::Sin(Den * 26.f) * Den * 5.f : 0.f;
		P.Box(X + ShakeX, Y, Ww, Wh, Thin(Coal, bCan ? 0.72f : 0.45f)); ++P.L;
		P.Pic(X + ShakeX, Y, Ww, Wh, Picture(FString::Printf(TEXT("w%d"), I)), bCan ? Mix(FLinearColor(0.7f, 0.7f, 0.72f), FLinearColor::White, bOn ? 1 : L) : FLinearColor(0.18f, 0.19f, 0.21f, 0.45f)); ++P.L;
		P.Fade(X + ShakeX, Y + Wh - 76, Ww, 76, Coal, { { 0, 0 }, { 1, bCan ? .9f : .78f } }, true); ++P.L;
		P.Say(AltLook(We).Name, X + ShakeX + 14, Y + Wh - 22, EAltFont::MenuBold, 21, bOn ? Amber : Thin(Paper, bCan ? 1 : 0.42f));
		if (!bCan) P.Say(TEXT("Night only"), X + ShakeX + 14, Y + Wh - 50, EAltFont::Text, 16, Mix(Thin(Paper, 0.46f), Red, FMath::Max(L * 0.75f, Den)));
		const FLinearColor EdgeC = bCan ? Mix(Thin(bOn ? Amber : Paper, bOn ? 0.6f : 0.18f), Amber, L) : Mix(Thin(Paper, 0.10f), Thin(Red, 0.75f), FMath::Max(L * 0.55f, Den));
		P.Box(X + ShakeX, Y, Ww, Wh, FLinearColor::Transparent, 3, EdgeC, 1.2f + (bCan ? 1.3f * L : 0.8f * FMath::Max(L, Den))); P.L -= 3;
	}
	// right: the place, what to do, what was done before, and the way in
	const float Pt = Top - 12, Bottom = Wy + 28 + Wh, Bh = 78; P.Box(Rx, Pt, Rw, Bottom - Pt, Thin(Coal, 0.72f), 3, Thin(Paper, 0.14f), 1.2f); ++P.L; const float Ph = (Bottom - Pt) * 0.46f; P.Pic(Rx + 1, Pt + 1, Rw - 2, Ph, Picture(Info.Id.ToString())); ++P.L; float Y = Pt + Ph + 36; Y += P.Tell(B.Steps, Rx + 28, Y, Rw - 56, EAltFont::Text, 22, Paper); Y += 12;
	const float* T = G->Save->BestTime.Find(Info.Id); const int32* Sc = G->Save->BestScore.Find(Info.Id); auto Fact = [&](const TCHAR* N, const FString& V, const FLinearColor& C) { P.Say(N, Rx + 28, Y, EAltFont::Text, 21, Blue); P.Say(V, Rx + Rw - 28, Y, EAltFont::Bold, 21, C, 1); Y += 33; }; Fact(TEXT("Falling moons"), B.Moons, Paper); if (Chosen != EAltMission::FreeFlight) { Fact(TEXT("Best time"), T ? Clock(*T) : FString(TEXT("Not flown yet")), T ? Amber : Paper); if (Sc) Fact(TEXT("Best points"), Thousands(*Sc), Amber); }
	const float By = Bottom - Bh - 22, L = Item(TEXT("b_start"), Rx + 28, By, Rw - 56, Bh, TEXT("Take off."), [G, this] { G->StartMission(Chosen); }); P.Box(Rx + 28, By, Rw - 56, Bh, Mix(Thin(Amber, 0.16f), Amber, L), 4, Amber, 1.6f); ++P.L; P.Say(TEXT("Start flight"), Rx + Rw / 2, By + Bh / 2, EAltFont::MenuBold, 32, Mix(Amber, Coal, L), 0.5f);
}
void SAltMenu::PageDrones(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); UAltSave* S = G->Save; Head(P, TEXT("Drones"), TEXT("Both are yours from the start. Points come from flying, and nothing here costs money.")); const float Gap = 28, Cw = (W - 2 * Edge - Gap) / 2, Top = 218, Bh = 220, By = H - 114 - 30 - Bh, Ch = FMath::Min(By - 62 - Top, 480.f), Pw = Cw * 0.56f;
	struct FSpec { const TCHAR *N, *V; }; static const FSpec Wing[] = { { TEXT("Span"), TEXT("2.57 m") }, { TEXT("Weight"), TEXT("40 kg") }, { TEXT("Flies"), TEXT("Fast, far, never still") }, { TEXT("Carries"), TEXT("Sensor pod, scanner") }, { TEXT("Missions"), TEXT("Five") } }, Gun[] = { { TEXT("Rotors"), TEXT("Four, in rings") }, { TEXT("Weight"), TEXT("34 kg") }, { TEXT("Flies"), TEXT("Hovers, turns on the spot") }, { TEXT("Carries"), TEXT("Two guns, eight rockets") }, { TEXT("Missions"), TEXT("Night raid") } };
	for (int32 I = 0; I < 2; ++I)
	{
		const float X = Edge + I * (Cw + Gap); const bool bOn = S->Craft == I; const float L = Item(I ? TEXT("d_gun") : TEXT("d_wing"), X, Top, Cw, Ch, bOn ? TEXT("Your drone for free flight.") : TEXT("Make this your drone for free flight."), [G, S, I] { S->Craft = I; G->Keep(); }); P.Box(X, Top, Cw, Ch, Thin(Coal, 0.72f)); ++P.L; P.Pic(X, Top, Pw, Ch, Picture(I ? TEXT("Gun") : TEXT("Wing")), Mix(FLinearColor(0.78f, 0.78f, 0.8f), FLinearColor::White, L), 0.04f * L, FVector2f(I ? 0.58f : 0.40f, 0.5f)); ++P.L;
		const float Tx = X + Pw + 28, Tw = Cw - Pw - 52; P.Say(I ? TEXT("Gun drone") : TEXT("Delta wing"), Tx, Top + 42, EAltFont::MenuBold, 34, Mix(Paper, Amber, L)); float Y = Top + 98; const float Step = FMath::Min(62.f, (Ch - 98 - 62) / 5); for (const FSpec& F : I ? Gun : Wing) { P.Say(F.N, Tx, Y - 11, EAltFont::Text, 18, Blue); P.Say(F.V, Tx, Y + 13, EAltFont::Text, 21, Paper); Y += Step; } P.Say(bOn ? TEXT("Your drone for free flight") : TEXT("Choose for free flight"), Tx, Top + Ch - 28, EAltFont::Bold, 19, bOn ? Amber : Thin(Paper, 0.8f)); (void)Tw; P.Box(X, Top, Cw, Ch, FLinearColor::Transparent, 3, Mix(Thin(bOn ? Amber : Paper, bOn ? 0.55f : 0.18f), Amber, L), 1.2f + 1.3f * L); P.L -= 2;
	}
	P.Say(TEXT("Parts for both drones"), Edge, By - 28, EAltFont::Bold, 23, Blue); P.Say(Thousands(S->Points) + TEXT(" points to spend"), W - Edge, By - 28, EAltFont::Bold, 23, Amber, 1); const TArray<FAltPart>& Parts = AltParts(); const float Aw = (W - 2 * Edge - 16 * (Parts.Num() - 1)) / Parts.Num();
	for (int32 I = 0; I < Parts.Num(); ++I)
	{
		const FAltPart& Q = Parts[I]; const FString Id = TEXT("d_") + Q.Id.ToString(); const bool bHas = S->Has(Q.Id), bCan = S->Points >= Q.Cost, bBlocked = !bHas && !bCan;
		const FString ErrMsg = FString::Printf(TEXT("You need %s more points. Fly missions, and fly close to the rock."), *Thousands(Q.Cost - S->Points));
		const float X = Edge + I * (Aw + 16), L = Item(Id, X, By, Aw, Bh, bHas ? FString(TEXT("Already fitted.")) : bCan ? FString::Printf(TEXT("Fit it for %s points."), *Thousands(Q.Cost)) : FString::Printf(TEXT("You need %s more points."), *Thousands(Q.Cost - S->Points)), [this, G, S, Q, Id] { if (S->Has(Q.Id)) { Sound(TEXT("S_UiMove"), 0.8f); Note(FString(Q.Name) + TEXT(" is already fitted."), false); return; } if (S->Buy(Q.Id)) { Sound(TEXT("S_UiPick"), 0.8f); G->Keep(); Note(FString(Q.Name) + TEXT(" fitted."), false); } else Deny(Id, FString::Printf(TEXT("You need %s more points. Fly missions, and fly close to the rock."), *Thousands(Q.Cost - S->Points))); }, nullptr, nullptr, FBox2f(ForceInit), bBlocked, ErrMsg, true);
		const float Den = DeniedGlow(Id), ShakeX = Den > 0.05f ? FMath::Sin(Den * 26.f) * Den * 5.f : 0.f;
		const FLinearColor EdgeC = bBlocked ? Mix(Thin(Paper, 0.12f), Thin(Red, 0.72f), FMath::Max(L * 0.55f, Den)) : Mix(Thin(Paper, 0.18f), Amber, L);
		P.Box(X + ShakeX, By, Aw, Bh, Thin(Coal, bBlocked ? 0.45f : 0.72f), 3, EdgeC, 1.2f + (bBlocked ? 0.8f * FMath::Max(L, Den) : 1.3f * L)); ++P.L;
		const float Nh = P.Tell(Q.Name, X + ShakeX + 20, By + 36, Aw - 40, EAltFont::MenuBold, 25, bBlocked ? Thin(Paper, 0.48f) : Mix(Paper, Amber, L), 1.22f);
		P.Tell(Q.What, X + ShakeX + 20, By + 44 + Nh, Aw - 40, EAltFont::Text, 20, Thin(Paper, bBlocked ? 0.42f : 0.86f));
		P.Say(bHas ? FString(TEXT("Fitted")) : Thousands(Q.Cost) + TEXT(" points"), X + ShakeX + 20, By + Bh - 30, EAltFont::Bold, 21, bHas ? Blue : bCan ? Amber : Mix(Thin(Paper, 0.45f), Red, FMath::Max(L * 0.7f, Den))); --P.L;
	}
	P.L += 3;
}

void SAltMenu::Choice(FAltPen& P, const FString& Id, const FString& Name, const FString& Value, float X, float Y, float Wd, const FString& Say, TFunction<void(int32)> Step)
{
	const float Ht = RowH - 4, Vw = Wd * 0.50f, Vx = X + Wd - Vw, M = Y + Ht / 2, L = Item(Id, X - 18, Y, Wd + 36, Ht, Say, nullptr, MoveTemp(Step), nullptr, FBox2f(FVector2f(Vx, Y), FVector2f(X + Wd, Y + Ht))); if (L > 0.01f) P.Box(X - 18, Y + 3, Wd + 36, Ht - 6, Thin(Paper, 0.07f * L), 4); P.Box(X, Y + Ht - 1, Wd, 1, Thin(Paper, 0.12f)); ++P.L;
	P.Say(Name, X, M, EAltFont::Text, 25, Mix(Paper, Amber, L)); P.Say(Value, Vx + Vw / 2, M, EAltFont::Bold, 24, Mix(Paper, Amber, L), 0.5f); const FLinearColor C = Mix(Thin(Paper, 0.45f), Amber, L); for (const float S : { -1.f, 1.f }) { const float Cx = Vx + Vw / 2 + S * (Vw / 2 - 10); P.Tri({ Cx + S * 5, M }, { Cx - S * 5, M - 8 }, { Cx - S * 5, M + 8 }, C); } --P.L;
}
void SAltMenu::Slider(FAltPen& P, const FString& Id, const FString& Name, float V, const FString& Value, float X, float Y, float Wd, const FString& Say, TFunction<void(float)> Set, float Jump)
{
	const float Ht = RowH - 4, Vw = Wd * 0.50f, Vx = X + Wd - Vw, Bw = Vw - 92, M = Y + Ht / 2; const FBox2f Bar(FVector2f(Vx + 8, M - 4), FVector2f(Vx + 8 + Bw, M + 4)); const float L = Item(Id, X - 18, Y, Wd + 36, Ht, Say, nullptr, [Set, V, Jump](int32 D) { Set(FMath::Clamp(V + D * Jump, 0.f, 1.f)); }, Set, Bar); if (L > 0.01f) P.Box(X - 18, Y + 3, Wd + 36, Ht - 6, Thin(Paper, 0.07f * L), 4); P.Box(X, Y + Ht - 1, Wd, 1, Thin(Paper, 0.12f)); ++P.L;
	P.Say(Name, X, M, EAltFont::Text, 25, Mix(Paper, Amber, L)); const FLinearColor C = Mix(Paper, Amber, L); P.Box(Bar.Min.X, M - 2, Bw, 4, Thin(Paper, 0.24f), 2); P.Box(Bar.Min.X, M - 2, Bw * V, 4, C, 2); ++P.L; P.Box(Bar.Min.X + Bw * V - 9, M - 9, 18, 18, C, 9); --P.L; P.Say(Value, X + Wd, M, EAltFont::Bold, 22, C, 1); --P.L;
}
void SAltMenu::PageSettings(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); UAltSave* S = G->Save; Head(P, TEXT("Settings"), TEXT("Every change works at once and is kept for next time.")); const float Gap = 72, Cw = (W - 2 * Edge - 2 * Gap) / 3, Top = 270, Row = FMath::Clamp((H - 114 - 34 - Top) / 6, 78.f, 96.f); RowH = Row; const float X0 = Edge, X1 = Edge + Cw + Gap, X2 = Edge + 2 * (Cw + Gap); auto Name = [&](const TCHAR* T, float X) { P.Say(T, X, Top - 26, EAltFont::Bold, 24, Blue); }; auto YesNo = [](bool b) { return FString(b ? TEXT("On") : TEXT("Off")); }; auto Pc = [](float V) { return FString::Printf(TEXT("%.0f%%"), V * 100); }; float Y = Top;
	const TCHAR* Q[] = { TEXT("Low"), TEXT("Medium"), TEXT("High") }; Name(TEXT("Graphics"), X0); Choice(P, TEXT("s_quality"), TEXT("Quality"), Q[FMath::Clamp(S->Quality, 0, 2)], X0, Y, Cw, TEXT("Low is fastest. High has the finest light, shadow and rock."), [G, S](int32 D) { G->SetQuality((S->Quality + D + 3) % 3); G->Keep(); });
	Choice(P, TEXT("s_size"), TEXT("Resolution"), G->SizeName(), X0, Y += Row, Cw, G->FullScreen() ? TEXT("How finely the 3D picture is drawn. Words and figures always stay sharp.") : TEXT("The size of the window."), [G](int32 D) { G->NextSize(D); }); Choice(P, TEXT("s_window"), TEXT("Window"), G->FullScreen() ? TEXT("Full screen") : TEXT("Window"), X0, Y += Row, Cw, TEXT("Fill the screen, or fly in a window."), [G](int32) { G->SetFullScreen(!G->FullScreen()); });
	Choice(P, TEXT("s_vsync"), TEXT("VSync"), YesNo(S->bVSync), X0, Y += Row, Cw, TEXT("Waits for the screen, so the picture never tears."), [G, S](int32) { S->bVSync = !S->bVSync; G->ApplyScreen(); G->Keep(); }); Choice(P, TEXT("s_fps"), TEXT("Frame limit"), S->FpsLimit ? FString::Printf(TEXT("%d fps"), S->FpsLimit) : FString(TEXT("No limit")), X0, Y += Row, Cw, TEXT("A lower limit keeps the computer cooler and quieter."), [G, S](int32 D) { static const int32 F[] = { 30, 60, 90, 120, 0 }; int32 I = 0; for (int32 K = 0; K < 5; ++K) if (F[K] == S->FpsLimit) I = K; S->FpsLimit = F[(I + D + 5) % 5]; G->ApplyScreen(); G->Keep(); }); Choice(P, TEXT("s_motion"), TEXT("Moving background"), YesNo(S->bMotion), X0, Y += Row, Cw, TEXT("Off shows a still picture behind the menu."), [G, S](int32) { S->bMotion = !S->bMotion; G->Keep(); });
	Name(TEXT("Sound"), X1); Y = Top - Row; struct FVol { const TCHAR *Id, *N, *Say; float* V; }; for (const FVol& V : { FVol{ TEXT("s_master"), TEXT("Everything"), TEXT("The volume of the whole game."), &S->VolMaster }, FVol{ TEXT("s_music"), TEXT("Music"), TEXT("The music in the menu."), &S->VolMusic }, FVol{ TEXT("s_fx"), TEXT("Effects"), TEXT("Engine, wind, guns, explosions and falling rock."), &S->VolFx }, FVol{ TEXT("s_voice"), TEXT("Warning voice"), TEXT("The voice that calls out stalls, terrain and low battery."), &S->VolVoice } }) { float* At_ = V.V; Slider(P, V.Id, V.N, *At_, Pc(*At_), X1, Y += Row, Cw, V.Say, [G, At_](float X) { *At_ = FMath::RoundToFloat(X * 20) / 20; G->ApplySound(); G->Keep(); }); }
	Name(TEXT("Flying"), X2); Y = Top; auto Feel = [&](const TCHAR* Id, const TCHAR* N, float* V, const TCHAR* Say, float At_) { Slider(P, Id, N, FMath::Clamp((*V - 0.2f) / 1.8f, 0.f, 1.f), Pc(*V), X2, At_, Cw, Say, [G, S, V](float X) { *V = FMath::RoundToFloat((0.2f + X * 1.8f) * 20) / 20; AltInput::Tuning() = { S->MouseSense, S->PadSense, S->bInvertPitch }; G->Keep(); }, 0.05f / 1.8f); }; Feel(TEXT("s_mouse"), TEXT("Mouse and trackpad"), &S->MouseSense, TEXT("How far the drone turns when you move the mouse or slide a finger."), Y); Feel(TEXT("s_pad"), TEXT("Gamepad sticks"), &S->PadSense, TEXT("How strongly the sticks steer."), Y += Row);
	Choice(P, TEXT("s_invert"), TEXT("Invert pitch"), YesNo(S->bInvertPitch), X2, Y += Row, Cw, TEXT("On: pull back to look and fly up, as in an aircraft."), [G, S](int32) { S->bInvertPitch = !S->bInvertPitch; AltInput::Tuning() = { S->MouseSense, S->PadSense, S->bInvertPitch }; G->Keep(); }); Choice(P, TEXT("s_assist"), TEXT("Flight assist"), S->bAssisted ? TEXT("Assisted") : TEXT("Manual"), X2, Y += Row, Cw, TEXT("Assisted levels the drone when you let go. Manual leaves everything to you."), [G, S](int32) { S->bAssisted = !S->bAssisted; if (G->Drone) G->Drone->Controls.bAssisted = S->bAssisted; G->Keep(); });
	Choice(P, TEXT("s_hints"), TEXT("Key hints in flight"), YesNo(S->bHints), X2, Y += Row, Cw, FString::Printf(TEXT("%s hides and shows them while you fly."), *Label(AltInput::Of(EAltAct::Hints).Key)), [G, S](int32) { S->bHints = !S->bHints; G->Keep(); });
	const float Bx = X1, By = Top + 5 * Row + 6, L = Item(TEXT("s_reset"), Bx - 18, By, Cw + 36, 62, TEXT("Puts every setting on this page back as it was at first."), [this, G] { G->ResetSettings(); Note(TEXT("All settings are back to normal.")); }); P.Box(Bx, By, Cw, 62, Thin(Paper, 0.04f + 0.05f * L), 4, Mix(Thin(Paper, 0.28f), Amber, L), 1.2f + L); ++P.L; P.Say(TEXT("Reset these settings"), Bx + Cw / 2, By + 31, EAltFont::Text, 24, Mix(Paper, Amber, L), 0.5f);
}

void SAltMenu::PageControls(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); Head(P, TEXT("Controls"), TEXT("Choose a key or button, then press the new one.")); const float Gap = 60, Cw = (W - 2 * Edge - 2 * Gap) / 3, Top = 284, Room = H - 114 - 20 - Top, Row = FMath::Clamp(Room / 14.2f, 44.f, 54.f), Kx = Cw * 0.385f, Kw = Cw * 0.225f, Pw = Cw * 0.24f; const double Now = FPlatformTime::Seconds();
	auto Column = [&](int32 C, const TCHAR* Title, EAltAct A, EAltAct B, const TArray<TPair<FString, FString>>& Fixed)
	{
		const float X = Edge + C * (Cw + Gap); P.Say(Title, X, Top - 48, EAltFont::Bold, 24, Blue); P.Say(TEXT("Key"), X + Kx + Kw / 2, Top - 48, EAltFont::Text, 18, Thin(Paper, 0.7f), 0.5f); P.Say(TEXT("Gamepad"), X + Cw - Pw / 2, Top - 48, EAltFont::Text, 18, Thin(Paper, 0.7f), 0.5f); P.Box(X, Top - 28, Cw, 1.2f, Thin(Paper, 0.2f)); float Y = Top - 16;
		for (int32 I = int32(A); I <= int32(B); ++I)
		{
			const EAltAct Act = EAltAct(I); if (Act == EAltAct::Skip) continue; const FAltBind& Bi = AltInput::Of(Act); const float M = Y + Row / 2, Ch = Row - 9; P.Say(Bi.Name, X, M, EAltFont::Text, 22, Paper);
			auto Cell = [&](bool bPad, float Cx, float Cwd, const FKey& K) { const bool bAsk = Ask == Act && bAskPad == bPad, bOn = !bPad || K.IsValid(); if (!bOn) return; const float L = Item((bPad ? TEXT("p_") : TEXT("k_")) + Bi.Id.ToString(), Cx, Y, Cwd, Row, FString::Printf(TEXT("Change the %s for \u201C%s\u201D."), bPad ? TEXT("button") : TEXT("key"), Bi.Name), [this, Act, bPad] { Ask = Act; bAskPad = bPad; AskAt = FPlatformTime::Seconds(); }); const float Pulse = bAsk ? 0.55f + 0.45f * FMath::Sin((Now - AskAt) * 7) : 1; P.Box(Cx, M - Ch / 2, Cwd, Ch, bAsk ? Thin(Amber, 0.22f * Pulse) : Thin(Coal, 0.6f), 5, bAsk ? Thin(Amber, Pulse) : Mix(Thin(Paper, 0.30f), Amber, L), 1.2f + L); ++P.L; if (!bAsk && !Way(Cap(K)).IsZero()) P.Arrow(Cap(K), Cx + Cwd / 2, M, 20, Mix(Paper, Amber, L)); else P.Say(bAsk ? FString(TEXT("Press\u2026")) : Cap(K), Cx + Cwd / 2, M, EAltFont::Text, 20, bAsk ? Amber : Mix(Paper, Amber, L), 0.5f); --P.L; };
			Cell(false, X + Kx, Kw, Bi.Key); if (Bi.Alt.IsValid()) { const FString T = Cap(Bi.Alt); const bool bArrow = !Way(T).IsZero(); const float Ow = P.Say(bArrow ? FString(TEXT("or")) : TEXT("or ") + T, X + Kx + Kw + 10, M, EAltFont::Text, 18, Thin(Paper, 0.75f)); if (bArrow) P.Arrow(T, X + Kx + Kw + 10 + Ow + 15, M, 17, Thin(Paper, 0.75f)); } Cell(true, X + Cw - Pw, Pw, Bi.Pad); Y += Row;
		}
		for (const TPair<FString, FString>& F : Fixed) { const float M = Y + Row / 2; P.Say(F.Key, X, M, EAltFont::Text, 22, Thin(Paper, 0.8f)); P.Say(F.Value, X + Kx, M, EAltFont::Text, 20, Thin(Paper, 0.8f)); Y += Row; } return Y;
	};
	Column(0, TEXT("Delta wing"), EAltAct::RollLeft, EAltAct::DropPod, { { TEXT("Steer"), TEXT("Mouse, trackpad, right stick") }, { TEXT("Rudder, throttle"), TEXT("Left stick") } }); Column(1, TEXT("Gun drone"), EAltAct::Forward, EAltAct::Zoom, { { TEXT("Aim, move"), TEXT("Mouse; right and left stick") } }); const float Y = Column(2, TEXT("Both drones"), EAltAct::Camera, EAltAct::Pause, {}) + 24, X = Edge + 2 * (Cw + Gap);
	const float L = Item(TEXT("c_reset"), X, Y, Cw, 58, TEXT("Puts every key and button back as it was at first."), [this, G] { AltInput::Reset(G->Save); G->Keep(); Note(TEXT("All keys and buttons are back to normal.")); }); P.Box(X, Y, Cw, 58, Thin(Paper, 0.04f + 0.05f * L), 4, Mix(Thin(Paper, 0.28f), Amber, L), 1.2f + L); ++P.L; P.Say(TEXT("Reset all keys and buttons"), X + Cw / 2, Y + 29, EAltFont::Text, 23, Mix(Paper, Amber, L), 0.5f);
	if (PLATFORM_MAC) P.Tell(TEXT("On a Mac, Ctrl with an arrow key moves between desktops. Do not steer with the arrows while you hold Ctrl."), X, Y + 92, Cw, EAltFont::Text, 19, Thin(Blue, 0.95f));
}
void SAltMenu::PagePause(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); const AAltMission* M = G->Mission; P.Say(TEXT("Paused"), Edge - 4, 148, EAltFont::Title, 92, Paper); const FAltGoal* Go_ = M ? M->Goal() : nullptr; P.Say(AltMissionInfo(G->Mission_).Name, Edge, 224, EAltFont::Text, 27, Blue); if (Go_ && G->Mission_ != EAltMission::FreeFlight) P.Say(FString::Printf(TEXT("%s  \u00B7  %d of %d  \u00B7  %s"), *Go_->Text, M->Step + 1, M->Goals.Num(), *Clock(M->Time)), Edge, 266, EAltFont::Text, 23, Thin(Paper, 0.9f));
	List(P, 290 + FMath::Max(0.f, (H - 114 - 290 - 380) / 2), { { TEXT("resume"), TEXT("Resume"), TEXT("Back to the flight, exactly where it stopped."), [G] { G->Pause(false); } }, { TEXT("restart"), TEXT("Restart"), TEXT("Fly this mission again from the start."), [G] { G->Pause(false); G->Restart(); } }, { TEXT("settings"), TEXT("Settings"), TEXT("Graphics, sound, sensitivity."), [this] { Go(EAltPage::Settings); } }, { TEXT("controls"), TEXT("Controls"), TEXT("Every key and button, and how to change them."), [this] { Go(EAltPage::Controls); } }, { TEXT("leave"), TEXT("Main menu"), TEXT("Leave this flight. Your best results are kept."), [G] { G->Pause(false); G->ShowMenu(); } } });
}
void SAltMenu::PageResult(FAltPen& P)
{
	AAltGameMode* G = Game.Get(); const AAltDrone* D = G->Drone; P.Say(G->bWon ? TEXT("Home in one piece") : TEXT("Aircraft lost"), Edge - 4, 142, EAltFont::Title, 80, Paper); P.Say(AltMissionInfo(G->Mission_).Name, Edge, 212, EAltFont::Text, 27, Blue); struct FFact { FString N, V; FLinearColor C; }; TArray<FFact> F; const float* Best = G->Save->BestTime.Find(AltMissionInfo(G->Mission_).Id);
	if (G->bWon) { F.Add({ TEXT("Time"), Clock(G->LastTime), G->bRecord ? Amber : Paper }); F.Add({ G->bRecord ? TEXT("New best time") : TEXT("Best time"), Best ? Clock(*Best) : FString(TEXT("None")), G->bRecord ? Amber : Paper }); F.Add({ TEXT("Damage"), FString::Printf(TEXT("%.0f%%"), D->Damage.Total() * 100), Paper }); } else { F.Add({ TEXT("Speed at impact"), FString::Printf(TEXT("%.0f km/h"), D->CrashSpeed * 3.6), Paper }); F.Add({ TEXT("Time in the air"), Clock(G->LastTime), Paper }); }
	F.Add({ TEXT("Points for close flying"), Thousands(int32(D->Skim.Score)), Paper }); F.Add({ TEXT("Moon strikes survived"), FString::FromInt(G->Director ? G->Director->Survived : 0), Paper }); F.Add({ TEXT("Points earned"), Thousands(G->LastPoints), Amber }); const float Wd = 560, Top = 272; const float Since = FPlatformTime::Seconds() - Opened;
	for (int32 I = 0; I < F.Num(); ++I) { const float A = P.A, Y = Top + I * 48; P.A = A * Smooth((Since - 0.12f - I * 0.07f) / 0.3f); P.Say(F[I].N, Edge, Y, EAltFont::Text, 25, Thin(Paper, 0.88f)); P.Say(F[I].V, Edge + Wd, Y, EAltFont::Bold, 26, F[I].C, 1); P.Box(Edge, Y + 23, Wd, 1, Thin(Paper, 0.14f)); P.A = A; }
	const float Y0 = Top + F.Num() * 48, Room = H - 114 - Y0; List(P, Y0 + FMath::Max(8.f, (Room - 3 * 76) / 2), { { TEXT("again"), TEXT("Fly again"), TEXT("The same mission from the start."), [G] { G->Restart(); } }, { TEXT("missions"), TEXT("Missions"), TEXT("Choose another mission."), [G] { G->ShowMenu(); G->OpenPage(EAltPage::Missions); } }, { TEXT("leave"), TEXT("Main menu"), TEXT("Back to the first screen."), [G] { G->ShowMenu(); } } });
}
