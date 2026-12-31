
#pragma once

#include "action.h"
#include "valuetree.h"
#include "repetition.h"

namespace ometa {

auto constant = [](auto value) {
	return action([value](auto, auto&) {
		return value;
	});
};

template <size_t i>
auto select = action([](auto value, auto&) {
	return pick<i>(value);
});

template <typename T>
inline auto concatImpl(T value) {
	if constexpr (TreeType<T>) {
		return concatImpl(value.left)
			+ concatImpl(value.right);
	}
	else if constexpr (RepetitionValueType<T>) {
		using TReturn = decltype(concatImpl(value[0]));
		TReturn temp{};
		for(auto item:value){
			temp = temp + concatImpl(item);
		}
		return temp;
	}
	else if constexpr (OptionalType<T>) {
		using V = typename T::value_type;
		return concatImpl(value ? *value : V{});
	}
	else {
		return value;
	}
};

auto concat = action([]<typename T>(T value, auto&) {
	return concatImpl<T>(value);
});

auto insert = action([](auto value, auto&) {
	return epsilon() >= constant(value);
});

inline auto lfold(auto combine) {
	return action([combine](auto value, auto&) {

		auto temp = value.template pick<0>();
		auto steps = value.template pick<1>();

		for (auto step: steps) {
			auto op = step.template pick<0>();
			auto next = step.template pick<1>();
			temp = combine(temp, op, next);
		}

		return temp;
	});
};

inline auto rfold(auto combine) {
	return action([combine](auto value, auto&) {

		auto steps = value.template pick<1>();
		if (steps.size() == 0) {
			return value.template pick<0>();
		}
		auto op = steps.back().template pick<0>();
		auto temp = steps.back().template pick<1>();

		bool first = true;
		for (auto step: steps | std::views::reverse) {
			if (first) { first = false; continue; }
			auto prev = step.template pick<1>();
			temp = combine(prev, op, temp);
			op = step.template pick<0>();
		}
		auto prev = value.template pick<0>();
		temp = combine(prev, op, temp);

		return temp;
	});
};

}
