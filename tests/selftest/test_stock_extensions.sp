/**
 * Copyright 2026 davenonymous
 *
 * Self tests of the stock SourceMod extensions the runner ships unchanged:
 * Regex, GeoIP, SQLite and Client Preferences.
 */
#pragma semicolon 1
#pragma newdecls required

#include <sourcemod>
#include <regex>
#include <geoip>
#include <clientprefs>
#include <smrunner>

public void Test_RegexMatchesAndCaptures() {
	Regex regex = new Regex("^a(b+)c$");
	Assert.Equal(regex.Match("abbbc"), 2, "the match and its one capture");
	char captured[8];
	regex.GetSubString(1, captured, sizeof(captured));
	Assert.StrEqual(captured, "bbb");
	delete regex;
}

public void Test_GeoipFindsTheCountry() {
	char code[4];
	Assert.True(GeoipCode3("8.8.8.8", code), "8.8.8.8 is in the GeoLite2 database");
	Assert.StrEqual(code, "USA");
}

public void Test_SqliteStoresAndQueries() {
	char error[256];
	Database db = SQL_Connect("storage-local", true, error, sizeof(error));
	Assert.True(db != null, "SQL_Connect: %s", error);
	Assert.True(SQL_FastQuery(db, "CREATE TABLE points (value INTEGER)"), "CREATE TABLE");
	Assert.True(SQL_FastQuery(db, "INSERT INTO points VALUES (40), (2)"), "INSERT");
	DBResultSet results = SQL_Query(db, "SELECT SUM(value) FROM points");
	Assert.True(results != null && results.FetchRow(), "SELECT");
	Assert.Equal(results.FetchInt(0), 42);
	delete results;
	delete db;
}

bool AreCookiesCached(any client) {
	return AreClientCookiesCached(client);
}

// Client Preferences loads cookies on SourceMod's database thread, in real
// time.
public void Test_ClientprefsCachesAndStoresCookies() {
	Cookie cookie = new Cookie("smrunner_color", "a test cookie", CookieAccess_Public);
	int alice = Runner.ConnectClient("alice");
	Assert.True(Runner.WaitUntil(AreCookiesCached, 5.0, alice), "alice's cookies were cached");
	cookie.Set(alice, "blue");
	char value[16];
	cookie.Get(alice, value, sizeof(value));
	Assert.StrEqual(value, "blue");
}
