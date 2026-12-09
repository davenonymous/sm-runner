// Copyright 2026 davenonymous
//
// The extensions smrunner stands in for (--provide-extension NAME), for
// plugins that require an extension smrunner cannot load, such as SDKTools.
// Each is an extension without a library, loaded into SourceMod's extension
// system (IExtensionManager::LoadExternal) as <NAME>.ext before any plugin
// loads, so that SourceMod finds it running when a plugin requires it.
//
// It has no natives of its own. A plugin that requires one of them gets, for
// every native it uses that is not bound and that nobody provides, a
// stand-in native under that extension, which throws when it is called;
// natives of its optional extensions and plugins get none. A
// native that a plugin created with CreateNative before takes its place, and
// a mock replaces the stand-in like any native. The stand-ins are added once
// all plugins of the first map were created (their AskPluginLoad2 ran) and
// before any of them is bound, so natives created by any of them count. A
// plugin loaded later (sm plugins load) gets none.
#ifndef SMRUNNER_CORE_PROVIDED_EXTENSIONS_H
#define SMRUNNER_CORE_PROVIDED_EXTENSIONS_H

#include <IExtensionSys.h>
#include <IPluginSys.h>

#include <deque>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace smrunner {

class ProvidedExtensions {
 public:
	// Loads one extension per name; fails loud when SourceMod refuses one.
	explicit ProvidedExtensions(const std::vector<std::string>& names);
	~ProvidedExtensions();

	// Adds the stand-in natives of every plugin created so far; called once
	// the first map's plugins were created and before they are bound.
	void AddStandInNatives();

 private:
	class StandIn;
	struct Provided {
		std::string file;   // <NAME>.ext, as plugins name it
		std::unique_ptr<StandIn> api;
		SourceMod::IExtension* extension = nullptr;
	};
	// The names and the native table handed to SourceMod, which keeps
	// pointers into both until it shuts down.
	struct NativeTable {
		std::deque<std::string> names;
		std::vector<sp_nativeinfo_t> natives;
	};

	void AddStandInNativesOf(SourceMod::IPlugin* plugin);
	// The provided extension the plugin requires, if any.
	SourceMod::IExtension* RequiredExtension(SourceMod::IPlugin* plugin) const;

	std::vector<Provided> provided_;
	std::list<NativeTable> tables_;
};

}  // namespace smrunner

#endif
