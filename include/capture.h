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

			return result.has_value() ?
				makeMaybeMatch(
					Rope<TSource>{src.begin(), result->next.begin()},
					result->next
				)
				: fail;
		};

	return parser<CAPTURE>(parseFn);
}

}
