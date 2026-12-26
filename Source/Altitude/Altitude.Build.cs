using UnrealBuildTool;
public class Altitude : ModuleRules
{
	public Altitude(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false; // the Mac system headers clash with Unreal names when files are joined together
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Niagara", "Json", "MediaAssets", "Slate", "SlateCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "RHI", "ApplicationCore", "ImageCore", "AudioMixer" });
	}
}
