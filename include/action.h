#pragma once

#include "parser.h"
#include "rule.h"
#include "logger.h"
#include "binding.h"
#include "ignore.h"

// An action must be a working Parser on its own
// but we must also be able to pipe things into it:
//
// act := {...}; // unbound use - a stub epsilon parser always succeeds
// and feeds ignore into the action
// paramAct := a => act; // now bound - a's value is piped into it

namespace ometa {

DECL_DEBUG_TAG(UNBOUND_ACTION, "(unbound action)", false);
DECL_DEBUG_TAG(ACTION, "(action)", false);

template <typename A, typename F>
struct UnboundAction: public Parser<UNBOUND_ACTION, F> {
	A fn;

	UnboundAction(A fn, F parseFn):
		fn {fn},
		Parser<UNBOUND_ACTION, F> {parseFn}
	{}
};

template <Binding bind, DerivedFromParser T, typename A, typename FDiscarded>
auto action(T child, UnboundAction<A, FDiscarded> act) {

	auto parseFn = [child, act]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			auto childResult = child.parseOn(src, ctx);

			static_assert(!std::is_same_v<decltype(act.fn(childResult.getValue(), ctx)), void>,
				"An action must return a value (which can be ometa::ignore).");

			return childResult.isMatch()
				? match(act.fn(childResult.getValue(), ctx), childResult.getAfter(), childResult.errorInfo)
				: childResult.errorInfo;

		};

	if constexpr(bind == Binding::bound){
		return parser<ACTION>(parseFn);
	}
	else{
		return UnboundAction(act.fn, parseFn);
	}
}

template <typename A>
auto action(A fn) {
	return action<Binding::unbound>(stub(), UnboundAction{fn, ignore});
}

template <DerivedFromParser T, typename A, typename F>
auto operator>=(T parser, UnboundAction<A, F> act) {
	return action<Binding::bound>(parser, act);
}

}
