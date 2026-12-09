// Copyright 2026 davenonymous
#include "core/provided_extensions.h"

#include <string.h>

#include "core/globals.h"
#include "diagnostics.h"
#include "sandbox.h"
#include "version.h"

using namespace SourceMod;
using namespace SourcePawn;

namespace smrunner {

// An extension of SourceMod's with nothing behind it: it loads, runs and
// unloads without doing anything.
class ProvidedExtensions::StandIn : public IExtensionInterface {
 public:
	explicit StandIn(std::string name) : name_(std::move(name)), description_("stands in for " + name_) {}

	bool OnExtensionLoad(IExtension*, IShareSys*, char*, size_t, bool) override { return true; }
	void OnExtensionUnload() override {}
	void OnExtensionsAllLoaded() override {}
	void OnExtensionPauseChange(bool) override {}
	bool IsMetamodExtension() override { return false; }
	const char* GetExtensionName() override { return name_.c_str(); }
	const char* GetExtensionURL() override { return ""; }
	const char* GetExtensionTag() override { return ""; }
	const char* GetExtensionAuthor() override { return "smrunner"; }
	const char* GetExtensionVerString() override { return SMRUNNER_VERSION; }
	const char* GetExtensionDescription() override { return description_.c_str(); }
	const char* GetExtensionDateString() override { return ""; }

 private:
	std::string name_;
	std::string description_;
};

// The native being called is the innermost native frame.
static cell_t StandInNative(IPluginContext* context, const cell_t*) {
	IFrameIterator* frames = context->CreateFrameIterator();
	const char* name = nullptr;
	for (; !frames->Done(); frames->Next()) {
		if (frames->IsNativeFrame()) {
			name = frames->FunctionName();
			break;
		}
	}
	std::string native = name ? name : "?";
	context->DestroyFrameIterator(frames);
	return context->ThrowNativeError(
		"Native \"%s\" is a stand-in of smrunner for a provided extension: create it with CreateNative or mock it",
		native.c_str());
}

ProvidedExtensions::ProvidedExtensions(const std::vector<std::string>& names) {
	for (const std::string& name : names) {
		Provided provided;
		provided.file = name + ".ext";
		provided.api = std::make_unique<StandIn>(name);
		char error[256] = "";
		provided.extension =
			extsys->LoadExternal(provided.api.get(), provided.file.c_str(), provided.file.c_str(), error, sizeof(error));
		if (!provided.extension) {
			Fatal("--provide-extension %s: SourceMod did not load it: %s", name.c_str(), error);
		}
		provided_.push_back(std::move(provided));
	}
}

ProvidedExtensions::~ProvidedExtensions() = default;

void ProvidedExtensions::AddStandInNatives() {
	IPluginIterator* iterator = scripts->GetPluginIterator();
	for (; iterator->MorePlugins(); iterator->NextPlugin()) {
		AddStandInNativesOf(iterator->GetPlugin());
	}
	iterator->Release();
}

// SourceMod's layout of a plugin's "__ext_<name>" public variable.
struct ExtensionVar {
	cell_t name;
	cell_t file;
	cell_t autoload;
	cell_t required;
};

// SourceMod's layout of a plugin's "__pl_<name>" public variable.
struct PluginVar {
	cell_t name;
	cell_t file;
	cell_t required;
};

// Whether a "__ext_" or "__pl_" public variable names an optional dependency
// of the plugin, other than the plugin itself.
static bool IsOptionalDependency(IPluginContext* context, const sp_pubvar_t* pubvar, const char* ownFile) {
	if (strncmp(pubvar->name, "__ext_", 6) == 0) {
		return !reinterpret_cast<const ExtensionVar*>(pubvar->offs)->required;
	}
	if (strncmp(pubvar->name, "__pl_", 5) != 0) {
		return false;
	}
	const PluginVar* var = reinterpret_cast<const PluginVar*>(pubvar->offs);
	char* file = nullptr;
	if (var->required || context->LocalToString(var->file, &file) != SP_ERROR_NONE) {
		return false;
	}
	return strcmp(file, ownFile) != 0;
}

// Runs what SourceMod runs when it binds the plugin: the
// "<pubvar>_SetNTVOptional" functions of its optional extensions and
// plugins, which mark their natives as optional. SourceMod runs them again;
// marking twice changes nothing.
static void MarkOptionalNatives(IPlugin* plugin) {
	IPluginContext* context = plugin->GetBaseContext();
	std::string ownFile = BaseName(plugin->GetFilename());
	for (uint32_t i = 0; i < context->GetPubVarsNum(); i++) {
		sp_pubvar_t* pubvar = nullptr;
		if (context->GetPubvarByIndex(i, &pubvar) != SP_ERROR_NONE ||
		    !IsOptionalDependency(context, pubvar, ownFile.c_str())) {
			continue;
		}
		std::string marker = std::string(pubvar->name) + "_SetNTVOptional";
		IPluginFunction* function = context->GetFunctionByName(marker.c_str());
		if (function) {
			function->Execute(nullptr);
		}
	}
}

IExtension* ProvidedExtensions::RequiredExtension(IPlugin* plugin) const {
	IPluginContext* context = plugin->GetBaseContext();
	if (!context) {
		return nullptr;
	}
	for (uint32_t i = 0; i < context->GetPubVarsNum(); i++) {
		sp_pubvar_t* pubvar = nullptr;
		if (context->GetPubvarByIndex(i, &pubvar) != SP_ERROR_NONE || strncmp(pubvar->name, "__ext_", 6) != 0) {
			continue;
		}
		const ExtensionVar* var = reinterpret_cast<const ExtensionVar*>(pubvar->offs);
		char* file = nullptr;
		if (!var->required || context->LocalToString(var->file, &file) != SP_ERROR_NONE) {
			continue;
		}
		for (const Provided& provided : provided_) {
			if (provided.file == file) {
				return provided.extension;
			}
		}
	}
	return nullptr;
}

// SourceMod adds a native only under a name it does not know yet, so the
// natives that are someone's already stay theirs. Natives of optional
// dependencies are marked first and get none.
void ProvidedExtensions::AddStandInNativesOf(IPlugin* plugin) {
	IExtension* extension = RequiredExtension(plugin);
	if (!extension) {
		return;
	}
	MarkOptionalNatives(plugin);
	IPluginRuntime* runtime = plugin->GetRuntime();
	tables_.emplace_back();
	NativeTable& table = tables_.back();
	for (uint32_t i = 0; i < runtime->GetNativesNum(); i++) {
		const sp_native_t* native = runtime->GetNative(i);
		bool isWanted = native && native->status == SP_NATIVE_UNBOUND && native->name[0] != '@' &&
		                !(native->flags & SP_NTVFLAG_OPTIONAL);
		if (isWanted) {
			table.names.push_back(native->name);
		}
	}
	if (table.names.empty()) {
		tables_.pop_back();
		return;
	}
	for (const std::string& name : table.names) {
		table.natives.push_back({name.c_str(), StandInNative});
	}
	table.natives.push_back({nullptr, nullptr});
	sharesys->AddNatives(extension, table.natives.data());
}

}  // namespace smrunner
