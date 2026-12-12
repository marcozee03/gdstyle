#include "gdstyle_format_loader.h"

#include "gdparser/gdstyle_parser.h"
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/reg_ex.hpp"
#include "godot_cpp/classes/reg_ex_match.hpp"
#include "godot_cpp/classes/resource_uid.hpp"
#include "godot_cpp/templates/hash_set.hpp"
namespace GDStyle {
using namespace Parser;
void GDStyleFormatLoader::_bind_methods() {}
godot::PackedStringArray GDStyleFormatLoader::_get_recognized_extensions() const {
	return { "gdstyle" };
}
bool GDStyleFormatLoader::_handles_type(const StringName &p_type) const {
	return "Theme" == p_type;
}
godot::String GDStyleFormatLoader::_get_resource_type(const String &p_path) const {
	if (p_path.get_extension() == "gdstyle") {
		return "Theme";
	}
	return "";
}
godot::Variant GDStyleFormatLoader::_load(const String &p_path, const String &p_original_path, bool p_use_sub_threads, int32_t p_cache_mode) const {
	TreeParser parser;
	Ref<Theme> theme = parser.parse_gdstyle(p_path, p_cache_mode);
	return theme;
}
godot::PackedStringArray GDStyleFormatLoader::_get_dependencies(const String &p_path, bool p_add_types) const {
	print_line("Get Dependecies");
	String file = FileAccess::get_file_as_string(p_path);
	PackedStringArray arr;
	if (file == "") {
		return arr;
	}
	Ref<RegEx> regex = RegEx::create_from_string("\"(uid:\\/\\/\\w+)\"");
	for (auto var : regex->search_all(file)) {
		Ref<RegExMatch> match = var;
		arr.push_back(match->get_string(1) + "::::");
	}
	regex = RegEx::create_from_string("\"(res:\\/\\/.+)\"");
	for (auto var : regex->search_all(file)) {
		Ref<RegExMatch> match = var;
		arr.push_back(match->get_string(1));
	}
	return arr;
}

} //namespace GDStyle
