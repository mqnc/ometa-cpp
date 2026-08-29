#pragma once

#include "parser.h"
#include "rope.h"
#include "ignore.h"
#include "utils.h"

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

			std::string expectation = "expected symbol in specific range";
			if constexpr (Stringifyable<T1> && Stringifyable<T2>){
				expectation = "expected symbol in range \""
					 + std::string(a) + "\"..\"" + std::string(b) + "\"";
			}

			return (
				!src.empty()
				&& a <= src.front()
				&& src.front() <= b
			)
				? match(ignore, src.next())
				: error(expectation, src.begin());
		};

	return parser<RANGE>(parseFn);
}

}