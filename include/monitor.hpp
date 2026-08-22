#pragma once

#include "hardware_info.hpp"
#include "constants.hpp"

void show_memory_info();

void start_monitor(const MonitorConfig &options);

void show_device_info(const HwmonDevice&);
void show_gpu_info();

void show_all_device_names();
