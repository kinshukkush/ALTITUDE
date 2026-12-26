#pragma once
#include "CoreMinimal.h"
#include "AltInput.h"
#include "AltMission.h"
#include "AltUi.h"
#include "Widgets/SLeafWidget.h"
class AAltGameMode;
enum class EAltPage : uint8 { Main, Missions, Brief, Drones, Settings, Controls, Pause, Result, Count };

// Every screen outside the flight itself. It draws and listens by itself instead of using Unreal's focus system: the game mode hands it each key first,
// so a click beside a button can never leave the keyboard with nobody. Mouse, keys and gamepad all move the same highlight.
class SAltMenu : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SAltMenu) {} SLATE_END_ARGS()
	void Construct(const FArguments& A, AAltGameMode* G, EAltPage P);
	void Go(EAltPage P);                         // one page further in
	bool Back();                                 // one page back; false if this was the first
	bool Press(const FKey& K, bool bRepeat);     // true if the menu used the key
	bool Waiting() const { return Ask != EAltAct::Count; } // the Controls page is listening for a new key
	void Aim(const FString& Id) { At = Id; }     // for tests
	EAltPage Page = EAltPage::Main; EAltMission Chosen = EAltMission::FreeFlight; FString At;
	struct FItem { FString Id, Say, Error; FBox2f R, Bar; TFunction<void()> Do; TFunction<void(int32)> Step; TFunction<void(float)> Slide; bool bDisabled = false; bool bCustomDeny = false; }; TArray<FItem> Items; TArray<FBox2f> Seen; FVector2f Size = FVector2f::ZeroVector;
	virtual bool SupportsKeyboardFocus() const override { return true; } virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920, 1080); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override; virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override; virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override; virtual FCursorReply OnCursorQuery(const FGeometry& G, const FPointerEvent& E) const override;
private:
	struct FLine { FString Id, Name, Say; TFunction<void()> Do; };
	void Draw(FAltPen& P); void Backdrop(FAltPen& P); void Foot(FAltPen& P); void Head(FAltPen& P, const FString& T, const FString& Under);
	void PageMain(FAltPen& P); void PageMissions(FAltPen& P); void PageBrief(FAltPen& P); void PageDrones(FAltPen& P); void PageSettings(FAltPen& P); void PageControls(FAltPen& P); void PagePause(FAltPen& P); void PageResult(FAltPen& P);
	void List(FAltPen& P, float Y, const TArray<FLine>& L); float Item(const FString& Id, float X, float Y, float W_, float H_, const FString& Say, TFunction<void()> Do, TFunction<void(int32)> Step = nullptr, TFunction<void(float)> Slide = nullptr, const FBox2f& Bar = FBox2f(ForceInit), bool bDisabled = false, const FString& Error = FString(), bool bCustomDeny = false); // returns how much it is lit, 0 to 1
	void Choice(FAltPen& P, const FString& Id, const FString& Name, const FString& Value, float X, float Y, float Wd, const FString& Say, TFunction<void(int32)> Step); void Slider(FAltPen& P, const FString& Id, const FString& Name, float V, const FString& Value, float X, float Y, float Wd, const FString& Say, TFunction<void(float)> Set, float Jump = 0.05f);
	void Lit(const FString& Id, bool bSound = true); void Move(int32 X, int32 Y); void Use(const FString& Id); void Sound(const TCHAR* N, float V = 1); void Note(const FString& T, bool bErr = false) { Told = T; ToldAt = FPlatformTime::Seconds(); bToldErr = bErr; } void Deny(const FString& Id, const FString& Msg); float DeniedGlow(const FString& Id) const; const FItem* Find(const FString& Id) const { return Items.FindByPredicate([&](const FItem& I) { return I.Id == Id; }); }
	TWeakObjectPtr<AAltGameMode> Game; TArray<EAltPage> Trail; TMap<EAltPage, FString> Left; TMap<FString, float> Glow; float W = 1920, H = 1080, U = 1, Shade = 0, Needle = -1, RowH = 78, Dt = 0, FilmIn = 0; double Opened = 0, Last = 0, ToldAt = -100, DeniedAt = -100; bool bInward = true, bToldErr = false; EAltAct Ask = EAltAct::Count; bool bAskPad = false; double AskAt = 0; FString Told, Drag, DeniedId; FString First;
};
