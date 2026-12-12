using UnrealBuildTool;
public class ErashuUIUX : ModuleRules {
 public ErashuUIUX(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","UMG","CommonUI","CommonInput","EnhancedInput"});
  PrivateDependencyModuleNames.AddRange(new string[]{"Slate","SlateCore","RenderCore","RHI","ApplicationCore"});
 }
}
