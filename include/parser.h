#pragma once

#include <tuple>
#include <string>
#include <string_view>
#include <functional>
#include <iostream>

#include "source.h"
#include "match.h"
#include "tag.h"
#include "context.h"

#include "log.h"

namespace ometa {

DECL_DEBUG_TAG(ANONYMOUS, "(anonymous)", false);
DECL_DEBUG_TAG(TAGGER, "(tagger)", false);

template <typename T>
constexpr bool has_backup_method() {
	return requires(T t) {
		t.backup();
	};
}

template <typename Tag, typename F>
class Parser {

protected:

	const F parseFn;

public:

	using parse_fn_type = F;
	using TTag = Tag;

	Parser(F parseFn): parseFn {parseFn} {}

	// to be called internally by parent parsers
	template <Source TSource>
	auto parseOn(TSource src, auto& ctx) const {

		bool doLog = false;

		if constexpr (DerivedFromDefaultContext<decltype(ctx)>){
			int minLogThreshold = std::min(ctx.nextLogThreshold, ctx.parserLogThreshold);
			if (Tag::isRule()){
				minLogThreshold = std::min(minLogThreshold, ctx.ruleLogThreshold);
			}
			doLog = ctx.logLevel >= minLogThreshold;
			ctx.nextLogThreshold = INT_MAX;
		}

		if constexpr (has_backup_method<decltype(ctx)>()) {
			auto backup = ctx.backup();
		
			if (doLog){
				log(Tag::name(), LogEvent::enter, src, src);
			}

			auto result = parseFn(src, ctx);

			if (doLog){
				if(result){ log(Tag::name(), LogEvent::accept, src, result->next); }
				else{ log(Tag::name(), LogEvent::reject, src, src); }
			}
		
			if (!result) {
				ctx.restore(backup);
			}

			return result;
		}
		else{
			if (doLog){
				log(Tag::name(), LogEvent::enter, src, src);
			}

			auto result = parseFn(src, ctx);

			if (doLog){
				if(result){ log(Tag::name(), LogEvent::accept, src, result->next); }
				else{ log(Tag::name(), LogEvent::reject, src, src); }
			}

			return result;
		}
	}

	// to be called from the outside to start the parsing process
	auto parse(const auto& source) const {
		DefaultContext ctx;
		return parse(source, ctx);
	}

	template <typename TCtx>
	auto parse(const auto& source, TCtx& context) const {
		auto result = parseOn(wrapSource(source), context);
		return unwrap(result);
	}
};

template <typename Tag=ANONYMOUS>
auto parser(auto fn){
	return Parser<Tag, decltype(fn)>(fn);
}

template<typename T>
concept DerivedFromParser = requires {typename T::parse_fn_type;}
	&& std::derived_from<T, Parser<typename T::TTag, typename T::parse_fn_type>>;

template <Tag tag, DerivedFromParser P>
auto tagResult(P child){
	auto parseFn = [child]<Source TSource>
		(
			TSource src,
			auto& ctx
		) {
			auto result = child.parseOn(src, ctx);
			return (result) ?
				makeMaybeMatch(
					makeTagged<tag>(result->value),
					result->next
					)
				: fail;
		};
	return parser<TAGGER>(parseFn);
}

}
