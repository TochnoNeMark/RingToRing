using UnrealBuildTool;

public class UnrealFinal : ModuleRules
{
	public UnrealFinal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new[] { "EnhancedInput", "InputCore", "UMG", "Slate", "SlateCore" });
		RuntimeDependencies.Add("$(ProjectDir)/MusicCredits.txt", StagedFileType.NonUFS);
	}
}
