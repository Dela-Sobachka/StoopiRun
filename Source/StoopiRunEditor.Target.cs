using UnrealBuildTool;
public class StoopiRunEditorTarget : TargetRules {
 public StoopiRunEditorTarget(TargetInfo Target):base(Target){
  Type=TargetType.Editor;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("StoopiRun");
 }
}
