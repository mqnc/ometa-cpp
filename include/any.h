#pragma once

#include "parser.h"
#include "rope.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(ANY, "(any)", false);

auto any() {

	auto parseFn = []<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			(void) ctx;
			return !src.empty()
				? match(ignore, src.next())
				: error("unexpected end of input", src.begin());
		};

	return parser<ANY>(parseFn);
}

}