#pragma once

#include <string>
#include <vector>
#include "constants.hpp"

struct UsageOption {
	std::string name;
	std::string long_name;
	std::string args;
	std::string description;
};

const UsageOption USAGE_MEMORY = {
	"m", "", "",
	"show memory"
};
const UsageOption USAGE_SWAP = {
	"s", "", "",
	"show memory swap"
};
const UsageOption USAGE_ALL_DEVICES = {
	"a", "", "", "show all devices"
};
const UsageOption USAGE_WATCH = {
	"w", "watch", "N",
	"watch and update every N seconds"
};
const UsageOption USAGE_LIST_DEVICES = {
	"", "list-devices", "",
	"list available devices"
};
const UsageOption USAGE_SAVE_FILE = {
	"", "save", "FILE_NAME",
	"save results to file"
};
const UsageOption USAGE_CPU = {
	"c", "cpu", "", "show cpu"
};
const UsageOption USAGE_COLOR = {
	"", "color", "", "display with colors"
};

inline std::vector<UsageOption> usage_options = {
	USAGE_ALL_DEVICES,
	USAGE_LIST_DEVICES,
	USAGE_MEMORY,
	USAGE_SAVE_FILE,
	USAGE_SWAP,
	USAGE_WATCH,
	USAGE_CPU,
	USAGE_COLOR,
};

void show_help();

MonitorConfig parse_args(int argc, char **argv);

void handle_args(int argc, char *argv[]);
