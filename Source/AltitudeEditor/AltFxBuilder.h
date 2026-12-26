#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AltFxBuilder.generated.h"
class UNiagaraSystem; class UMaterialInterface; class UStaticMesh;

// Lets Tools/Unreal/fx.py build Niagara effects through the engine's own editing interface.
UCLASS()
class UAltFxBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Altitude") static UNiagaraSystem* NewSystem(const FString& Name, const FString& Folder);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static int32 Strip(UNiagaraSystem* S);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void AddUserFloat(UNiagaraSystem* S, const FString& Name, float Value);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static FString AddEmitter(UNiagaraSystem* S, const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static FString AddModule(UNiagaraSystem* S, const FString& Emitter, const FString& Script, const FString& Asset);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void RemoveModule(UNiagaraSystem* S, const FString& Emitter, const FString& Script, const FString& Module);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void SetExpr(UNiagaraSystem* S, const FString& Emitter, const FString& Script, const FString& Module, const FString& Input, const FString& Hlsl);
	// each line: name|float, vec2, vec3, pos, color or int|HLSL
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void AddSet(UNiagaraSystem* S, const FString& Emitter, const FString& Script, const TArray<FString>& Lines);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void Sprite(UNiagaraSystem* S, const FString& Emitter, UMaterialInterface* M, int32 SubX, int32 SubY, bool bAlongVelocity);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void Emitter(UNiagaraSystem* S, const FString& Emitter, bool bLocalSpace, bool bGpu, float BoundsM);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static FString Describe(UNiagaraSystem* S, const FString& Emitter);
	UFUNCTION(BlueprintCallable, Category = "Altitude") static FString Finish(UNiagaraSystem* S);
	// an imported picture then remembers only the name of the file it came from, not where it was on this computer
	UFUNCTION(BlueprintCallable, Category = "Altitude") static void ForgetSource(class UTexture* T, const FString& FileName);
};
