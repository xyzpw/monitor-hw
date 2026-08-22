#include "args.hpp"
#include "constants.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
#include <utility>
#include <format>

using std::string;

void show_help()
{
	auto sort_fn = [&](const UsageOption &a, const UsageOption &b) {
		const string *s = a.long_name.empty()
			? &a.name
			: &a.long_name;
		const string *s2 = b.long_name.empty()
			? &b.name
			: &b.long_name;

		return *s < *s2;
	};
	std::sort(usage_options.begin(), usage_options.end(), sort_fn);

	std::stringstream stream;
	stream << std::left;

	stream << "Usage: " << PROGRAM_NAME
	       << " [OPTION...] [DEVICE_NAME...]\n\n"
	       << "Options:\n";

	for (const auto &opt : usage_options) {
		std::stringstream ss;

		if (!opt.name.empty()) {
			ss << "-" << opt.name;
		}

		if (!opt.long_name.empty()) {
			if (!opt.name.empty()) {
				ss << ", ";
			}

			ss << "--" << opt.long_name;
		}

		if (!opt.args.empty()) {
			ss << " " << opt.args;
		}

		stream << "  "
		       << std::setw(20)
		       << ss.str() << opt.description << '\n';
	}

	std::cout << stream.str();
}

const UsageOption *find_opt(const string &s)
{
	for (const auto &opt : usage_options) {
		if (!opt.name.empty() && opt.name == s.c_str())
			return &opt;
		if (!opt.long_name.empty() && opt.long_name == s.c_str())
			return &opt;
	}

	return nullptr;
}

/*
 * get arg usage
 *
 * NOTE: any text after a short-name arg is considered a value
 *
 * return: arg key and value as pair
 */
std::pair<string, string> get_arg_value(const string &s)
{
	int length = s.length();

	if (length < 2)
		throw std::format("invalid arg {}", s);

	string key = "";
	string value = "";

	auto eq_pos = s.find_first_of('=');

	if (s.starts_with("--")) {
		key = s.substr(2, eq_pos - 2);
	} else if (s.starts_with('-')) {
		key = s[1];
	}

	if (eq_pos != string::npos) {
		value = s.substr(eq_pos + 1);
	} else if (key.length() == 1) {
		for (const char &c : s.substr(2)) {
			value.push_back(c);
		}
	}

	return std::make_pair(key, value);
}

MonitorConfig parse_args(int argc, char **argv)
{
	MonitorConfig options{};

	auto isopt = [&](const string &s, const UsageOption &o) {
		if (!o.name.empty() && s == o.name)
			return true;
		if (!o.long_name.empty() && s == o.long_name)
			return true;
		return false;
	};

	auto add_opt = [&](const char &c) {
		options.memory |= c == 'm';
		options.swap |= c == 's';
		options.cpu |= c == 'c';
		options.all_cpu |= c == 'C';
		options.all_devices |= c == 'a';
	};

	auto add_opt_val = [&](const string &k, const string &v) {
		if (isopt(k, USAGE_WATCH)) {
			options.watch_interval = std::stof(v);
			options.watch = true;
		}
		if (isopt(k, USAGE_LIST_DEVICES)) {
			options.list_devices = true;
		}
		if (isopt(k, USAGE_SAVE_FILE)) {
			if (v.find_first_of('/') != string::npos)
				return;

			options.save_file = v;
		}
		if (isopt(k, USAGE_CPU)) {
			options.cpu = true;
		}
		if (isopt(k, USAGE_COLOR)) {
			options.color = true;
		}
	};

	for (int i = 1; i < argc; ++i) {
		string val(argv[i]);
		bool is_last = i + 1 >= argc;

		if (val == "-h" || val == "--help") {
			options.help = true;
			break;
		}

		auto pair = get_arg_value(val);
		const UsageOption *opt = find_opt(pair.first);

		if (!opt) {
			options.device_names.push_back(val);
			continue;
		}

		bool is_longopt = pair.first.length() > 1;
		bool expects_value = !opt->args.empty();
		bool has_value = !pair.second.empty();

		/* add short options */
		if (!is_longopt) {
			string tmp = pair.first + pair.second;
			int tmplen = tmp.length();
			int tmpindex = 0;

			for (const char &c : tmp) {
				string s(1, c);
				const UsageOption *op = find_opt(s);

				if (!op)
					break;

				if (op->args.empty()) {
					add_opt(c);
				} else if (tmpindex + 1 < tmplen) {
					add_opt_val(s, tmp.substr(tmpindex + 1));
					break;
				} else if (!is_last) {
					add_opt_val(s, argv[i + 1]);
					i++;
					break;
				}

				tmpindex++;
			}
		}

		if (is_longopt) {
			if (expects_value && !has_value && !is_last) {
				pair.second = argv[i + 1];
				++i;
			}

			add_opt_val(pair.first, pair.second);
		}
	}

	return options;
}
