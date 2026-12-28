#pragma once

#include "parser.h"
#include "rule.h"
#include "logger.h"
#include "epsilon.h"

// An action must be a working Parser on its own
// but we must also be able to pipe things into it:
//
// act := {...}; // unbound use - bound to a stub epsilon parser
// that always succeeds and feeds an ignore into the action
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

template <typename A>
auto makeActionParseFn(A fn) {
	return [fn](auto child) {
		return [child, fn]<Source TSource>(TSource src, auto& ctx) {
			auto childResult = child.parseOn(src, ctx);

			static_assert(!std::is_same_v<decltype(fn(childResult.getValue(), ctx)), void>,
				"An action must return a value (which can be ometa::ignore).");

			return childResult.isMatch()
				? match(fn(childResult.getValue(), ctx), childResult.getAfter(), childResult.errorInfo)
				: childResult.errorInfo;
		};
	};
}

template <typename A>
auto action(A fn) { // unbound
	auto parseFn = makeActionParseFn(fn)(epsilon());
	return UnboundAction{fn, parseFn};
}

template <DerivedFromParser T, typename A>
auto action(T child, A act) { // bind to child
	return parser<ACTION>(makeActionParseFn(act.fn)(child));
}

template <DerivedFromParser T, typename A, typename F>
auto operator>=(T parser, UnboundAction<A, F> act) {
	return action(parser, act);
}

}
