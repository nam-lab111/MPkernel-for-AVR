# MPkernel AVR

MPkernel is a compact AVR microkernel with preemptive round-robin scheduling.
It provides processes, IPC, SRAM allocation, a logical-handle VFS, and a
small POSIX-style API. Startup services can be enabled or disabled in EEPROM.

## Features

- Process scheduling, sleep, and termination
- IPC message queues and VFS driver requests
- GPIO and peripheral drivers addressed by logical handles
- UART shell for process, memory, log, and startup-service management

## Build

Check for the AVR compiler first:

```sh
avr-gcc --version
```

Only if it is missing on Debian/Ubuntu, install the toolchain:

```sh
sudo apt install gcc-avr avr-libc binutils-avr
```

Then build:

```sh
make                         # Default: ATmega32A
make MCU=atmega328p           # Select a target
make matrix                   # Build all supported targets
```

Targets: `atmega16`, `atmega32a`, `atmega328p`, `atmega2560`.
Output: `build/<mcu>/firmware.hex`.

## VFS Use

VFS handles are stable logical IDs, not hardware register addresses. Drivers
register a handle with `vfs_bind()`; clients send requests with `vfs_request()`.
See `include/vfs.h` for handles and commands.

Example: set PORTD pin 7 high (use `0` to set it low):

```c
#include "vfs.h"

bool sent = vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE,
                        VFS_GPIO_PIN(7), 1);
```

For GPIO, `arg1` is a pin mask and `arg2` is the output level. A `true` return
means the request was queued through IPC, not that the operation completed.
For reads, the driver replies with `VFS_CMD_REPLY`; response parameters are
driver-specific.

## Shell

On targets with the shell enabled, connect to UART at **38400 baud** and type
`help`. Useful commands include `ps`, `mem`, `dmesg`, `apps`, `enable <hex-id>`,
`disable <hex-id>`, `kill <pid>`, and `reboot`.

## No Shell
The file `app1.c` located in the `src/` directory allows for controlling the device without relying on the command line (note that the current command-line interface does not yet support hardware control commands). All instructions are provided within the `.c` file itself.
