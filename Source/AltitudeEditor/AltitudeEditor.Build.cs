using UnrealBuildTool;
// Editor-only helpers for Tools/Unreal scripts. Not part of the shipped game.
public class AltitudeEditor : ModuleRules
{
	public AltitudeEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd", "Niagara", "NiagaraCore", "NiagaraEditor" });
	}
}
