/**
 * Copyright 2026 davenonymous
 *
 * A plugin that requires SDKTools, for the self tests of --provide-extension
 * (test_provided_extension.sp). sm_provided_find prints what
 * FindEntityByClassname returns, sm_provided_angles the first eye angle of
 * client 1, sm_provided_optional whether the native of its optional plugin
 * provided_optional.smx, which never loads, is available.
 */
#pragma semicolon 1
#pragma newdecls required

#include <sourcemod>
#include <sdktools>

native int ProvidedOptional_Value();

public SharedPlugin __pl_provided_optional = {
	name = "provided_optional",
	file = "provided_optional.smx",
	required = 0,
};

public void __pl_provided_optional_SetNTVOptional() {
	MarkNativeAsOptional("ProvidedOptional_Value");
}

public void OnPluginStart() {
	RegServerCmd("sm_provided_find", Command_Find);
	RegServerCmd("sm_provided_angles", Command_Angles);
	RegServerCmd("sm_provided_optional", Command_Optional);
}

Action Command_Find(int args) {
	PrintToServer("[Provided] found %d", FindEntityByClassname(-1, "tf_gamerules"));
	return Plugin_Handled;
}

Action Command_Angles(int args) {
	float angles[3];
	GetClientEyeAngles(1, angles);
	PrintToServer("[Provided] pitch %.1f", angles[0]);
	return Plugin_Handled;
}

Action Command_Optional(int args) {
	bool isAvailable = GetFeatureStatus(FeatureType_Native, "ProvidedOptional_Value") == FeatureStatus_Available;
	PrintToServer("[Provided] optional %s", isAvailable ? "available" : "unavailable");
	return Plugin_Handled;
}
