#pragma once

#include "parser.h"
#include "rope.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(RANGE, "(range)", false);

template <typename T1, typename T2>
auto range(T1 a, T2 b) {

	auto parseFn = [a, b]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			(void) ctx;
			return (
				!src.empty()
				&& a <= src.front()
				&& src.front() <= b
			) ? makeMaybeMatch(ignore, src.next()) : fail;
		};

	return parser<RANGE>(parseFn);
}

}