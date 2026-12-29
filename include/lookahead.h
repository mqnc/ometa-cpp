#pragma once

#include "parser.h"
#include "ignore.h"

namespace ometa {

DECL_DEBUG_TAG(LOOK_AHEAD, "(lookAhead)", false);
DECL_DEBUG_TAG(NOT_FOLLOWED_BY, "(notFollowedBy)", false);

enum Polarity { positive, negative };

template <Polarity polarity, DerivedFromParser T>
auto lookAhead(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			bool outerCut = false;
			bool outerGlobalCut = false;
			if constexpr (DerivedFromDefaultContext<decltype(ctx)>){
				outerCut = ctx.cut;
				outerGlobalCut = ctx.globalCut;
			}
			Guard guard{[&](){ // guard must not be destructed by closing if constexpr scope
				if constexpr (DerivedFromDefaultContext<decltype(ctx)>){
					ctx.cut = outerCut;
					ctx.globalCut = outerGlobalCut;
				}
			}};

			auto getChildResult = [&](){
				if constexpr (has_backup_method<decltype(ctx)>()) {
					auto backup = ctx.backup();
					Guard guard{[&](){
						ctx.restore(backup);
					}};
					return child.parseOn(src, ctx);;
				}
				else{
					return child.parseOn(src, ctx);
				}
			};

			auto childResult = getChildResult();

			if constexpr (polarity == positive) {
				return childResult.isMatch()
					? match(ignore, src, childResult.errorInfo)
					: childResult.errorInfo;
			}
			else{
				std::string msg = std::is_same_v<typename decltype(child)::TTag, ANY>
					? "expected end of input" : "forbidden continuation";
				return not childResult.isMatch()
					? match(ignore, src) // discard error because failure is success in neg. look ahead
					: error(msg, src.begin());
			}
		};

	if constexpr(polarity == positive){
		return parser<LOOK_AHEAD>(parseFn);
	}
	else{
		return parser<NOT_FOLLOWED_BY>(parseFn);
	}
}


template <DerivedFromParser T>
auto operator&(T parser) {
	return lookAhead<positive>(parser);
}
template <DerivedFromParser T>
auto operator!(T parser) {
	return lookAhead<negative>(parser);
}

}
