#pragma once

#include <string>
#include <string_view>
#include <algorithm>

#include "parser.h"
#include "rope.h"
#include "ignore.h"
#include "utils.h"

namespace ometa {

DECL_DEBUG_TAG(LITERAL, "(literal)", false);

auto literal(auto compare) {

	auto parseFn = [compare]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			(void) ctx;

			auto it = src;

			bool same = true;
			for(auto c:compare){
				if (it.empty() || c != it.front()){
					same = false;
					break;
				}
				it.advance(1);
			}

			std::string expectation = "expected literal";
			if constexpr (Stringifyable<decltype(compare)>){
				expectation = "expected \"" + std::string(compare) + "\"";
			}

			return same
				? match(ignore, it)
				: error(expectation, src.begin());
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
