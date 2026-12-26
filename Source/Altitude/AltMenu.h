#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
class AAltGameMode;
enum class EAltPage : uint8 { Main, Hangar, Pause, Result };
// Title screen, hangar, pause and results in one plain Slate widget. Arrow keys, Enter, mouse and gamepad all work.
class SAltMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAltMenu) {} SLATE_END_ARGS()
	void Construct(const FArguments& A, AAltGameMode* G, EAltPage P);
	void Go(EAltPage P);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	TSharedPtr<SWidget> First; EAltPage Page = EAltPage::Main;
private:
	TSharedRef<SWidget> Item(const FString& T, TFunction<void()> Do, float Size = 20, TFunction<FString()> Live = nullptr);
	TSharedRef<SWidget> Words(const FString& T, float Size, float Alpha = 1, bool bBold = false, float Wrap = 0);
	TWeakObjectPtr<AAltGameMode> Game;
};
