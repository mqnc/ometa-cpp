#pragma once

#include <sstream>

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

			auto expectation = [&a, &b]() -> std::string {
				if constexpr (Ostreamable<T1> && Ostreamable<T2>){
					std::stringstream ss;
					ss << "expected symbol in range \"" << a << "\"..\"" << b << "\"";
					return ss.str();
				}
				else{
					return "expected symbol in specific range";
				}
			};

			return (
				!src.empty()
				&& a <= src.front()
				&& src.front() <= b
			)
				? match(ignore, src.next())
				: error(expectation(), src.begin());
		};

	return parser<RANGE>(parseFn);
}

}