#pragma once

#include <string>
#include <string_view>
#include <algorithm>
#include <sstream>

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

			constexpr bool dynamic = std::invocable<decltype(compare), decltype(ctx)>;

			// if compare is a function, invoke it
			auto resolvedCompare = [&]() {
				if constexpr (dynamic) {
					return compare(ctx);
				}
				else {
					return compare;
				}
			}();

			// if compare is char or const char*, wrap it to make it iterable
			auto iterableCompare = [](auto&& compare) {
				if constexpr (std::is_same_v<std::remove_cvref_t<decltype(compare)>, char>) {
					return std::array<char, 1>{compare};
				}
				else if constexpr (std::is_convertible_v<decltype(compare), const char*>) {
					return std::string_view(compare);
				}
				else {
					return std::forward<decltype(compare)>(compare);
				}
			}(resolvedCompare);

			auto it = src;

			bool same = true;
			for(auto c:iterableCompare){
				if (it.empty() || c != it.front()){
					same = false;
					break;
				}
				it.advance(1);
			}

			auto expectation = [&iterableCompare, dynamic]() -> std::string {
				if constexpr (Ostreamable<decltype(iterableCompare)>){
					std::stringstream ss;
					ss << "expected \"" << iterableCompare << "\"";
					return ss.str();
				}
				else{
					if constexpr (dynamic) {
						return "expected literal";
					}
					else {
						return "expected dynamic literal";
					}
				}
			};

			return same
				? match(ignore, it)
				: error(expectation(), src.begin());
		};

	return parser<LITERAL>(parseFn);
}

auto operator""_lit_(const char* compare, size_t size) {
	return literal(std::string_view(compare, size));
}

}
