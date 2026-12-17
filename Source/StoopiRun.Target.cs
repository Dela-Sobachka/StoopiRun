using UnrealBuildTool;
public class StoopiRunTarget : TargetRules {
 public StoopiRunTarget(TargetInfo Target):base(Target){
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("StoopiRun");
 }
}
