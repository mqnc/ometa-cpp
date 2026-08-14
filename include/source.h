#pragma once

#include <ranges>
#include <string_view>
#include <algorithm>
#include <ostream>
#include <cassert>

namespace ometa {

using std::ranges::forward_range;

template <forward_range TData>
class Source {
public:

	using data_type = TData;
	using iterator_type = decltype(std::ranges::cbegin(std::declval<TData&>()));
	using sentinel_type = decltype(std::ranges::cend(std::declval<TData&>()));

	const iterator_type start;
	iterator_type cursor;
	const sentinel_type end;
	size_t position;

	Source() = default;

	Source(const Source& other) = default;

	Source(const TData& src):
		start(std::ranges::cbegin(src)),
		cursor(std::ranges::cbegin(src)),
		end(std::ranges::cend(src)),
		position(0)
	{}

	Source(iterator_type start, iterator_type cursor, sentinel_type end, size_t position):
		start(start),
		cursor(cursor),
		end(end),
		position(position)
	{}

	Source& operator=(const Source& other) {
		assert(start == other.start);
		// assert(end == other.end); // TODO
		cursor = other.cursor;
		position = other.position;
		return *this;
	}

	void advance(){
		cursor++;
		position++;
	}

	auto next() { return Source(
		start,
		std::next(cursor),
		end,
		position + 1
	); }

	auto remaining() const {
		return std::ranges::subrange(cursor, end);
	}
};

Source(const char*)->Source<std::string_view>;
Source(const std::string&)->Source<std::string_view>;

}