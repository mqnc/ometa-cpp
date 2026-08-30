#pragma once

#include <ostream>

#include "parser.h"
#include "tag.h"

namespace ometa {

struct Ignore {};

template <typename T>
constexpr bool isIgnore(const T&) {
	return std::same_as<std::remove_cvref_t<T>, Ignore>;
}

inline Ignore ignore{};

constexpr Ignore operator+(const Ignore, const Ignore) {
	return ignore;
}

std::ostream& operator<<(std::ostream& os, Ignore)
{
	os << "(ignore)";
	return os;
}

DECL_DEBUG_TAG(IGNORE, "(ignore)", false);

template <DerivedFromParser T>
auto ignoreValue(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			auto childResult = child.parseOn(src, ctx);

			return childResult.isMatch()
				? match(
					ignore,
					childResult.getAfter(),
					childResult.errorInfo
				)
				: childResult.errorInfo;

		};

	return parser<IGNORE>(parseFn);
}

template <DerivedFromParser T>
auto operator~(T parser) {
	return ignoreValue(parser);
}

}
