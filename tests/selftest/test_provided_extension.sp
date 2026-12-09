/**
 * Copyright 2026 davenonymous
 *
 * Self test of --provide-extension sdktools: provided_target.smx, which
 * requires SDKTools, loads; the natives it uses throw unless created with
 * CreateNative (GetClientEyeAngles, here) or mocked; the natives of its
 * optional plugin stay unavailable.
 */
#pragma semicolon 1
#pragma newdecls required

#include <sourcemod>
#include <smrunner>

public APLRes AskPluginLoad2(Handle myself, bool late, char[] error, int err_max) {
	CreateNative("GetClientEyeAngles", Native_GetClientEyeAngles);
	return APLRes_Success;
}

any Native_GetClientEyeAngles(Handle plugin, int params) {
	float angles[3] = {12.0, 0.0, 0.0};
	SetNativeArray(2, angles, sizeof(angles));
	return 0;
}

any Mock_FindEntityByClassname(RunnerCall call) {
	return 42;
}

public void Test_TheExtensionRuns() {
	Assert.True(GetExtensionFileStatus("sdktools.ext") == 1, "the provided SDKTools runs");
}

public void Test_ThePluginRequiringItRuns() {
	Handle plugin = FindPluginByFile("provided_target.smx");
	Assert.True(plugin != null && GetPluginStatus(plugin) == Plugin_Running, "provided_target.smx runs");
}

public void Test_AStandInThrows() {
	Runner.ExpectError("provided_target.smx: Native \"FindEntityByClassname\" is a stand-in of smrunner");
	Runner.Command("sm_provided_find");
}

public void Test_AMockReplacesTheStandIn() {
	Runner.MockNative("FindEntityByClassname", Mock_FindEntityByClassname);
	Runner.Command("sm_provided_find");
	Assert.ConsoleContains("[Provided] found 42");
}

public void Test_ACreatedNativeIsKept() {
	Runner.Command("sm_provided_angles");
	Assert.ConsoleContains("[Provided] pitch 12.0");
}

public void Test_AnOptionalPluginsNativeGetsNoStandIn() {
	Runner.Command("sm_provided_optional");
	Assert.ConsoleContains("[Provided] optional unavailable");
}
