#pragma once

#include <string>
#include <string_view>
#include <algorithm>

#include "parser.h"
#include "rope.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(LITERAL, "(literal)", false);

auto literal(auto compare) {

	auto parseFn = [compare]<forward_range S>
		(
			Source<S> src,
			auto& ctx
		) {
			(void) ctx;

			bool same = true;
			for(auto c:compare){
				if (src.cursor == src.end || c != *src.cursor){
					same = false;
					break;
				}
				src.advance();
			}

			return same ? makeMaybeMatch(ignore, src) : fail;
		};

	return parser<LITERAL>(parseFn);
}

auto literal(const char* compare) {
	return literal(std::string_view(compare));
}

auto operator""_lit_(const char* compare, size_t size) {
	return literal(std::string_view(compare, size));
}

}
