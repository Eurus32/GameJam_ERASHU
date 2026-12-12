using UnrealBuildTool;
using System.IO;
public class ErashuUIIntegration : ModuleRules {
 public ErashuUIIntegration(ReadOnlyTargetRules Target):base(Target){
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory,"../ErashuJam")));
  PublicIncludePaths.Add(ModuleDirectory);
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","ErashuJam","ErashuUIUX","CommonUI","CommonInput","UMG","InputCore","EnhancedInput"});
  PrivateDependencyModuleNames.AddRange(new string[]{"Slate","SlateCore"});
 }
}
