# monitorhw
Small Linux tool for monitoring hardware sensors, memory, and swap usage.

![](https://img.shields.io/github/downloads/xyzpw/monitor-hw/total)

## Installation
Use `make` command in repo directory after cloning:
```bash
$ make
```

### Prerequisites
- boost [https://www.boost.org/doc/user-guide/getting-started.html]
- c++20

## Usage
Use `--help` option to see usage.

Simplest usage is memory:
```bash
$ ./monitorhw -m
```

To continuously update the output, use `-w`:
```bash
$ ./monitorhw -m -w 1
```
The value after `-w` is how often (in seconds) the value will update.

To colorize the usage progress bar, use `--color`.
