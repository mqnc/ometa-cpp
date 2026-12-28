#pragma once

#include <ostream>
#include <optional>
#include <ranges>
#include <variant>

#include "source.h"
#include "empty.h"
#include "tag.h"

namespace ometa {

template <typename TValue, Source TSource>
struct IntermediateMatch {
	TValue value;
	TSource after;
};

template <typename TPos>
struct ErrorInfo {
	std::string message;
	TPos position;
};

inline const auto noMatch = std::nullopt;
inline const auto noError = std::nullopt;

template <typename TValue_, Source TSource>
struct IntermediateResult{
	using TSourceIterator = std::ranges::iterator_t<TSource>;
	using TValue = TValue_;

	std::optional<IntermediateMatch<TValue, TSource>> match;
	std::optional<ErrorInfo<TSourceIterator>> errorInfo;
	
	IntermediateResult(std::optional<IntermediateMatch<TValue, TSource>> match, std::optional<ErrorInfo<TSourceIterator>> errorInfo):
		match{match}, errorInfo{errorInfo} {}
		
	IntermediateResult(std::optional<IntermediateMatch<TValue, TSource>> match):
		match{match}, errorInfo{noError} {}

	IntermediateResult(std::optional<ErrorInfo<TSourceIterator>> errorInfo):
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
IntermediateResult<TValue, TSource> match(TValue value, TSource after){
	return IntermediateResult<TValue, TSource>(IntermediateMatch<TValue, TSource>{value, after}, noError);
}

template <typename TValue, typename TSource, typename TPos>
IntermediateResult<TValue, TSource> match(TValue value, TSource after, std::optional<ErrorInfo<TPos>> errorInfo){
	return IntermediateResult<TValue, TSource>(IntermediateMatch<TValue, TSource>{value, after}, errorInfo);
}

template <typename TPos>
std::optional<ErrorInfo<TPos>> error(const std::string& message, TPos position){
	return ErrorInfo<TPos>{message,  position};
}

template <typename TPos>
std::optional<ErrorInfo<TPos>> combineErrors(std::optional<ErrorInfo<TPos>> error1, std::optional<ErrorInfo<TPos>> error2){
	if(!error1.has_value()){return error2;}
	if(!error2.has_value()){return error1;}
	if(error1->position > error2->position){return error1;}
	if(error2->position > error1->position){return error2;}
	return ErrorInfo<TPos>{error1->message + " or " + error2->message, error1->position};
}

template <typename TValue>
struct Match{
	TValue value;
	std::ptrdiff_t consumed;
};

template <typename TValue>
class Result{
public:
	const std::variant<Match<TValue>, ErrorInfo<std::ptrdiff_t>> data;

	bool isMatch() const {return std::holds_alternative<Match<TValue>>(data);}
	const TValue& getValue() const {return std::get<Match<TValue>>(data).value;}
	std::ptrdiff_t getComsumed() const {return std::get<Match<TValue>>(data).consumed;}
	const std::string& getErrorMessage() const {return std::get<ErrorInfo<std::ptrdiff_t>>(data).message;}
	std::ptrdiff_t getErrorPosition() const {return std::get<ErrorInfo<std::ptrdiff_t>>(data).position;}

	operator bool() const { return isMatch(); }
};

struct LineColumn{
	size_t line;
	size_t column;
	size_t lineStartPosition;
};

template <typename TSource>
inline LineColumn findLineColumn(TSource src, size_t position) {

	auto it = src.begin();
	size_t cursor = 0;
	LineColumn result{1, 1, 1};

	while(cursor < position && it != src.end()) {

		auto next = std::next(it);
		bool newLine =
			*it == '\n'
			|| (*it == '\r' && (next == src.end() || *next != '\n'));

		++it;
		++cursor;

		if(newLine){
			++result.line;
			result.column = 1;
			result.lineStartPosition = cursor;
		}
		else{
			result.column++;
		}

	}
	return result;
}

}
