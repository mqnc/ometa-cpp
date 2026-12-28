#pragma once

#include <memory>
#include "parser.h"
#include "empty.h"
#include "context.h"

namespace ometa{

DECL_DEBUG_TAG(RECURSION, "(recursion)", false);

template <typename F, typename TSetter>
class RecursiveParser : public Parser<RECURSION, F> {
public:
	const TSetter define;
	RecursiveParser(F fn, TSetter setter)
		: Parser<RECURSION, F>{fn}, define{setter}
	{}
};

template <typename TRawSource, typename TValue, typename TContext = DefaultContext>
auto recursive(){

	using TSource = decltype(wrapSource(std::declval<TRawSource>()));

	auto wrappedChild =
		std::make_shared<std::function<IntermediateResult<TValue, TSource>(TSource, TContext&)>>(
			[](TSource src, TContext& ctx) -> IntermediateResult<TValue, TSource> {
				throw std::runtime_error("recursive parser not defined");
			}
		);

	auto parseFn = [wrappedChild](TSource src, TContext& ctx){
		return (*wrappedChild)(src, ctx);
	};

	auto define = [pWrapped = wrappedChild.get()](DerivedFromParser auto child){
		*pWrapped = [child](TSource src, TContext& ctx){
			return child.parseOn(src, ctx);
		};
	};

	return RecursiveParser(parseFn, define);
}

}