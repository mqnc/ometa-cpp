#pragma once

#include "parser.h"
#include "rope.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(ANY, "(any)", false);

auto any() {

	auto parseFn = []<forward_range S>
		(
			Source<S> src,
			auto& ctx
		) {
			(void) ctx;
			return src.cursor != src.end
				? makeMaybeMatch(ignore, src.next()) : fail;
		};

	return parser<ANY>(parseFn);
}

}