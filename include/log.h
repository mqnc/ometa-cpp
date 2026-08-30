#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include "source.h"

namespace ometa {

size_t logIndent = 0;
const char* red = "\x1b[91m";
const char* green = "\x1b[92m";
const char* yellow = "\x1b[93m";
const char* blue = "\x1b[94m";
const char* magenta = "\x1b[95m";
const char* cyan = "\x1b[96m";
const char* reset = "\x1b[0m";

enum class LogEvent {
	enter, accept, reject
};

template <Source TSource>
void log(
	std::string_view name,
	LogEvent event,
	const std::string& errorMessage,
	TSource src,
	TSource next
) {
	
	if (event == LogEvent::accept || event == LogEvent::reject) {
		logIndent--;
	}

	for (size_t i = 0; i < logIndent; i++) { std::cout << blue << "| "; }
	if (name.size() > 0 && name[0] == '('){std::cout << blue << name;}
	else{std::cout << magenta << name;}
	switch (event) {
		case LogEvent::enter: std::cout << yellow << "[?] ›"; break;
		case LogEvent::accept: std::cout << green << "[√] »"; break;
		case LogEvent::reject: std::cout << red << "[X] ›"; break;
	}
	std::cout << reset;

	auto printFirstChar = [&event, &next](const auto& src) {
		if (event == LogEvent::accept && src.begin() == next.begin()) {
			std::cout << green << "«" << reset;
		}
		if (!src.empty()) {
			std::stringstream ss;
			ss << src.front();
			if (ss.str() == " ") {
				std::cout << blue << "·" << reset;
			}
			else if (ss.str() == "\t") {
				std::cout << blue << "→" << reset;
			}
			else if (ss.str() == "\n") {
				std::cout << blue << "↲" << reset;
			}
			else {
				std::cout << ss.str();
			}
			return true;
		}
		else {
			std::cout << blue << "␃" << reset;
			return false;
		}
	};

	size_t i = 0;
	while (printFirstChar(src) && i < 30) {
		src = src.next();
		i++;
	}

	std::cout << " " << red << errorMessage << reset << "\n";

	if (event == LogEvent::enter) { logIndent++; }
}

}
