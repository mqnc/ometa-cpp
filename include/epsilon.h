#pragma once

#include "parser.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(EPSILON, "(epsilon)", false);

auto epsilon() {

	auto parseFn = []<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			(void) ctx;
			return match(ignore, src);
		};

	return parser<EPSILON>(parseFn);
}

}