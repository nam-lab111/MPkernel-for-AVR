# Contributing to MPkernel

Thanks for helping improve MPkernel. Keep changes focused, preserve existing behavior,
and include a short description of the problem and solution.

## Code changes

- Follow the existing C style and reuse the APIs in `include/`.
- Account for limited AVR SRAM, stack size, and MCU-specific hardware.
- Handle allocation, IPC, and driver errors explicitly.
- Update related documentation when behavior or interfaces change.

## Add a VFS device driver

1. Choose an unused logical device handle. Check `include/vfs.h` and
   `src/vfs.c`; handles identify VFS devices, not physical register addresses.
2. Implement the driver as a process. Register its handle with
   `vfs_bind(handle, 0)` and exit or report an error if registration fails.
3. Receive requests with `k_ipc_recv()`, validate the command and arguments,
   perform the hardware operation through the HAL, and reply to
   `request.sender_pid` with `k_ipc_send(..., VFS_CMD_REPLY, ...)` when a
   response is expected.
4. Document the command and `arg1`/`arg2` meanings. For GPIO, use the existing
   `VFS_GPIO_*` helpers and respect the board's safe pin masks.
5. If the driver should start at boot, assign an unused service ID from
   `include/ramdisk.h` and register its entry point with
   `AUTO_REGISTER_APP(service_id, entry_function, stack_bytes)`.

`vfs_request()` returning `true` means the IPC request was queued; it does not
mean the device operation completed. See `src/user_init.c`, `src/avrfs.c`, and
`src/eepromdrv.c` for driver examples.

## Add a module or service

Implement the module entry function in `src/` and register it with
`AUTO_REGISTER_APP()` so the startup process can launch it. Choose an unused
service ID, set a realistic stack size, and keep long-running work cooperative
by sleeping or yielding when appropriate. See `src/app1.c` and `src/vm.c`.

## Verify changes

Build the default target and, when possible, all supported MCUs:

```sh
make
make matrix
```

For hardware-specific changes, also test on the target board and describe the
board and steps in your contribution.