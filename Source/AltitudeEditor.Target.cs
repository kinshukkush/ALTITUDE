using UnrealBuildTool;
public class AltitudeEditorTarget : TargetRules
{
	public AltitudeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Altitude");
		ExtraModuleNames.Add("AltitudeEditor");
	}
}
