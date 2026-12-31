#pragma once

// technically this is covered by repetition<0, 1> but it's more usable
// if it returns std::optional instead of a container with length 0 or 1

#include <optional>

#include "parser.h"

namespace ometa {

DECL_DEBUG_TAG(OPTIONAL, "(optional)", false);

template <typename T>
concept OptionalType = requires {
	requires std::same_as<T, std::optional<typename T::value_type>>;
};

template <DerivedFromParser T>
auto optional(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			auto childResult = child.parseOn(src, ctx);

			if (childResult.isMatch()) {
				return match(
					std::make_optional(childResult.getValue()),
					childResult.getAfter(),
					childResult.errorInfo
				);
			}
			else {
				return match(
					std::optional<typename decltype(childResult)::TValue>{},
					src,
					childResult.errorInfo
				);
			}

		};

		return parser<OPTIONAL>(parseFn);
}

template <DerivedFromParser T>
auto operator-(T parser) {
	return optional(parser);
}

template <class T>
std::ostream& operator<<(std::ostream& os, std::optional<T> const& val) {
	os << "(?";
	if(val.has_value()){
		os << "=" << val.value();
	}
	os << ")";
	return os;
}

}
