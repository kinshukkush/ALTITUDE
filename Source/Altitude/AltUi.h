#pragma once
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "InputCoreTypes.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
class FSlateWindowElementList; struct FGeometry;

// The look of every screen and of the flight display: one font family, five colours, thin lines and soft panels.
enum class EAltFont : uint8 { Title, Menu, MenuBold, Text, Bold };
namespace AltUi
{
	extern const FLinearColor Coal, Paper, Amber, Blue, Red;
	FSlateFontInfo Font(EAltFont F, float Px, int32 Edge = 0, float EdgeAlpha = 0.85f); // Px is the size in pixels, like in a web page
	float Wide(const FString& T, EAltFont F, float Px);
	TArray<FString> Wrap(const FString& T, EAltFont F, float Px, float Max);
	const FSlateBrush* Picture(const FString& Name);  // Content/UI/Pictures/<Name>.jpg, or null
	FString Cap(const FKey& K);                       // what stands on the key: arrows become arrows
	FVector2f Way(const FString& T);                  // which way an arrow points, or zero if it is not one
	void Forget();                                    // lets go of pictures and video when the game ends
}

// The moving background: a film of real flights, with a still picture when it cannot play or the player wants no motion.
class FAltFilm
{
public:
	void Want(bool bOn); void Tick(); void Close(); const FSlateBrush* Frame(); // null until the first picture is there
	bool Moving() const { return bRolling; } double At() const; int32 Turns = 0;  // times it has started again
private:
	TStrongObjectPtr<UMediaPlayer> Reel[2]; TStrongObjectPtr<UMediaTexture> Sheet[2]; FSlateBrush Brush[2]; int32 Now = 0; bool bOpen = false, bRolling = false, bFailed = false, bNext = false; double Since = 0;
};

// Draws in units of a 1920 x 1080 screen, whatever the real one is. Y is always the middle of a line of text or the top of a box.
struct FAltPen
{
	FSlateWindowElementList& Out; const FGeometry& G; int32 L = 0; float A = 1, Dx = 0; TArray<FBox2f>* Seen = nullptr; // Seen: where words were drawn, for the layout test
	void Box(float X, float Y, float W, float H, const FLinearColor& C, float Round = 0, const FLinearColor& Edge = FLinearColor::Transparent, float Line = 0);
	void Pic(float X, float Y, float W, float H, const FSlateBrush* B, const FLinearColor& Tint = FLinearColor::White, float Close = 0, const FVector2f& Mid = FVector2f(0.5f, 0.5f)); // fills the box and crops what does not fit
	void Fade(float X, float Y, float W, float H, const FLinearColor& C, const TArray<FVector2f>& Stops, bool bDown = false); // Stops: place 0..1 and strength
	void Corner(float X, float Y, float W, float H, const FLinearColor& C, const TArray<FVector2f>& Across, const TArray<FVector2f>& Down); // both at once, multiplied
	void Line(float X0, float Y0, float X1, float Y1, const FLinearColor& C, float W = 2);
	void Tri(const FVector2f& P, const FVector2f& Q, const FVector2f& R, const FLinearColor& C);
	float Say(const FString& T, float X, float Y, EAltFont F, float Px, const FLinearColor& C, float Side = 0); // Side 0 left, 0.5 middle, 1 right; returns the width
	float Tell(const FString& T, float X, float Y, float Max, EAltFont F, float Px, const FLinearColor& C, float Step = 1.38f); // several lines; returns the height
	void Arrow(const FString& T, float X, float Y, float Px, const FLinearColor& C); float KeyCap(const FString& T, float X, float Y, float Px, const FLinearColor& C, float Least = 0, bool bRight = false); // returns the width
};
