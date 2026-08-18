#pragma once

#include <ranges>
#include <iterator>
#include <string_view>

namespace ometa{

using std::ranges::forward_range;

template <typename I>
struct Counter{
	I it;
	std::ptrdiff_t pos = 0;
	
	using value_type = typename I::value_type;
	using difference_type = std::ptrdiff_t;
	
	auto operator*() const { return *it; }
	Counter& operator++() { ++it; ++pos; return *this; }
	Counter operator++(int) { auto tmp = *this; ++*this; return tmp; }
	friend bool operator==(Counter c, auto other) { return c.it == other; }
	friend bool operator>(Counter c1, Counter c2) { return c1.pos > c2.pos; }
	friend bool operator<(Counter c1, Counter c2) { return c1.pos < c2.pos; }
	friend bool operator>=(Counter c1, Counter c2) { return c1.pos >= c2.pos; }
	friend bool operator<=(Counter c1, Counter c2) { return c1.pos <= c2.pos; }
	friend std::ptrdiff_t operator-(Counter c1, Counter c2) { return c1.pos - c2.pos; }
};

template <std::input_or_output_iterator I>
auto makeCounting(I it) {
	if constexpr (
		std::totally_ordered<I> &&
		std::sized_sentinel_for<I, I>
	) {
		return it;
	} else {
		return Counter<I>{it};
	}
}

template <typename T>
struct is_source : std::false_type {};

template <typename I, typename S, std::ranges::subrange_kind K>
struct is_source<std::ranges::subrange<I, S, K>> : std::true_type {};

template <typename T>
concept Source = is_source<std::remove_cvref_t<T>>::value;

template <typename S>
auto wrapSource(const S& rawSource){
	if constexpr(std::convertible_to<const S&, std::string_view>){
		auto sv = std::string_view(rawSource);
		return std::ranges::subrange(
			std::cbegin(sv),
			std::cend(sv)
		);
	}
	else{
		return std::ranges::subrange(
			makeCounting(std::cbegin(rawSource)),
			std::cend(rawSource)
		);
	}
}

}
