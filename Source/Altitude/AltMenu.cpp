#include "AltMenu.h"
#include "AltGameMode.h"
#include "AltSave.h"
#include "AltDrone.h"
#include "Engine/Font.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformMisc.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
static FSlateFontInfo Font(float S, bool B) { static UFont* F = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")); S = S < 40 ? S * 1.32f : S * 1.12f; FSlateFontInfo I(F, S, B ? FName("Bold") : FName("Regular")); I.OutlineSettings = FFontOutlineSettings(S > 30 ? 2 : 1, FLinearColor(0.004f, 0.008f, 0.012f, 0.85f)); return I; }
static const FLinearColor Ice(0.88f, 0.94f, 0.97f), Hot(1.0f, 0.62f, 0.16f);
static FString Clock(float T) { return FString::Printf(TEXT("%d:%05.2f"), int32(T) / 60, FMath::Fmod(T, 60.f)); }

TSharedRef<SWidget> SAltMenu::Words(const FString& T, float S, float A, bool B, float Wrap) { return SNew(STextBlock).Text(FText::FromString(T)).Font(Font(S, B)).ColorAndOpacity(Ice.CopyWithNewOpacity(A)).WrapTextAt(Wrap).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.5f)); }
TSharedRef<SWidget> SAltMenu::Item(const FString& T, TFunction<void()> Do, float S, TFunction<FString()> Live)
{
	static const FButtonStyle Flat = FButtonStyle().SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource());
	TSharedPtr<SButton> B; TSharedPtr<STextBlock> L;
	SAssignNew(B, SButton).ButtonStyle(&Flat).ContentPadding(FMargin(0, 5)).OnClicked_Lambda([this, Do] { Do(); return FReply::Handled(); })[SAssignNew(L, STextBlock).Font(Font(S, false)).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.5f))];
	TWeakPtr<SButton> W = B; auto Lit = [W] { const TSharedPtr<SButton> P = W.Pin(); return P && (P->IsHovered() || P->HasKeyboardFocus()); };
	L->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([Lit] { return FSlateColor(Lit() ? Hot : Ice); })); L->SetText(TAttribute<FText>::CreateLambda([T, Live, Lit] { return FText::FromString((Lit() ? TEXT("\u2014  ") : TEXT("")) + T + (Live ? Live() : FString())); }));
	if (!First) First = B; return B.ToSharedRef();
}
void SAltMenu::Construct(const FArguments&, AAltGameMode* G, EAltPage P) { Game = G; Go(P); }
void SAltMenu::Go(EAltPage P)
{
	First.Reset(); AAltGameMode* G = Game.Get(); if (!G) return; UAltSave* S = G->Save; TWeakObjectPtr<AAltGameMode> W = Game;
	const TSharedRef<SVerticalBox> L = SNew(SVerticalBox), R = SNew(SVerticalBox); auto Add = [](const TSharedRef<SVerticalBox>& B, const TSharedRef<SWidget>& X, float Top = 0) { B->AddSlot().AutoHeight().Padding(0, Top, 0, 0)[X]; };
	auto Weather = [W] { return FString(AltLook(W->Weather_).Name); }; auto Quality = [W] { const TCHAR* N[] = { TEXT("Low"), TEXT("Medium"), TEXT("High") }; return FString(N[FMath::Clamp(W->Save->Quality, 0, 2)]); };
	auto Common = [&] { Add(L, Item(TEXT("Flight assist   "), [W] { W->Save->bAssisted = !W->Save->bAssisted; if (W->Drone) W->Drone->Controls.bAssisted = W->Save->bAssisted; }, 16, [W] { return FString(W->Save->bAssisted ? TEXT("Assisted") : TEXT("Manual")); })); Add(L, Item(TEXT("Graphics   "), [W] { W->SetQuality((W->Save->Quality + 1) % 3); }, 16, Quality)); };
	if (P == EAltPage::Main)
	{
		Add(L, Words(TEXT("ALTITUDE"), 64, 1, true)); Add(L, Words(TEXT("High-altitude flight. Zero room for error."), 17, 0.9f), 0);
		for (int32 I = 0; I < int32(EAltMission::Count); ++I) { const EAltMission M = EAltMission(I); const FAltMissionInfo& Info = AltMissionInfo(M); const float* T = S->BestTime.Find(Info.Id); Add(L, Item(Info.Name, [W, M] { W->StartMission(M); }, 22), I ? 0 : 34); Add(L, Words(FString(Info.Brief) + (T ? TEXT("  Best ") + Clock(*T) : TEXT("")), 13, 0.85f)); }
		Add(L, Item(TEXT("Drone for free flight   "), [W] { W->Save->Craft ^= 1; if (W->Save) W->Save->Store(); }, 16, [W] { return FString(W->Save->Craft ? TEXT("Gun drone") : TEXT("Delta wing")); }), 22);
		Add(L, Item(TEXT("Weather   "), [W] { W->SetWeather(EAltWeather((int32(W->Weather_) + 1) % int32(EAltWeather::Count))); }, 16, Weather)); Common(); Add(L, Item(TEXT("Hangar"), [this] { Go(EAltPage::Hangar); }, 16)); Add(L, Item(TEXT("Quit"), [] { FPlatformMisc::RequestExit(false); }, 16));
		Add(R, Words(TEXT("CONTROLS"), 14, 0.8f)); for (const TCHAR* C : { TEXT("Roll and pitch     A D  W S     right stick"), TEXT("Rudder     Q E     left stick"), TEXT("Throttle     Shift  Ctrl     left stick"), TEXT("Camera     C     Y"), TEXT("Assist     M     X"), TEXT("Release pod     F     B"), TEXT("Change drone     Tab     D-pad left"), TEXT("Night vision     N     Lamp     L"), TEXT("Restart     R     Pause     Esc"), TEXT(""), TEXT("GUN DRONE"), TEXT("Move     W A S D     left stick"), TEXT("Aim     mouse or arrows     right stick"), TEXT("Up     Space     Down     X     RB  LB"), TEXT("Guns     left click or J     RT"), TEXT("Rocket     right click or K     A"), TEXT("Zoom     Z     LT") }) Add(R, Words(C, 14, 0.95f), 5);
	}
	else if (P == EAltPage::Hangar)
	{
		Add(L, Words(TEXT("HANGAR"), 44, 1, true)); Add(L, SNew(STextBlock).Font(Font(16, false)).ColorAndOpacity(Ice.CopyWithNewOpacity(0.75f)).Text_Lambda([W] { return FText::FromString(FString::Printf(TEXT("%d points. Points come from flying, nothing here costs money."), W->Save->Points)); }));
		bool bTop = true; for (const FAltPart& X : AltParts()) { const FAltPart Part = X; Add(L, Item(Part.Name, [W, Part] { if (W->Save->Buy(Part.Id)) W->Save->Store(); }, 20, [W, Part] { return W->Save->Has(Part.Id) ? FString(TEXT("     fitted")) : FString::Printf(TEXT("     %d points"), Part.Cost); }), bTop ? 30 : 8); Add(L, Words(Part.What, 13, 0.85f)); bTop = false; }
		Add(L, Item(TEXT("Back"), [this] { Go(EAltPage::Main); }, 18), 30);
	}
	else if (P == EAltPage::Pause) { Add(L, Words(TEXT("PAUSED"), 44, 1, true)); Add(L, Item(TEXT("Resume"), [W] { W->Pause(false); }, 22), 28); Add(L, Item(TEXT("Restart"), [W] { W->Pause(false); W->Restart(); }, 22)); Common(); Add(L, Item(TEXT("Leave to title"), [W] { W->Pause(false); W->ShowMenu(); }, 22)); }
	else
	{
		Add(L, Words(G->bWon ? TEXT("HOME IN ONE PIECE") : TEXT("AIRCRAFT LOST"), 44, 1, true)); Add(L, Words(AltMissionInfo(G->Mission_).Name, 17, 0.9f)); const AAltDrone* D = G->Drone;
		TArray<FString> F; if (G->bWon) F.Add(FString::Printf(TEXT("Time   %s%s"), *Clock(G->LastTime), G->bRecord ? TEXT("     new best") : TEXT(""))); else F.Add(FString::Printf(TEXT("Impact   %.0f km/h"), D->CrashSpeed * 3.6)); F.Add(FString::Printf(TEXT("Near-miss points   %.0f"), D->Skim.Score)); F.Add(FString::Printf(TEXT("Impacts survived   %d"), G->Director ? G->Director->Survived : 0)); if (G->bWon) F.Add(FString::Printf(TEXT("Damage   %.0f%%"), D->Damage.Total() * 100)); F.Add(FString::Printf(TEXT("Points earned   %d"), G->LastPoints));
		bool bTop = true; for (const FString& X : F) { Add(L, Words(X, 18, 0.9f), bTop ? 24 : 4); bTop = false; } Add(L, Item(TEXT("Fly again"), [W] { W->Restart(); }, 22), 28); Add(L, Item(TEXT("Leave to title"), [W] { W->ShowMenu(); }, 22));
	}
	ChildSlot[SNew(SDPIScaler).DPIScale_Lambda([] { FVector2D V(1920, 1080); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(V); return FMath::Max(0.4f, float(V.Y / 1080.0)); })
		[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.005f, 0.012f, 0.02f, P == EAltPage::Main ? 0.30f : 0.52f))]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(80, 24)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.004f, 0.010f, 0.016f, 0.50f)).Padding(FMargin(44, 28))[SNew(SBox).MaxDesiredWidth(1000)[L]]]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 60, 50)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Visibility_Lambda([R] { return R->GetChildren()->Num() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }).BorderBackgroundColor(FLinearColor(0.004f, 0.010f, 0.016f, 0.50f)).Padding(FMargin(28, 18))[R]]]];
	if (First) FSlateApplication::Get().SetKeyboardFocus(First, EFocusCause::Navigation);
}
