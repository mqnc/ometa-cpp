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

template <typename S, typename TValue, typename TContext = DefaultContext>
auto recursive(){

	auto wrappedChild =
		std::make_shared<std::function<MaybeMatch<TValue, S>(Source<S>, TContext&)>>(
			[](Source<S> src, TContext& ctx) -> MaybeMatch<TValue, S> {
				throw std::runtime_error("recursive parser not defined");
			}
		);

	auto parseFn = [wrappedChild](Source<S> src, TContext& ctx){
		return (*wrappedChild)(src, ctx);
	};

	auto define = [pWrapped = wrappedChild.get()](DerivedFromParser auto child){
		*pWrapped = [child](Source<S> src, TContext& ctx){
			return child.parseOn(src, ctx);
		};
	};

	return RecursiveParser(parseFn, define);
}

}