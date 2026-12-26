#pragma once
#include "CoreMinimal.h"
class UNiagaraComponent; class USceneComponent;
// Niagara effects by name from /Game/FX. Size is a radius in metres, passed to the effect as User.Size in cm.
namespace AltFx
{
	void Preload();
	UNiagaraComponent* Burst(UWorld* W, const TCHAR* Name, const FVector& AtM, const FVector& Up, double SizeM);
	UNiagaraComponent* Attach(const TCHAR* Name, USceneComponent* To, double SizeM);
}
