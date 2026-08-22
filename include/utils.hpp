#pragma once

#include <string>
#include <sstream>
#include <fstream>
#include <format>
#include <type_traits>
#include "constants.hpp"

bool file_exists(const std::string &path);
bool directory_exists(const std::string &path);

void writefile(const std::string &path, const std::string &contents);

template<typename T = std::string>
T readfile(const std::string &path)
{
	static_assert(std::is_arithmetic_v<T> || std::is_same_v<std::string, T>);

	if (!file_exists(path)) {
		std::string tmp = std::format("readfile: path '{}' does not exist",
					 path);
		throw std::runtime_error(tmp);
	}

	std::ifstream file(path);

	if (!file.is_open())
		return T{};

	std::stringstream ss;
	ss << file.rdbuf();

	if constexpr (std::is_same_v<std::string, T>) {
		return ss.str();
	} else if constexpr (std::is_integral_v<T>) {
		return static_cast<T>(std::stoul(ss.str()));
	} else if constexpr (std::is_floating_point_v<T>) {
		return static_cast<T>(std::stold(ss.str()));
	}

	return T{};
}

/*
 * ensures the string ends with a forwardslash (/)
 */
void validate_trailing_slash(std::string &s);

void sleep_for(int ms);

std::string format_readable_storage(float kib);
std::string format_readable(float f, const Unit &unit);

/*
 * count number char occurences in a string
 */
int count_chars(const std::string &s, char c);

/*
 * prompt for permission
 * @label: message
 *
 * return: true if user says yes, otherwise false
 */
bool prompt_permission(const std::string &label);

/*
 * rgb color to ansi code
 */
std::string ansi_rgb(short r, short g, short b);
