#pragma once

#include <deque>

#include "parser.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(REPETITION, "(repetition)", false);
DECL_DEBUG_TAG(OPTIONAL, "(optional)", false);
DECL_DEBUG_TAG(ZERO_OR_MORE, "(zeroOrMore)", false);
DECL_DEBUG_TAG(ONE_OR_MORE, "(oneOrMore)", false);

template <typename T>
using RepetitionValue = std::deque<T>;
template <typename T>
concept RepetitionValueType = std::is_same_v<
	T, RepetitionValue<typename T::value_type>
	>;

template <size_t min, size_t max, DerivedFromParser T>
auto repetition(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			using ResultElementType = std::remove_cvref_t<decltype(child.parseOn(src, ctx).getValue())>;
			constexpr bool ignoreValues =
				std::same_as<ResultElementType, Ignore>;

			using ResultType = std::conditional_t<
				ignoreValues,
				Ignore,
				RepetitionValue<ResultElementType>
			>;

			ResultType result{};
			std::optional<ErrorInfo<std::ranges::iterator_t<TSource>>> errorInfo = noError;

			auto next = src;
			bool success = true;
			for (size_t i = 0; i < max; i++) {

				auto childResult = child.parseOn(next, ctx);
				errorInfo = combineErrors(errorInfo, childResult.errorInfo);
				
				if (childResult.isMatch()) {
					if constexpr(!ignoreValues){
						result.push_back(childResult.getValue());
					}
					next = childResult.getAfter();
				}
				else {
					success = i >= min;
					break;
				}
			}
			return success
				? match(result, next, errorInfo)
				: errorInfo;
		};

	if constexpr(min==0 && max==1){
		return parser<OPTIONAL>(parseFn);
	}
	else if constexpr(min==0 && max==SIZE_MAX){
		return parser<ZERO_OR_MORE>(parseFn);
	}
	else if constexpr(min==1 && max==SIZE_MAX){
		return parser<ONE_OR_MORE>(parseFn);
	}
	else {
		return parser<REPETITION>(parseFn);
	}
}

template <DerivedFromParser T>
auto operator-(T parser) {
	return repetition<0, 1>(parser);
}
template <DerivedFromParser T>
auto operator*(T parser) {
	return repetition<0, SIZE_MAX>(parser);
}
template <DerivedFromParser T>
auto operator+(T parser) {
	return repetition<1, SIZE_MAX>(parser);
}

template <class T>
std::ostream& operator<<(std::ostream& os, RepetitionValue<T> const& vals) {
	os << "[";
	std::string sep = "";
	for (auto val: vals) {
		os << sep << val;
		sep = ", ";
	}
	os << "]";
	return os;
}

}
