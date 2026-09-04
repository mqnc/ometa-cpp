#pragma once

#include <type_traits>
#include <variant>
#include "parser.h"
#include "utils.h"

namespace ometa {

DECL_DEBUG_TAG(CHOICE, "(choice)", false);
DECL_DEBUG_TAG(CUT_SCOPE, "(cutScope)", false);
DECL_DEBUG_TAG(CUT, "(cut)", false);

template <DerivedFromParser T1, DerivedFromParser T2>
auto choice(T1 child1, T2 child2) {

	auto parseFn = [child1, child2]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			using Result1Type = decltype(child1.parseOn(src, ctx));
			using Result2Type = decltype(child2.parseOn(src, ctx));

			static_assert(std::is_same_v<Result1Type, Result2Type>, "both children of a Choice must return same semantic value type");

			auto result1 = child1.parseOn(src, ctx);

			bool cut = false;
			if constexpr (DerivedFromDefaultContext<decltype(ctx)>){
				cut = ctx.cut || ctx.globalCut;
			}

			if(result1.isMatch() || cut){
				return result1;
			}
			else{
				auto result2 = child2.parseOn(src, ctx);
				
				return Result2Type{
					result2.match,
					combineErrors(result1.errorInfo, result2.errorInfo)
				};
			}

		};

	return parser<CHOICE>(parseFn);
}

template <DerivedFromParser T1, DerivedFromParser T2>
auto operator|(T1 parser1, T2 parser2) {
	return choice(parser1, parser2);
}

template <DerivedFromParser T>
auto cutScope(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			if constexpr (DerivedFromDefaultContext<decltype(ctx)>){
				bool outerCut = ctx.cut;
				bool outerGlobalCut = ctx.globalCut;
				Guard guard{[&](){
					ctx.cut = outerCut;
					ctx.globalCut = ctx.globalCut || outerGlobalCut;
				}};
				ctx.cut = false;
				ctx.globalCut = false;
				return child.parseOn(src, ctx);
			}
			else{
				return child.parseOn(src, ctx);
			}
		};

	return parser<CUT_SCOPE>(parseFn);
}


auto cut() {

	auto parseFn = []<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			static_assert(DerivedFromDefaultContext<decltype(ctx)>,
				"in order to use cut, context must be derived from DefaultContext");
			ctx.cut = true;
			return match(ignore, src);
		};

	return parser<CUT>(parseFn);
}

auto globalCut() {

	auto parseFn = []<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			static_assert(DerivedFromDefaultContext<decltype(ctx)>,
				"in order to use globalCut, context must be derived from DefaultContext");
			ctx.globalCut = true;
			return match(ignore, src);
		};

	return parser<CUT>(parseFn);
}

}
