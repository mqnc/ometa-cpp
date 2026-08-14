#pragma once

#include "parser.h"
#include "rope.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(RANGE, "(range)", false);

template <typename T1, typename T2>
auto range(T1 a, T2 b) {

	auto parseFn = [a, b]<forward_range S>
		(
			Source<S> src,
			auto& ctx
		) {
			(void) ctx;
			return (
				src.cursor != src.end
				&& a <= *src.cursor
				&& *src.cursor <= b
			) ? makeMaybeMatch(ignore, src.next()) : fail;
		};

	return parser<RANGE>(parseFn);
}

}