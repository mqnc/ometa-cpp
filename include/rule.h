#pragma once

#include "wrapper.h"
#include "log.h"

namespace ometa{

template <typename Tag, DerivedFromParser T>
inline auto rule(T body);

template <typename Tag, typename F>
class RuleWrapper: public ParserWrapper<Tag, F>{
public:
	using ParserWrapper<Tag, F>::ParserWrapper;

	auto withChild(auto child) const {
		return rule<Tag>(child);
	}
};

template <typename Tag, DerivedFromParser T>
class RuleWrapperFn {
public:
	T child;
	RuleWrapperFn(T parser):child{parser}{};
	auto operator()(auto src, auto& ctx) const {
		auto childResult = child.parseOn(src, ctx);
		using ResultType = decltype(childResult);

		if (childResult.hasError() && childResult.getErrorIterator() > src.begin()){
			return childResult;
		}
		else if (childResult.hasError() && childResult.getErrorIterator() == src.begin()){
			return ResultType{
				childResult.match,
				error(std::string("expected ") + std::string(Tag::name()), src.begin())
			};
		}
		else {
			return childResult.isMatch()
				? ResultType{childResult.match}
				: error(std::string("expected ") + std::string(Tag::name()), src.begin());
		}
	}
};

template <typename Tag, DerivedFromParser T>
inline auto rule(T body) {
	return RuleWrapper<Tag, RuleWrapperFn<Tag, T>>(RuleWrapperFn<Tag, T>(body));
}

}
