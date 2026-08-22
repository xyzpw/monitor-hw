#pragma once

#include <string>
#include <string_view>
#include <vector>

const std::string_view PROGRAM_NAME = "monitorhw";

enum class Unit {
	None,
	MilliCelcius,
	Fahrenheit,
	Millivolt,
	RPM,
	MicroWatt,
	Hertz,
	Amp,
	Joule,
	Byte,
	Percent,
};

struct MonitorConfig {
	bool help = false;
	bool memory = false;
	bool swap = false;
	bool cpu = false;
	bool all_cpu = false;
	bool all_devices = false;
	bool list_devices = false;
	bool color = false;

	std::vector<std::string> device_names;

	bool watch = false;
	float watch_interval = 1;

	std::string save_file = "";
};

struct AmdgpuExtraSensor {
	std::string location;
	std::string label;
	Unit unit;
};


constexpr double KIB_TO_BYTES = 1024.0;
constexpr double KIB_TO_MIB = 1.0 / 1024.0;
constexpr double KIB_TO_GIB = 1.0 / (1024.0 * 1024.0);

const std::string CELSIUS_SYMBOL = "\u00b0C";
const std::string MILLIVOLT_SYMBOL = "mV";
const std::string VOLT_SYMBOL = "V";
const std::string WATT_SYMBOL = "W";
const std::string MEGAHERTZ_SYMBOL = "MHz";
const std::string GIGAHERTZ_SYMBOL = "GHz";

const std::string HWMON_PATH = "/sys/class/hwmon/";
const AmdgpuExtraSensor HWMON_AMDGPU_DEVICE_PATHS[] = {
	{"device/mem_info_vram_total", "VRAM total", Unit::Byte},
	{"device/mem_info_vram_used", "VRAM used", Unit::Byte},
	{"device/gpu_busy_percent", "gpu busy", Unit::Percent},
	{"device/mem_busy_percent", "mem busy", Unit::Percent},
};
