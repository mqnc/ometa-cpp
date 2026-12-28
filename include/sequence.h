#pragma once

#include "parser.h"
#include "valuetree.h"

namespace ometa {

DECL_DEBUG_TAG(SEQUENCE, "(sequence)", false);

template <DerivedFromParser T1, DerivedFromParser T2>
auto sequence(T1 child1, T2 child2) {

	auto parseFn = [child1, child2]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			using ResultType = decltype(
				match(
					join(
						child1.parseOn(src, ctx).getValue(),
						child2.parseOn(src, ctx).getValue()
					),
					src
				)
			);

			auto result1 = child1.parseOn(src, ctx);

			if(not result1.isMatch()){
				return ResultType{noMatch, result1.errorInfo};
			}
			else{
				auto result2 = child2.parseOn(result1.getAfter(), ctx);
				auto combinedError = combineErrors(result1.errorInfo, result2.errorInfo);

				if(not result2.isMatch()){
					return ResultType{noMatch, combinedError};
				}
				else{
					return ResultType(
						IntermediateMatch{
							join(
								result1.getValue(),
								result2.getValue()
							),
							result2.getAfter()
						},
						combinedError
					);
				}
			}
		};

	return parser<SEQUENCE>(parseFn);
}

template <DerivedFromParser T1, DerivedFromParser T2>
auto operator>(T1 parser1, T2 parser2) {
	return sequence(parser1, parser2);
}

}