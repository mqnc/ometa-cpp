#pragma once

#include "parser.h"
#include "rope.h"

namespace ometa {

DECL_DEBUG_TAG(CAPTURE, "(capture)", false);

template <DerivedFromParser T>
auto capture(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			auto result = child.parseOn(src, ctx);

			return result.isMatch()
				? match(
					Rope<TSource>{src.begin(), result.getAfter().begin()},
					result.getAfter()
				)
				: result.errorInfo;
		};

	return parser<CAPTURE>(parseFn);
}

}
