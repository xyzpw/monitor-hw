#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include "constants.hpp"

struct MemoryInfo {
	float total;
	float used;
	float free;
	float cached;
	float available;

	float peak_used = 0;

	/*
	 * compute usage ratio
	 */
	float usage_ratio() const
	{
		return used / total;
	}

	/*
	 * compute peak usage ratio
	 */
	float peak_usage_ratio() const
	{
		return peak_used / total;
	}
};

struct SwapInfo {
	struct Swap {
		std::string filename;
		float size;
		float used;
	};

	std::vector<Swap> swaps;
};

struct CpuInfo {
	struct Stat {
		std::string name;

		long total = 0, total_prev = 0;
		long busy = 0, busy_prev = 0;

		long delta_total() const {return total - total_prev;}
		long delta_busy() const {return busy - busy_prev;}

		float usage() const
		{
			float dt = delta_total();
			float db = delta_busy();

			if (dt == 0 || db == 0)
				return 0;

			return db / dt;
		}
	};

	std::vector<Stat> stats;
};

enum class SensorAttr {
	None,
	Label,
	Input,
	Max,
	Crit,
};

struct SensorData {
	std::string path;
	std::string label;
	uint64_t value;
	Unit unit = Unit::None;
};

struct HwmonDevice {
	std::string name;
	std::vector<SensorData> data;
};

void get_memory_info(MemoryInfo &info);

void get_swap_info(SwapInfo &info);

void get_cpu_info(CpuInfo&);

/*
 * read hwmon values and populate the device struct
 */
void get_sensor_info(HwmonDevice &s);

/*
 * get hwmon devices
 */
std::vector<HwmonDevice> get_devices();

/*
 * get hwmon devices by name
 */
std::vector<HwmonDevice> get_devices(std::vector<std::string> names);
