#include "AltFxBuilder.h"
#include "Modules/ModuleManager.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraExternalSystemEditorUtilities.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraScript.h"
#include "NiagaraSystem.h"
#include "FileHelpers.h"
#include "EditorFramework/AssetImportData.h"
#include "Engine/Texture.h"
IMPLEMENT_MODULE(FDefaultModuleImpl, AltitudeEditor);
DEFINE_LOG_CATEGORY_STATIC(LogAltFx, Log, All);
using Ref = FNiagaraExt_StackItemReference; using Util = UNiagaraExternalEditUtilities;

static void Told(const FNiagaraExternalEditContext& C, const FString& Where) { for (const FText& E : C.Errors) UE_LOG(LogAltFx, Error, TEXT("ALTPY %s: %s"), *Where, *E.ToString()); }
static FNiagaraTypeDefinition TypeOf(const FString& T)
{
	return T == TEXT("vec2") ? FNiagaraTypeDefinition::GetVec2Def() : T == TEXT("vec3") ? FNiagaraTypeDefinition::GetVec3Def() : T == TEXT("pos") ? FNiagaraTypeDefinition::GetPositionDef() : T == TEXT("color") ? FNiagaraTypeDefinition::GetColorDef() : T == TEXT("int") ? FNiagaraTypeDefinition::GetIntDef() : FNiagaraTypeDefinition::GetFloatDef();
}
static FNiagaraVariant Zero(const FNiagaraTypeDefinition& T) { TArray<uint8> B; B.SetNumZeroed(T.GetSize()); FNiagaraVariant V; V.SetBytes(B.GetData(), B.Num()); return V; }

void UAltFxBuilder::ForgetSource(UTexture* T, const FString& FileName) { if (!T) return; T->Modify(); T->AssetImportData = NewObject<UAssetImportData>(T); FAssetImportInfo Info; Info.Insert(FAssetImportInfo::FSourceFile(FileName)); T->AssetImportData->SourceData = MoveTemp(Info); }
UNiagaraSystem* UAltFxBuilder::NewSystem(const FString& Name, const FString& Folder)
{
	UNiagaraSystem* T = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Niagara/DefaultAssets/DefaultSystem.DefaultSystem")); FNiagaraExternalEditContext C(T);
	UNiagaraSystem* S = Util::CreateNiagaraSystem(Name, Folder, T, C); Told(C, Name); Strip(S); return S;
}
// Unreal's empty effect comes with a sample emitter that sprays plain grey dots. It must never stay in ours.
int32 UAltFxBuilder::Strip(UNiagaraSystem* S)
{
	if (!S) return 0; TSet<FGuid> Out; for (const FNiagaraEmitterHandle& H : S->GetEmitterHandles()) if (H.GetName() == FName("Fountain")) Out.Add(H.GetId());
	if (Out.Num()) { S->Modify(); S->RemoveEmitterHandlesById(Out); } return Out.Num();
}
void UAltFxBuilder::AddUserFloat(UNiagaraSystem* S, const FString& Name, float V)
{
	FNiagaraExternalEditContext C(S); FNiagaraExt_UserVariable U; U.Name = *Name; U.Type = FNiagaraTypeDefinition::GetFloatDef(); FNiagaraVariant X; X.SetBytes(reinterpret_cast<const uint8*>(&V), sizeof(float)); U.DefaultValue.Set(U.Type, X); Util::AddUserVariable(S, U, C); Told(C, Name);
}
FString UAltFxBuilder::AddEmitter(UNiagaraSystem* S, const FString& Name)
{
	FNiagaraExternalEditContext C(S); FNiagaraExt_EmitterTopology T; UNiagaraEmitter* E = LoadObject<UNiagaraEmitter>(nullptr, TEXT("/Niagara/DefaultAssets/Templates/Emitters/Minimal.Minimal"));
	Util::AddEmitter(E, *Name, T, C); Told(C, Name); return T.EmitterName.ToString();
}
FString UAltFxBuilder::AddModule(UNiagaraSystem* S, const FString& Em, const FString& Script, const FString& Asset)
{
	UNiagaraScript* A = LoadObject<UNiagaraScript>(nullptr, *Asset); if (!A) { UE_LOG(LogAltFx, Error, TEXT("ALTPY no module %s"), *Asset); return FString(); }
	const Ref R(S, *Em, *Script); FNiagaraExternalEditContext C(R); FNiagaraExt_ModuleTopology T; Util::AddModule(R, A, T, C); Told(C, Asset); return T.ModuleName.ToString();
}
void UAltFxBuilder::RemoveModule(UNiagaraSystem* S, const FString& Em, const FString& Script, const FString& Module) { const Ref R(S, *Em, *Script, *Module); FNiagaraExternalEditContext C(R); Util::RemoveModule(R, C); Told(C, Module); }

void UAltFxBuilder::SetExpr(UNiagaraSystem* S, const FString& Em, const FString& Script, const FString& Module, const FString& Input, const FString& Hlsl)
{
	Ref R(S, *Em, *Script, *Module); R.InputNameStack.Add(*Input); FNiagaraExternalEditContext C(R); FNiagaraExt_StackInputValue V; V.InitializeAs<FNiagaraExt_StackInputData_HlslExpression>(); V.GetMutable<FNiagaraExt_StackInputData_HlslExpression>().HlslExpression = Hlsl;
	Util::SetStackInputData(R, V, C); Told(C, Module + TEXT(".") + Input);
}
void UAltFxBuilder::AddSet(UNiagaraSystem* S, const FString& Em, const FString& Script, const TArray<FString>& Lines)
{
	const Ref R(S, *Em, *Script); FNiagaraExternalEditContext C(R); TArray<FNiagaraExt_SetParameterEntry> All; TArray<TPair<FString, FString>> Code;
	for (const FString& L : Lines) { TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false); if (P.Num() < 3) continue; FNiagaraExt_SetParameterEntry& E = All.AddDefaulted_GetRef(); E.Variable.Name = *P[0]; E.Variable.Type = TypeOf(P[1]); E.DefaultValue.Set(E.Variable.Type, Zero(E.Variable.Type)); Code.Emplace(P[0], P[2]); }
	FNiagaraExt_ModuleTopology T; Util::AddSetParametersModule(R, All, T, C); Told(C, Em + TEXT(" set"));
	for (int32 I = 0; I < Code.Num() && I < T.Inputs.Num() + Code.Num(); ++I) { FString Name = Code[I].Key; for (const auto& In : T.Inputs) if (In.Name.ToString().EndsWith(Name) || Name.EndsWith(In.Name.ToString())) { Name = In.Name.ToString(); break; } SetExpr(S, Em, Script, T.ModuleName.ToString(), Name, Code[I].Value); }
}
static FVersionedNiagaraEmitterData* DataOf(UNiagaraSystem* S, const FString& Em) { for (FNiagaraEmitterHandle& H : S->GetEmitterHandles()) if (H.GetName() == FName(*Em)) return H.GetEmitterData(); return nullptr; }
void UAltFxBuilder::Sprite(UNiagaraSystem* S, const FString& Em, UMaterialInterface* M, int32 X, int32 Y, bool bVel)
{
	FVersionedNiagaraEmitterData* D = DataOf(S, Em); UNiagaraSpriteRendererProperties* P = nullptr; if (!D) return;
	for (UNiagaraRendererProperties* R : D->GetRenderers()) if ((P = Cast<UNiagaraSpriteRendererProperties>(R))) break;
	if (!P) { UE_LOG(LogAltFx, Error, TEXT("ALTPY %s has no sprite renderer"), *Em); return; }
	P->Modify(); P->Material = M; P->SubImageSize = FVector2D(X, Y); P->bSubImageBlend = X > 1; P->SortMode = bVel ? ENiagaraSortMode::None : ENiagaraSortMode::ViewDistance; if (bVel) P->Alignment = ENiagaraSpriteAlignment::VelocityAligned; P->PostEditChange();
}
void UAltFxBuilder::Emitter(UNiagaraSystem* S, const FString& Em, bool bLocal, bool bGpu, float B)
{
	FVersionedNiagaraEmitterData* D = DataOf(S, Em); if (!D) return;
	D->bLocalSpace = bLocal; D->SimTarget = bGpu ? ENiagaraSimTarget::GPUComputeSim : ENiagaraSimTarget::CPUSim; D->CalculateBoundsMode = ENiagaraEmitterCalculateBoundMode::Fixed; D->FixedBounds = FBox(FVector(-B * 100), FVector(B * 100));
}
FString UAltFxBuilder::Describe(UNiagaraSystem* S, const FString& Em)
{
	const Ref R(S, *Em); FNiagaraExternalEditContext C(R); FNiagaraExt_EmitterTopology T; Util::GetEmitterTopology(R, T, C); FString O;
	for (const FNiagaraExt_ScriptStackTopology* K : { &T.EmitterSpawnScript, &T.EmitterUpdateScript, &T.ParticleSpawnScript, &T.ParticleUpdateScript }) { O += TEXT("\n[") + K->ScriptName.ToString() + TEXT("] "); for (const auto& M : K->Modules) { O += M.ModuleName.ToString() + TEXT("("); for (const auto& I : M.Inputs) O += I.Name.ToString() + TEXT(","); O += TEXT(") "); } }
	return O;
}
FString UAltFxBuilder::Finish(UNiagaraSystem* S)
{
	S->Modify(); S->RequestCompile(true); S->WaitForCompilationComplete(true, false); FNiagaraExternalEditContext C(S); FNiagaraExt_SystemCompileState St; Util::GetSystemCompileState(S, St, C); FString O = St.bHasErrors ? TEXT("ERRORS") : TEXT("ok");
	for (const auto& X : St.Scripts) for (const auto& E : X.CompileEvents) if (E.Severity == ENiagaraExt_CompileEventSeverity::Error) O += TEXT("\n  ") + X.EmitterName.ToString() + TEXT("/") + X.ScriptName.ToString() + TEXT(": ") + E.Message.Left(300);
	S->MarkPackageDirty(); return O;
}
