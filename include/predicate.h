#pragma once

#include "parser.h"
#include "rule.h"
#include "logger.h"
#include "epsilon.h"

// A predicate must be a working Parser on its own
// but we must also be able to pipe things into it:
//
// pred := {? true}; // unbound use - bound to a stub epsilon parser
// that always succeeds and feeds an ignore into the predicate
// paramPred := a => pred; // now bound - a's value is piped into it

namespace ometa {

DECL_DEBUG_TAG(UNBOUND_PREDICATE, "(unbound predicate)", false);
DECL_DEBUG_TAG(PREDICATE, "(predicate)", false);

template <typename P, typename F>
struct UnboundPredicate: public Parser<UNBOUND_PREDICATE, F> {
	P fn;

	UnboundPredicate(P fn, F parseFn):
		fn {fn},
		Parser<UNBOUND_PREDICATE, F> {parseFn}
	{}
};

template <typename P>
auto makePredicateParseFn(P fn) {
	return [fn](auto child) {
		return [child, fn]<Source TSource>(TSource src, auto& ctx) {
			auto result = child.parseOn(src, ctx);

			return result.isMatch() && fn(result.getValue(), ctx)
				? result
				: !result.isMatch()
					? result.errorInfo
					: error("semantic predicate failed", src.begin());
		};
	};
}

template <typename P>
auto predicate(P fn) { // unbound
	auto parseFn = makePredicateParseFn(fn)(epsilon());
	return UnboundPredicate{fn, parseFn};
}

template <DerivedFromParser T, typename P>
auto predicate(T child, P pred) { // bind to child
	return parser<PREDICATE>(makePredicateParseFn(pred.fn)(child));
}

template <DerivedFromParser T, typename P, typename F>
auto operator>=(T parser, UnboundPredicate<P, F> pred) {
	return predicate(parser, pred);
}

}
