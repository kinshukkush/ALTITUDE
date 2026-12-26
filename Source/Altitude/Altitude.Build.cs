using UnrealBuildTool;
public class Altitude : ModuleRules
{
	public Altitude(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Niagara", "Json" });
		PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "RHI", "ApplicationCore" });
	}
}
