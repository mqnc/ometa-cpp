#pragma once

#include "parser.h"
#include "rope.h"

namespace ometa {

DECL_DEBUG_TAG(CAPTURE, "(capture)", false);

template <DerivedFromParser T>
auto capture(T child) {

	auto parseFn = [child]<forward_range S>
		(
			Source<S> src,
			auto& ctx
		) {

			auto result = child.parseOn(src, ctx);

			return result.has_value() ?
				makeMaybeMatch(
					Rope<S>{src.cursor, result->next.cursor},
					result->next
				)
				: fail;
		};

	return parser<CAPTURE>(parseFn);
}

}
