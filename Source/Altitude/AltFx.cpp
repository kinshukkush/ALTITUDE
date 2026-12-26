#include "AltFx.h"
#include "Altitude.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraRendererProperties.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "UObject/StrongObjectPtr.h"
static UNiagaraSystem* Find(const TCHAR* N)
{
	static const FString Off = [] { FString V; FParse::Value(FCommandLine::Get(), TEXT("AltNoFx="), V, false); return V; }(); if (!Off.IsEmpty() && Off.Contains(N)) return nullptr; // for finding out which effect draws what
	static TSet<FString> Told; static TMap<FString, TStrongObjectPtr<UNiagaraSystem>> Held; if (const auto* H = Held.Find(N)) return H->Get(); UNiagaraSystem* S = LoadObject<UNiagaraSystem>(nullptr, *FString::Printf(TEXT("/Game/FX/%s.%s"), N, N), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!S && !Told.Contains(N)) { Told.Add(N); UE_LOG(LogAlt, Warning, TEXT("Effect %s is missing"), N); }
	if (S && FParse::Param(FCommandLine::Get(), TEXT("AltListFx"))) for (const FNiagaraEmitterHandle& H : S->GetEmitterHandles()) if (const FVersionedNiagaraEmitterData* D = H.GetEmitterData()) for (const UNiagaraRendererProperties* R : D->GetRenderers()) { TArray<UMaterialInterface*> M; R->GetUsedMaterials(nullptr, M); UE_LOG(LogAlt, Display, TEXT("ALTFX %s.%s %s on=%d %s"), N, *H.GetName().ToString(), *R->GetClass()->GetName(), R->GetIsEnabled(), M.Num() && M[0] ? *M[0]->GetPathName() : TEXT("none")); }
	if (S) Held.Add(N, TStrongObjectPtr<UNiagaraSystem>(S)); return S;
}
void AltFx::Preload() { for (const TCHAR* N : { TEXT("NS_Impact"), TEXT("NS_Sparks"), TEXT("NS_Trail"), TEXT("NS_Snow"), TEXT("NS_Beacon"), TEXT("NS_Smoke"), TEXT("NS_Fire"), TEXT("NS_Blast"), TEXT("NS_Hit"), TEXT("NS_Muzzle"), TEXT("NS_RocketTrail"), TEXT("NS_Case") }) Find(N); }
static UNiagaraComponent* Size(UNiagaraComponent* C, double M)
{
	static const FString Off = [] { FString V; FParse::Value(FCommandLine::Get(), TEXT("AltNoEmit="), V, false); return V; }(); if (C && !Off.IsEmpty() && C->GetAsset()) for (const FNiagaraEmitterHandle& H : C->GetAsset()->GetEmitterHandles()) if (Off.Contains(H.GetName().ToString())) C->SetEmitterEnable(H.GetName(), false);
	if (C) C->SetVariableFloat(TEXT("User.Size"), M * 100); return C;
}
UNiagaraComponent* AltFx::Burst(UWorld* W, const TCHAR* N, const FVector& At, const FVector& Up, double M)
{
	UNiagaraSystem* S = Find(N); UNiagaraComponent* C = S ? Size(UNiagaraFunctionLibrary::SpawnSystemAtLocation(W, S, At * 100, FRotationMatrix::MakeFromZ(Up).Rotator()), M) : nullptr; if (!C) return nullptr;
	// the engine's emitters start over by themselves: a single event is told to stop once its particles are out, and then clears itself away
	static const TSet<FString> Lasting = { TEXT("NS_Fire"), TEXT("NS_Beacon"), TEXT("NS_Smoke"), TEXT("NS_Snow"), TEXT("NS_Trail") }; if (!Lasting.Contains(N)) { FTimerHandle H; TWeakObjectPtr<UNiagaraComponent> K(C); W->GetTimerManager().SetTimer(H, [K] { if (K.IsValid()) K->Deactivate(); }, 0.25f, false); }
	return C;
}
UNiagaraComponent* AltFx::Attach(const TCHAR* N, USceneComponent* To, double M) { UNiagaraSystem* S = Find(N); return S ? Size(UNiagaraFunctionLibrary::SpawnSystemAttached(S, To, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTargetIncludingScale, true), M) : nullptr; }
