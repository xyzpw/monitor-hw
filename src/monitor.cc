#include "monitor.hpp"
#include "hardware_info.hpp"
#include "utils.hpp"
#include <iostream>
#include <iomanip>
#include <format>
#include <string>
#include <sstream>
#include <algorithm>

MemoryInfo meminfo;
SwapInfo swapinfo;
CpuInfo cpu_info;

float peak_cpu_usage = 0;

using std::format;
using std::string;
using std::stringstream;

/*
 * create progress bar
 * @f: progress
 * @peak: peak progress over time
 * @colored: true to use colors
 *
 * return: ascii progress bar
 */
string progress_bar(float f, float peak = 0, bool colored = false);

void add_memory_info(stringstream &stream, const MonitorConfig &mon)
{
	auto readable = [&](const std::string &label, float kib) {
		return format("{} {}", label, format_readable_storage(kib));
	};

	float usage = meminfo.usage_ratio();
	float peak_usage = meminfo.peak_usage_ratio();

	stream << "Memory " << progress_bar(usage, peak_usage, mon.color)
	       << readable("\n  total:     ", meminfo.total)
	       << readable("\n  used:      ", meminfo.used)
	       << readable("\n  free:      ", meminfo.free)
	       << readable("\n  cached:    ", meminfo.cached)
	       << readable("\n  available: ", meminfo.available)
	       << "\n";
}

void add_swap_info(stringstream &stream)
{
	for (const auto &s : swapinfo.swaps) {
		stream << "Swap (" << s.filename << ")"
		       << "\n  size: " << format_readable_storage(s.size)
		       << "\n  used: " << format_readable_storage(s.used)
		       << "\n";
	}
}

void add_device_info(const HwmonDevice &device, stringstream &stream)
{
	stream << device.name << ":\n";

	for (const auto &item : device.data) {
		stringstream ss;
		ss << "  " << std::left
		   << std::setw(16) << (item.label + ":")
		   << std::right << format_readable(item.value, item.unit)
		   << "\n";

		stream << ss.str();
	}
}

void add_cpu_info(stringstream &ss, const MonitorConfig &mon)
{
	for (const auto &st : cpu_info.stats) {
		float usage = st.usage();

		if (st.name == "cpu") {
			if (usage > peak_cpu_usage)
				peak_cpu_usage = usage;

			ss << "cpu "
			   << progress_bar(usage, peak_cpu_usage, mon.color)
			   << "\n";

			continue;
		} else if (!mon.all_cpu) {
			break;
		}

		ss << "  " << std::left
		   << std::setw(8) << st.name
		   << std::right << format("{:.0f}%", st.usage() * 100)
		   << "\n";
	}
}

void start_monitor(const MonitorConfig &options)
{
	const auto &device_names = options.device_names;

	const bool has_devices = !device_names.empty();
	bool should_save = false;

	/* get permission to save file */
	if (!options.save_file.empty()) {
		string s = format("save output to file '{}'",
				  options.save_file);
		should_save = prompt_permission(s);
	}

	stringstream stream;

	auto memory_fn = [&]() {
		if (!options.memory)
			return;

		get_memory_info(meminfo);
		add_memory_info(stream, options);
	};

	auto swap_fn = [&]() {
		if (!options.swap)
			return;

		get_swap_info(swapinfo);
		add_swap_info(stream);
	};

	auto cpu_fn = [&]() {
		if ((!options.cpu && !options.all_cpu) || !options.watch)
			return;

		get_cpu_info(cpu_info);
		add_cpu_info(stream, options);
	};

	auto device_fn = [&]() {
		if (!has_devices && !options.all_devices)
			return;

		auto devices = options.all_devices
			? get_devices()
			: get_devices(device_names);

		for (auto &dev : devices) {
			get_sensor_info(dev);
			add_device_info(dev, stream);
		}
	};

	/*
	 * call the necessary functions to update info and store into the stream
	 */
	auto update_stream = [&]() {
		memory_fn();
		swap_fn();
		cpu_fn();
		device_fn();
	};

	auto save = [&]() {
		writefile(options.save_file, stream.str());
	};

	update_stream();
	if (should_save) {
		save();
	}

	std::cout << stream.str();

	if (!options.watch)
		return;

	int str_rows = count_chars(stream.str(), '\n');
	string refresh_str = "";
	for (int i = 0; i < str_rows; ++i) {
		/* cursor up 1, clear line, carriage return */
		refresh_str += "\x1b[1A\x1b[2K\r";
	}

	while (options.watch) {
		static int interval = options.watch_interval * 1000;
		sleep_for(interval);

		stream.str("");
		update_stream();

		if (should_save) {
			save();
		}

		std::cout << refresh_str << stream.str();
	}
}

void add_device_info(const HwmonDevice &device)
{
	std::cout << device.name << ":\n";

	for (const auto &item : device.data) {
		string val = format_readable(item.value, item.unit);

		std::stringstream ss;
		ss << "  " << std::left << std::setw(16)
		   << (item.label + ":") << std::right << val << "\n";

		std::cout << ss.str();
	}
}

void show_all_device_names()
{
	auto devices = get_devices();

	for (const auto &d : devices) {
		std::cout << d.name << "\n";
	}
}

string progress_bar(float f, float peak, bool colored)
{
	static constexpr int len = 40;

	int filling_len = f * len;
	int peak_index = std::clamp((int)(peak * len), 0, len - 1);

	string bar(len, '-');
	std::fill_n(bar.begin(), filling_len, '#');

	if (peak_index > filling_len)
		bar[peak_index] = '|';

	// add color to bar
	if (colored) {
		int r = f * 255;
		int g = 255 - r;
		bar.insert(0, ansi_rgb(r, g, 0));
		int tmp = bar.find_first_of('-');
		bar.insert(tmp, "\x1b[0m");
	}

	return format("[{}] {:.0f}% (peak {:.0f}%)", bar, f * 100, peak * 100);
}
