#include "hardware_info.hpp"
#include "utils.hpp"
#include <fstream>
#include <string>
#include <format>
#include <filesystem>
#include <unistd.h>
#include <utility>
#include <boost/algorithm/string.hpp>
#include <boost/algorithm/algorithm.hpp>

using std::string;
using std::stof;
using std::sscanf;

void validate_gpu_path();
std::vector<SensorData> get_amdgpu_device_data(const string &hwmon_path);
Unit detect_unit(const string &base_name);

void get_memory_info(MemoryInfo &info)
{
	std::ifstream meminfo("/proc/meminfo");

	if (!meminfo.is_open())
		return;

	string key, value, unit;

	while (meminfo >> key >> value >> unit) {
		float *val_ptr = nullptr;

		if (key == "MemTotal:") {
			val_ptr = &info.total;
		} else if (key == "MemFree:") {
			val_ptr = &info.free;
		} else if (key == "MemAvailable:") {
			val_ptr = &info.available;
		} else if (key == "Cached:") {
			val_ptr = &info.cached;
		}

		if (val_ptr) {
			*val_ptr = stof(value);
		}
	}

	info.used = info.total - info.available;

	/* track peak */
	if (info.used > info.peak_used) {
		info.peak_used = info.used;
	}
}

void get_swap_info(SwapInfo &info)
{
	std::ifstream file("/proc/swaps");

	if (!file.is_open())
		return;

	string ln;

	info.swaps.clear();
	std::getline(file, ln); // skip first line

	while (std::getline(file, ln)) {
		SwapInfo::Swap swap;

		char name[256], type[64];
		long size = 0, used = 0, priority = 0;

		int tmp = sscanf(ln.c_str(), "%255s %63s %ld %ld %ld", name, type, &size, &used, &priority);
		if (tmp != 5)
			continue;

		swap.filename = name;
		swap.size = size;
		swap.used = used;

		info.swaps.push_back(std::move(swap));
	}
}

void get_cpu_info(CpuInfo &info)
{
	std::ifstream file("/proc/stat");
	if (!file)
		return;

	std::vector<CpuInfo::Stat> results;

	string ln;
	while (std::getline(file, ln)) {
		if (!ln.starts_with("cpu"))
			break;

		CpuInfo::Stat stat;
		long user, ni, sys, idle, wait, irq, softirq, steal;
		std::istringstream iss(ln);

		iss >> stat.name >> user >> ni >> sys >> idle >> wait
		     >> irq >> softirq >> steal;
		stat.total = user + ni + sys + idle + wait + irq + softirq +
			     steal;
		stat.busy = stat.total - (idle + wait);

		results.push_back(stat);
	}

	/* get previous values */
	int count = std::min(results.size(), info.stats.size());
	for (int i = 0; i < count; ++i) {
		results[i].total_prev = info.stats[i].total;
		results[i].busy_prev = info.stats[i].busy;
	}

	info.stats = std::move(results);
}

void get_sensor_info(HwmonDevice &s)
{
	for (auto &it : s.data) {
		it.value = readfile<uint64_t>(it.path);
	}
}

std::vector<HwmonDevice> get_devices()
{
	namespace fs = std::filesystem;
	using boost::algorithm::trim;

	std::vector<HwmonDevice> results;
	fs::directory_iterator iter(HWMON_PATH);

	/* iterate hwmon directories */
	for (const auto &hwmon_it : fs::directory_iterator(HWMON_PATH)) {
		if (!hwmon_it.is_directory())
			continue;

		string hwmon_path = hwmon_it.path().string();
		validate_trailing_slash(hwmon_path);

		HwmonDevice device;
		device.name = readfile(std::format("{}name", hwmon_path));
		trim(device.name);

		for (const auto &it : fs::directory_iterator(hwmon_path)) {
			if (it.is_directory())
				continue;

			string filename = it.path().filename().string();

			if (!filename.ends_with("_input"))
				continue;

			SensorData data;
			data.path = std::format("{}{}", hwmon_path, filename);

			int base_endpos = filename.find("_input");
			string base_name = filename.substr(0, base_endpos);

			string label_path = std::format("{}{}_label",
							hwmon_path,
							base_name);

			if (file_exists(label_path))
				data.label = readfile(label_path);
			else
				data.label = base_name;

			trim(data.label);

			/* find unit */
			data.unit = detect_unit(base_name);

			device.data.push_back(data);
		}

		/* additional info from device */
		if (device.name == "amdgpu") {
			auto extra = get_amdgpu_device_data(hwmon_path);
			device.data.insert(device.data.end(),
					   extra.begin(), extra.end());
		}

		results.push_back(device);
	}

	return results;
}

std::vector<SensorData> get_amdgpu_device_data(const string &hwmon_path)
{
	std::vector<SensorData> results;

	for (const auto &[location, label, unit] : HWMON_AMDGPU_DEVICE_PATHS) {
		string path = hwmon_path + location;

		if (!file_exists(path))
			continue;

		SensorData data;
		data.path = path;
		data.label = label;
		data.unit = unit;

		results.push_back(data);
	}

	return results;
}

std::vector<HwmonDevice> get_devices(std::vector<string> names)
{
	auto devices = get_devices();

	auto fn = [&](HwmonDevice &a) {
		return std::count(names.begin(), names.end(), a.name) == 0;
	};

	auto it = std::remove_if(devices.begin(), devices.end(), fn);
	devices.erase(it, devices.end());

	return devices;
}

Unit detect_unit(const string &base_name)
{
	if (base_name.starts_with("temp"))
		return Unit::MilliCelcius;
	if (base_name.starts_with("fan"))
		return Unit::RPM;
	if (base_name.starts_with("in"))
		return Unit::Millivolt;
	if (base_name.starts_with("power"))
		return Unit::MicroWatt;
	if (base_name.starts_with("freq"))
		return Unit::Hertz;

	return Unit::None;
}
