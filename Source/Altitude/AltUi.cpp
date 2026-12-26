#include "AltUi.h"
#include "AltInput.h"
#include "Altitude.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
using AltUi::Way;

const FLinearColor AltUi::Coal(FColor(18, 21, 25)), AltUi::Paper(FColor(236, 233, 226)), AltUi::Amber(FColor(255, 181, 71)), AltUi::Blue(FColor(159, 192, 216)), AltUi::Red(FColor(255, 92, 72));

static TSharedPtr<const FCompositeFont> Face(EAltFont F)
{
	static TSharedPtr<const FCompositeFont> All[5]; static const TCHAR* N[] = { TEXT("Title"), TEXT("Menu"), TEXT("MenuBold"), TEXT("Text"), TEXT("Bold") }; TSharedPtr<const FCompositeFont>& C = All[int32(F)];
	if (!C) { const FString P = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("UI/Fonts/Saira-") + N[int32(F)] + TEXT(".ttf")); if (!FPaths::FileExists(P)) { UE_LOG(LogAlt, Error, TEXT("Font missing: %s"), *P); C = FCoreStyle::GetDefaultFont(); } else C = MakeShared<FStandaloneCompositeFont>(NAME_None, P, EFontHinting::Default, EFontLoadingPolicy::LazyLoad); }
	return C;
}
FSlateFontInfo AltUi::Font(EAltFont F, float Px, int32 Edge, float EdgeAlpha) { FSlateFontInfo I(Face(F), Px * 0.75f); if (Edge > 0) I.OutlineSettings = FFontOutlineSettings(Edge, FLinearColor(0.004f, 0.006f, 0.008f, EdgeAlpha)); return I; }
float AltUi::Wide(const FString& T, EAltFont F, float Px) { return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, Font(F, Px)).X; }
TArray<FString> AltUi::Wrap(const FString& T, EAltFont F, float Px, float Max)
{
	TArray<FString> Out, W; T.ParseIntoArray(W, TEXT(" ")); FString L; for (const FString& X : W) { const FString Try = L.IsEmpty() ? X : L + TEXT(" ") + X; if (!L.IsEmpty() && Wide(Try, F, Px) > Max) { Out.Add(L); L = X; } else L = Try; } if (!L.IsEmpty()) Out.Add(L); return Out;
}
struct FAltPicture { TStrongObjectPtr<UTexture2D> T; FSlateBrush B; };
static TMap<FString, TUniquePtr<FAltPicture>>& Pictures() { static TMap<FString, TUniquePtr<FAltPicture>> M; return M; }
const FSlateBrush* AltUi::Picture(const FString& N)
{
	if (const TUniquePtr<FAltPicture>* P = Pictures().Find(N)) return P->IsValid() ? &(*P)->B : nullptr; const FString F = FPaths::ProjectContentDir() / TEXT("UI/Pictures/") + N + TEXT(".jpg");
	UTexture2D* T = FPaths::FileExists(F) ? FImageUtils::ImportFileAsTexture2D(F) : nullptr; if (!T) { UE_LOG(LogAlt, Warning, TEXT("Picture missing: %s"), *N); Pictures().Add(N, nullptr); return nullptr; }
	TUniquePtr<FAltPicture> P = MakeUnique<FAltPicture>(); P->T.Reset(T); P->B.SetResourceObject(T); P->B.ImageSize = FVector2f(T->GetSizeX(), T->GetSizeY()); P->B.DrawAs = ESlateBrushDrawType::Image; return &Pictures().Add(N, MoveTemp(P))->B;
}
void AltUi::Forget() { Pictures().Empty(); }
FString AltUi::Cap(const FKey& K) { return K == EKeys::Left ? TEXT("\u2190") : K == EKeys::Right ? TEXT("\u2192") : K == EKeys::Up ? TEXT("\u2191") : K == EKeys::Down ? TEXT("\u2193") : AltInput::Label(K); }

FVector2f AltUi::Way(const FString& T) { if (T.Len() != 1) return FVector2f::ZeroVector; switch (T[0]) { case 0x2190: return { -1, 0 }; case 0x2192: return { 1, 0 }; case 0x2191: return { 0, -1 }; case 0x2193: return { 0, 1 }; default: return FVector2f::ZeroVector; } }

// Two copies of the same film take turns. The second is already open and waiting on its first picture, so there is no pause where the loop closes.
void FAltFilm::Want(bool bOn)
{
	if (!bOn) { Close(); return; } if (bOpen || bFailed) return; const FString F = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/title.mp4")); if (!FPaths::FileExists(F)) { UE_LOG(LogAlt, Warning, TEXT("No title film, showing the still picture")); bFailed = true; return; }
	for (int32 I = 0; I < 2; ++I)
	{
		UMediaPlayer* P = NewObject<UMediaPlayer>(); P->PlayOnOpen = I == 0; P->SetLooping(false); UMediaTexture* T = NewObject<UMediaTexture>(); T->AutoClear = true; T->ClearColor = AltUi::Coal; T->SetMediaPlayer(P); T->UpdateResource(); Reel[I].Reset(P); Sheet[I].Reset(T); Brush[I].SetResourceObject(T); Brush[I].ImageSize = FVector2f(2560, 1440); Brush[I].DrawAs = ESlateBrushDrawType::Image;
		if (!P->OpenFile(F)) { UE_LOG(LogAlt, Warning, TEXT("The title film would not open")); Close(); bFailed = true; return; }
	}
	bOpen = true; Now = 0; Since = FPlatformTime::Seconds(); Turns = 0;
}
double FAltFilm::At() const { return bOpen && Reel[Now] ? Reel[Now]->GetTime().GetTotalSeconds() : 0; }
void FAltFilm::Tick()
{
	if (!bOpen) return; UMediaPlayer *P = Reel[Now].Get(), *Q = Reel[1 - Now].Get(); const double T = P->GetTime().GetTotalSeconds(), L = P->GetDuration().GetTotalSeconds();
	if (!bRolling && P->IsPlaying() && T > 0.06) { bRolling = true; UE_LOG(LogAlt, Display, TEXT("Title film is playing after %.2f s, %.1f s long"), FPlatformTime::Seconds() - Since, L); }
	if (!bRolling) { if (FPlatformTime::Seconds() - Since > 6) { UE_LOG(LogAlt, Warning, TEXT("The title film did not start, showing the still picture")); Close(); bFailed = true; } return; }
	if (L > 1 && !bNext && (T >= L - 0.115 || !P->IsPlaying())) { Q->Play(); bNext = true; } // it needs a moment before its picture moves
	if (L > 1 && bNext && (T >= L - 0.045 || !P->IsPlaying())) { Now = 1 - Now; ++Turns; bNext = false; P->Rewind(); P->Pause(); }
}
const FSlateBrush* FAltFilm::Frame() { return bRolling ? &Brush[Now] : nullptr; }
void FAltFilm::Close() { for (int32 I = 0; I < 2; ++I) { if (Reel[I]) Reel[I]->Close(); Reel[I].Reset(); Sheet[I].Reset(); Brush[I] = FSlateBrush(); } bOpen = bRolling = bNext = false; }

static FPaintGeometry Place(const FGeometry& G, float X, float Y, float W, float H) { return G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))); }
static FLinearColor Weak(const FLinearColor& C, float A) { return FLinearColor(C.R, C.G, C.B, C.A * A); }
void FAltPen::Box(float X, float Y, float W, float H, const FLinearColor& C, float R, const FLinearColor& Edge, float Line_)
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush"); X += Dx; if (R <= 0 && Line_ <= 0) { FSlateDrawElement::MakeBox(Out, L, Place(G, X, Y, W, H), White, ESlateDrawEffect::None, Weak(C, A)); return; }
	FSlateBrush B; B.DrawAs = ESlateBrushDrawType::RoundedBox; B.TintColor = FLinearColor::White; B.OutlineSettings = FSlateBrushOutlineSettings(FVector4(R, R, R, R), FSlateColor(Weak(Edge, A)), Line_); B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius; FSlateDrawElement::MakeBox(Out, L, Place(G, X, Y, W, H), &B, ESlateDrawEffect::None, Weak(C, A));
}
void FAltPen::Pic(float X, float Y, float W, float H, const FSlateBrush* P, const FLinearColor& Tint, float Close, const FVector2f& Mid)
{
	if (!P) { Box(X, Y, W, H, FLinearColor(0.02f, 0.025f, 0.03f, 1)); return; } FSlateBrush B = *P; const float Have = B.ImageSize.X / FMath::Max(1.f, B.ImageSize.Y), Need = W / H; FVector2f S(Have > Need ? Need / Have : 1, Have > Need ? 1 : Have / Need); S *= 1 - Close; const FVector2f C(FMath::Clamp(Mid.X, S.X / 2, 1 - S.X / 2), FMath::Clamp(Mid.Y, S.Y / 2, 1 - S.Y / 2)); B.SetUVRegion(FBox2f(C - S / 2, C + S / 2));
	FSlateDrawElement::MakeBox(Out, L, Place(G, X + Dx, Y, W, H), &B, ESlateDrawEffect::None, Weak(Tint, A));
}
void FAltPen::Fade(float X, float Y, float W, float H, const FLinearColor& C, const TArray<FVector2f>& Stops, bool bDown)
{
	TArray<FSlateGradientStop> S; for (const FVector2f& P : Stops) S.Add(FSlateGradientStop(bDown ? FVector2f(0, P.X * H) : FVector2f(P.X * W, 0), Weak(C, P.Y * A))); FSlateDrawElement::MakeGradient(Out, L, Place(G, X, Y, W, H), S, bDown ? Orient_Horizontal : Orient_Vertical, ESlateDrawEffect::None);
}
void FAltPen::Corner(float X, float Y, float W, float H, const FLinearColor& C, const TArray<FVector2f>& Across, const TArray<FVector2f>& Down)
{
	const FSlateRenderTransform& T = G.GetAccumulatedRenderTransform(); const int32 Nx = Across.Num(), Ny = Down.Num(); TArray<FSlateVertex> V; TArray<SlateIndex> I;
	for (const FVector2f& D : Down) for (const FVector2f& S : Across) V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(T, FVector2f(X + Dx + S.X * W, Y + D.X * H), FVector2f(0.5f), Weak(C, S.Y * D.Y * A).ToFColor(true)));
	for (int32 R = 0; R + 1 < Ny; ++R) for (int32 K = 0; K + 1 < Nx; ++K) { const SlateIndex Q = R * Nx + K; I.Append({ Q, SlateIndex(Q + 1), SlateIndex(Q + Nx), SlateIndex(Q + 1), SlateIndex(Q + Nx + 1), SlateIndex(Q + Nx) }); }
	FSlateDrawElement::MakeCustomVerts(Out, L, FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush")), V, I, nullptr, 0, 0);
}
void FAltPen::Line(float X0, float Y0, float X1, float Y1, const FLinearColor& C, float W) { FSlateDrawElement::MakeLines(Out, L, Place(G, Dx, 0, 1, 1), TArray<FVector2f>{ FVector2f(X0, Y0), FVector2f(X1, Y1) }, ESlateDrawEffect::None, Weak(C, A), true, W); }
void FAltPen::Tri(const FVector2f& P, const FVector2f& Q, const FVector2f& R, const FLinearColor& C)
{
	const FSlateRenderTransform& T = G.GetAccumulatedRenderTransform(); const FColor K = Weak(C, A).ToFColor(true); TArray<FSlateVertex> V; for (const FVector2f& X : { P, Q, R }) V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(T, X + FVector2f(Dx, 0), FVector2f(0.5f), K)); const FSlateResourceHandle H = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush")); FSlateDrawElement::MakeCustomVerts(Out, L, H, V, { 0, 1, 2 }, nullptr, 0, 0);
}
float FAltPen::Say(const FString& T, float X, float Y, EAltFont F, float Px, const FLinearColor& C, float Side)
{
	if (T.IsEmpty()) return 0; const float W = AltUi::Wide(T, F, Px), H = Px * 1.574f; X -= W * Side; if (Seen) Seen->Add(FBox2f(FVector2f(X, Y - Px * 0.42f), FVector2f(X + W, Y + Px * 0.42f))); FSlateDrawElement::MakeText(Out, L, Place(G, X + Dx, Y - H / 2, W, H), T, AltUi::Font(F, Px), ESlateDrawEffect::None, Weak(C, A)); return W;
}
float FAltPen::Tell(const FString& T, float X, float Y, float Max, EAltFont F, float Px, const FLinearColor& C, float Step) { const TArray<FString> R = AltUi::Wrap(T, F, Px, Max); for (int32 I = 0; I < R.Num(); ++I) Say(R[I], X, Y + I * Px * Step, F, Px, C); return R.Num() * Px * Step; }
// The font's own arrows are thin and small, so these are drawn.
void FAltPen::Arrow(const FString& T, float X, float Y, float Px, const FLinearColor& C) { const FVector2f D = Way(T) * Px * 0.42f, S(-D.Y, D.X), M(X, Y); Line((M - D).X, (M - D).Y, (M + D * 0.5f).X, (M + D * 0.5f).Y, C, FMath::Max(1.6f, Px * 0.11f)); Tri(M + D * 1.12f, M + S * 0.72f + D * 0.12f, M - S * 0.72f + D * 0.12f, C); }
float FAltPen::KeyCap(const FString& T, float X, float Y, float Px, const FLinearColor& C, float Least, bool bRight)
{
	const float H = Px * 1.86f, W = FMath::Max3(H, Least, AltUi::Wide(T, EAltFont::Text, Px) + Px * 1.05f); if (bRight) X -= W; Box(X, Y - H / 2, W, H, AltUi::Coal.CopyWithNewOpacity(0.6f), Px * 0.32f, C.CopyWithNewOpacity(C.A * 0.5f), 1.2f); ++L; if (!Way(T).IsZero()) Arrow(T, X + W / 2, Y, Px, C); else Say(T, X + W / 2, Y, EAltFont::Text, Px, C, 0.5f); --L; return W;
}
