
#pragma once

#include <string>
#include <fstream>
#include <ranges>
#include <chrono>
#include <iostream>

namespace ometa {

inline std::string readFile(const std::string& filename) {
	std::ifstream ifs(filename);
	if (!ifs) {
		throw std::runtime_error(filename + " could not be read");
	}
	return std::string(
		(std::istreambuf_iterator<char>(ifs)),
		(std::istreambuf_iterator<char>()));
}

template <typename T>
inline void writeFile(const std::string& filename, const T& content) {
	std::ofstream ofs(filename);
	if (!ofs) {
		throw std::runtime_error(filename + " could not be written");
	}
	ofs << content;
}

template <typename F>
class Guard {
	F fn;

public:
	explicit Guard(F fn): fn {std::move(fn)} {}
	~Guard() {
		fn();
	}
};

template <typename F>
Guard(F) -> Guard<F>;

template <typename T>
concept Ostreamable = requires(std::ostream& os, T value) {
	os << value;
};

inline auto tic() {
	using std::chrono::high_resolution_clock;
	return high_resolution_clock::now();
}

inline double toc(auto tstart){
	using std::chrono::high_resolution_clock;
	using std::chrono::duration;
	auto t = high_resolution_clock::now();
	duration<double, std::milli> ms_double = t - tstart;
	std::cout << ms_double.count() << "ms\n";
	return ms_double.count()/1000.0;
}

}
