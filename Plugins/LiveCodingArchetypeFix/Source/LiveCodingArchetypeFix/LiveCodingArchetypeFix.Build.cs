using UnrealBuildTool;

public class LiveCodingArchetypeFix : ModuleRules
{
    public LiveCodingArchetypeFix(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd" });
    }
}
