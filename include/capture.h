#pragma once

#include "parser.h"
#include "rope.h"

namespace ometa {

DECL_DEBUG_TAG(CAPTURE, "(capture)", false);

template <DerivedFromParser T>
auto capture(T child) {

	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {

			auto childResult = child.parseOn(src, ctx);

			return childResult.isMatch()
				? match(
					Rope<TSource>{src.begin(), childResult.getAfter().begin()},
					childResult.getAfter(),
					childResult.errorInfo
				)
				: childResult.errorInfo;
		};

	return parser<CAPTURE>(parseFn);
}

}
