#include "utils.hpp"
#include "constants.hpp"
#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <cmath>
#include <format>
#include <array>

using std::string;
using std::format;

bool file_exists(const string &path)
{
	using namespace std::filesystem;

	return exists(path) && !is_directory(path);
}

bool directory_exists(const string &path)
{
	using namespace std::filesystem;

	return exists(path) && is_directory(path);
}

void writefile(const string &path, const string &contents)
{
	std::ofstream file(path);
	file << contents;
	file.close();
}

void validate_trailing_slash(string &s)
{
	if (!s.empty() && !s.ends_with("/")) {
		s.push_back('/');
	}
}

void sleep_for(int ms)
{
	using std::chrono::milliseconds;

	std::this_thread::sleep_for(milliseconds(ms));
}

string format_readable_storage(float kib)
{
	static constexpr std::array<std::string, 4> units = {
		"B", "Ki", "Mi", "Gi"
	};
	static constexpr int max_index = units.size() - 1;

	int index = 0;
	unsigned int prec = 1;
	double value = 1024.0 * kib; // bytes

	while (value > 1024 && index < max_index) {
		value /= 1024.0;
		index++;
	}

	if (index == 0) {
		prec = 0;
		value = (int)value;
	}

	return std::format("{:.{}f}{}", value, prec, units[index]);
}

string format_readable(float f, const Unit &unit)
{
	auto scale_milli = [](float f) {
		return f >= 1000
			? std::floor(f * 0.01f) * 0.01f
			: std::floor(f);
	};

	auto scale_hz = [](float f) {
		return f >= 1e+9
			? std::floor(f * 1e-7f) * 0.01f
			: std::floor(f * 1e-6f);
	};

	std::stringstream ss;

	switch (unit) {
	case Unit::MilliCelcius:
		return format("{:.1f} {}", f * 0.001f, CELSIUS_SYMBOL);
	case Unit::RPM:
		return format("{} RPM", f);
	case Unit::Millivolt:
		return format("{:.{}f} {}",
			      scale_milli(f),
			      f >= 1000 ? 2 : 0,
			      f >= 1000 ? VOLT_SYMBOL : MILLIVOLT_SYMBOL);
	case Unit::MicroWatt:
		return format("{:.2f} {}", std::floor(f * 1e-5f) * 0.1f,
			      WATT_SYMBOL);
	case Unit::Hertz:
		return format("{:.{}f} {}",
			      scale_hz(f),
			      f >= 1e+9 ? 2 : 0,
			      f >= 1e+9 ? GIGAHERTZ_SYMBOL : MEGAHERTZ_SYMBOL);
	case Unit::Byte:
		return format_readable_storage(f / 1024);
	case Unit::Percent:
		return format("{}%", f);
	default:
		return format("{}", f);
	}
}

int count_chars(const string &s, char c)
{
	int count = 0;

	for (const auto &_c : s) {
		if (_c == c)
			count++;
	}

	return count;
}

bool prompt_permission(const string &label)
{
	std::cout << label << " [Y/n] ";

	string s;
	std::getline(std::cin, s);

	return s.starts_with('y') || s.starts_with('Y');
}

string ansi_rgb(short r, short g, short b)
{
	return format("\x1b[38;2;{};{};{}m", r, g, b);
}
