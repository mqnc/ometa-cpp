#pragma once

#include "parser.h"
#include "utils.h"

namespace ometa {

DECL_DEBUG_TAG(LOGGER, "(logger)", false);

template <DerivedFromParser T>
auto logger(std::string level, T child);

template <typename F>
class LoggerWrapper: public ParserWrapper<LOGGER, F>{
public:
	using ParserWrapper<LOGGER, F>::ParserWrapper;

	auto withChild(auto child) const{
		return logger(this->parseFn.lvl, child);
	}
};

template <DerivedFromParser T>
class LoggerFn {

	int setNextLogThreshold = -1;
	int setRuleLogThreshold = -1;
	int setParserLogThreshold = -1;

public:
	const std::string lvl;
	const T child;

	LoggerFn(std::string level, T parser):
		lvl{level},
		child{parser}
	{
		for (size_t i = 0; i < level.size(); ++i) {
			int value = static_cast<int>(level[i] - '0');
			switch (i) {
				case 0: setNextLogThreshold = value; break;
				case 1: setRuleLogThreshold = value; break;
				case 2: setParserLogThreshold = value; break;
			}
		}
	};
	
	auto operator()(auto src, auto& ctx) const {
		
		if constexpr (DerivedFromDefaultContext<decltype(ctx)>){
			int restoreRuleLogThreshold = ctx.ruleLogThreshold;
			int restoreParserLogThreshold = ctx.parserLogThreshold;

			if(setNextLogThreshold != -1){ctx.nextLogThreshold = setNextLogThreshold;}
			if(setRuleLogThreshold != -1){ctx.ruleLogThreshold = setRuleLogThreshold;}
			if(setParserLogThreshold != -1){ctx.parserLogThreshold = setParserLogThreshold;}

			Guard guard{[&](){
				ctx.parserLogThreshold = restoreParserLogThreshold;
				ctx.ruleLogThreshold = restoreRuleLogThreshold;
			}};

			return child.parseOn(src, ctx);
		}
		else{
			return child.parseOn(src, ctx);
		}
	}
};

template <DerivedFromParser T>
auto logger(std::string level, T child) {
	return LoggerWrapper<decltype(LoggerFn(level, child))>(LoggerFn(level, child));
}

}
