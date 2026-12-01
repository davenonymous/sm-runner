/**
 * Copyright 2026 davenonymous
 *
 * Self test of --without-extension regex: the plugin, which uses Regex
 * optionally, finds no Regex extension.
 */
#pragma semicolon 1
#pragma newdecls required

#include <sourcemod>
#undef REQUIRE_EXTENSIONS
#include <regex>
#include <smrunner>

public void Test_RegexIsLeftOut() {
	Assert.True(GetExtensionFileStatus("regex.ext") != 1, "the Regex extension is not running");
}
