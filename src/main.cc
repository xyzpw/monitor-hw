#include "monitor.hpp"
#include "args.hpp"

int main(int argc, char *argv[])
{
	MonitorConfig options = parse_args(argc, argv);

	if (options.help) {
		show_help();
		return 0;
	}

	if (options.list_devices) {
		show_all_device_names();
		return 0;
	}

	start_monitor(options);
	return 0;
}
