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

On devices with the shell enabled, connect to the UART at a baud rate of **38400** and enter `help` to view detailed commands. `memstat` (also available as `mem`) reports internal SRAM reserved/user/allocated/free/bad cells and, when mounted, SPI SRAM capacity and server-reported free data.

## No Shell
The file `app1.c` located in the `src/` directory allows for controlling the device without relying on the command line (note that the current command-line interface does not yet support hardware control commands). All instructions are provided within the `.c` file itself.

## Result

Boot Log: 
```
      MPKernel 0.25beta (avr-gcc 7.3.0) #1 PREEMPT Dec 24 2026 23:21:46
      CPU: Arduino Uno/Nano (ATmega328P) | ActiveOSCCAL=0xCB | AVR_ARCH=5
      Boot Regs: SP=0x08F9 SREG=0x02 ResetCause=0x00 []
      Sys Regs: TIMSK0=0x00 UBRR=0x0019
      Fuses: LFUSE=0xFF (CKSEL=0x0F) HFUSE=0xDE (JTAG=OFF EESAVE=OFF) LOCK=0xCF
      Flash Image: 0x0000..0x4556 (17750B) | CRC16=0x39F3
      SRAM Map (2048B = 1024 x 2B blocks):
        [0x0100 - 0x03B9] Kernel Locked (Block 0..348)
        [0x03BA - 0x08FF] User Free Pool: 675 blks (1350B) | EEPROM BadBlks: 0
      Initrd : 0x4514..0x4556 (11 modules: 0x0203 0x0202 0x0201 0x003F 0x0056 0x0103 0x0101 0x002F 0x0038 0x0001 0x0102 )
      Sched: Started | VFS: HAL-backed devices
      Exec: Handing over CPU to PID 1 (init)...
      
      [INIT PID 1] Auto-starting registered services...
      [W] No EEPROM detected (4KB-512KB). Unloading...
      
      Vostok shell. Type 'help'.
      vsh> [C] No external SPI SRAM detected. Unloading server...
      [W-AvrFS] No block device detected. Unloading...
      
      vsh> help
      help                 show commands
      ps                   list processes
      memstat / mem        show internal and SPI SRAM status
      uptime               show low 16-bit tick count
      dmesg                show recent kernel log
      debug/dgb [on|off]   dump debug data or toggle dmesg echo
      kill <pid>           terminate a process
      reboot               restart the system
      apps                 list startup services
      enable <hex-id>      enable service on next boot
      disable <hex-id>     disable service on next boot
      clear                clear terminal
      exit                 stop this shell
      vsh> 
    
