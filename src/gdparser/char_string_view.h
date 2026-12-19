#pragma once
#include "godot_cpp/variant/char_string.hpp"
#include "godot_cpp/variant/string.hpp"
using namespace godot;
struct CharStringView {
	Span<char> span;
	// CharStringView(const char *ptr) {
	// 	span = Span<char>(ptr, strlen(ptr));
	// }
	CharStringView() {
	}
	CharStringView(const char *p_ptr) : span(p_ptr, strlen(p_ptr)) {
	}
	CharStringView(const char *ptr, size_t len) {
		span = Span<char>(ptr, len);
	}
	CharStringView(const CharString &p_string) {
		span = p_string.span();
	}
	explicit operator String() {
		return stringify();
	}
	String stringify() {
		return String::utf8(span.ptr(), span.size());
	}
	bool is_empty() {
		return span.is_empty();
	}
	CharStringView shrink_ends_by(int i) {
		return CharStringView(span.ptr() + i, span.size() - i * 2);
	}
	bool operator==(const String &p_other) {
		return span == p_other.utf8().span();
	}
	bool operator==(const CharString &p_other) {
		return span == p_other.span();
	}
	bool operator==(const CharStringView &p_other) {
		return p_other.span == span;
	}

	bool operator==(const char *p_other) {
		if (span.size() != strlen(p_other)) {
			return false;
		}
		return are_spans_equal(span.ptr(), p_other, span.size());
	}
	bool operator!=(const String &p_other) {
		return !(*this == p_other);
	}
	bool operator!=(const CharString &p_other) {
		return !(*this == p_other);
	}
	bool operator!=(const CharStringView &p_other) {
		return !(*this == p_other);
	}

	bool operator!=(const char *p_other) {
		return !(*this == p_other);
	}
};
