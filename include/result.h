#pragma once

#include <ostream>
#include <optional>
#include <ranges>
#include <cassert>

#include "source.h"
#include "empty.h"
#include "tag.h"

namespace ometa {

template <typename TValue, Source TSource>
struct Match {
	TValue value;
	TSource after;
};

template <typename TIter>
struct ErrorInfo {
	std::string message;
	TIter position;
};

inline const auto noMatch = std::nullopt;
inline const auto noError = std::nullopt;

template <typename TValue, Source TSource>
struct Result{
	using TSourceIterator = std::ranges::iterator_t<TSource>;

	std::optional<Match<TValue, TSource>> match;
	std::optional<ErrorInfo<TSourceIterator>> errorInfo;
	
	Result(std::optional<Match<TValue, TSource>> match, std::optional<ErrorInfo<TSourceIterator>> errorInfo):
		match{match}, errorInfo{errorInfo} {}
		
	Result(std::optional<Match<TValue, TSource>> match):
		match{match}, errorInfo{noError} {}

	Result(std::optional<ErrorInfo<TSourceIterator>> errorInfo):
		match{noMatch}, errorInfo{errorInfo} {}

	bool isMatch() const {return match.has_value();}
	bool hasError() const {return errorInfo.has_value();}
	const TValue& getValue() const {return match.value().value;}
	const TSource getAfter() const {return match.value().after;}
	const std::string& getErrorMessage() const {return errorInfo.value().message;}
	const TSourceIterator getErrorIterator() const {return errorInfo.value().position;}

	operator bool() const { return isMatch(); }
};

template <typename TValue, typename TSource>
Result<TValue, TSource> match(TValue value, TSource after){
	return Result<TValue, TSource>(Match<TValue, TSource>{value, after}, noError);
}

template <typename TValue, typename TSource, typename TIter>
Result<TValue, TSource> match(TValue value, TSource after, std::optional<ErrorInfo<TIter>> errorInfo){
	return Result<TValue, TSource>(Match<TValue, TSource>{value, after}, errorInfo);
}

template <typename TIter>
std::optional<ErrorInfo<TIter>> error(const std::string& message, TIter position){
	return ErrorInfo<TIter>{message,  position};
}

template <typename TIter>
std::optional<ErrorInfo<TIter>> combineErrors(std::optional<ErrorInfo<TIter>> error1, std::optional<ErrorInfo<TIter>> error2){
	if(!error1.has_value()){return error2;}
	if(!error2.has_value()){return error1;}
	if(error1->position > error2->position){return error1;}
	if(error2->position > error1->position){return error2;}
	return ErrorInfo<TIter>{error1->message + " or " + error2->message, error1->position};
}

template <Source TSource>
struct SourcePosition{
	size_t offset;
	size_t line;
	size_t column;
	std::ranges::iterator_t<TSource> lineStart;
};

template <Source TSource>
inline SourcePosition<TSource> findErrorPosition(TSource src, std::ranges::iterator_t<TSource> errorIterator) {

	SourcePosition<TSource> pos{0, 1, 1, src.begin()};
	auto it = src.begin();

	while(it != errorIterator && it != src.end()) {

		auto next = std::next(it);
		bool newLine =
			*it == '\n'
			|| (*it == '\r' && (next == src.end() || *next != '\n'));

		++it;
		++pos.offset;

		if(newLine){
			++pos.line;
			pos.column = 1;
			pos.lineStart = it;
		}
		else{
			pos.column++;
		}

	}
	assert(it == errorIterator);

	return pos;
}

}
