// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class AshFarmEditorTarget : TargetRules
{
	public AshFarmEditorTarget(TargetInfo Target) : base(Target)
	{
		// UE's text pipe reader expects UTF-8. Keep Live Coding diagnostics in UTF-8.
		if (System.OperatingSystem.IsWindows() && System.Array.Exists(System.Environment.GetCommandLineArgs(),
			Arg => Arg.Equals("-LiveCoding", System.StringComparison.OrdinalIgnoreCase)))
		{
			System.Console.OutputEncoding = new System.Text.UTF8Encoding(false);
		}

		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("AshFarm");
	}
}
