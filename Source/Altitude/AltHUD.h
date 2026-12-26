#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AltDrone.h"
#include "AltHUD.generated.h"
class AAltDrone;

// Flight display: a few thin lines and figures, like a real ground-station overlay.
UCLASS()
class ALTITUDE_API AAltHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	void Announce(const FString& Text, float Seconds = 3, bool bDanger = false);
private:
	void Say(const FString& T, float X, float Y, float Size, const FLinearColor& C, float AlignX = 0);
	void Seg(float X0, float Y0, float X1, float Y1, const FLinearColor& C, float W = 1.5f, bool bEdge = true);
	void Bar(float X, float Y, float W, float H, float Fill, const FLinearColor& C);
	void Horizon(const AAltDrone& D);
	void Tape(float X, float Value, float Step, float PerUnit, bool bLeft, const FString& Label, const FString& Unit);
	void Static(const AAltDrone& D); void Sight(const class AAltGameMode& G);
	void Marks(const class AAltGameMode& G);
	struct FHint { FString What; TArray<FString> Caps; }; TArray<FHint> Useful(const class AAltGameMode& G, bool bAll) const; void Hints(const class AAltGameMode& G); float KeyCap(const FString& T, float X, float MidY, float Px, const FLinearColor& C); EAltCraft Was = EAltCraft::Wing; float PanelFrom = 0;
	float U = 1, W = 0, H = 0; // U: one design pixel at 1080p
	FString Note; float NoteUntil = 0; bool bNoteDanger = false;
};
