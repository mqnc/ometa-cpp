#pragma once

#include <ostream>
#include <optional>
#include <ranges>

#include "empty.h"
#include "tag.h"

namespace ometa {

template <typename TValue, forward_range S>
struct Match {
	TValue value;
	Source<S> next;
};

template <typename TValue, forward_range S>
using MaybeMatch = std::optional<Match<TValue, S>>;

inline const auto fail = std::nullopt;

template <typename T>
inline const auto fail_as = static_cast<T>(std::nullopt);

template <typename TValue, forward_range S>
inline MaybeMatch<TValue, S> makeMaybeMatch(TValue value, Source<S> next) {
	return Match<TValue, S> {
		value, next
	};
}

template <typename TValue, forward_range S>
inline std::optional<TValue> unwrap(MaybeMatch<TValue, S> match) {
	return match ?
		std::make_optional(match->value)
		: fail;
}

template <typename TValue, forward_range S>
std::ostream& operator<<(std::ostream& os, const Match<TValue, S> match) {
	os << "{" << match.value << "}";
	return os;
}

template <typename TValue, forward_range S>
std::ostream& operator<<(std::ostream& os, const MaybeMatch<TValue, S> mmatch) {
	if (mmatch) {
		os << "{?" << mmatch->value << "?}";
	}
	else {
		os << "{-fail-}";
	}
	return os;
}

}
