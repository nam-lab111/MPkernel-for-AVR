# MP8 Microkernel

MP8 là microkernel nhỏ mã nguồn mở cho các vi điều khiển AVR. Kernel cung cấp lập lịch
round-robin có ngắt, IPC giữa các tiến trình, cấp phát SRAM và VFS để ứng dụng
gửi yêu cầu đến driver qua các handle logic.

## Build firmware

```sh
make                         # Mặc định: ATmega32A
make MCU=atmega328p           # Chọn MCU khác
make matrix                   # Build tất cả target được hỗ trợ
```

Các MCU hỗ trợ: `atmega16`, `atmega32a`, `atmega328p`, `atmega2560`.
Firmware được tạo trong `build/<mcu>/firmware.hex`.

## Dùng VFS

Handle VFS là mã logic ổn định, không phải địa chỉ thanh ghi phần cứng. Driver
đăng ký handle bằng `vfs_bind()`; ứng dụng gửi yêu cầu qua `vfs_request()`.
Handle và lệnh được khai báo trong `include/vfs.h`. Giá trị trả về `true` của
`vfs_request()` chỉ cho biết yêu cầu đã được gửi qua IPC, không đảm bảo driver
đã hoàn tất thao tác.

Ví dụ bật LED trên chân PORTD số 7:

```c
#include "vfs.h"

bool sent = vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE,
                        VFS_GPIO_PIN(7), 1);
```

Đổi đối số cuối thành `0` để tắt chân. Với GPIO, `arg1` là mask chân và
`arg2` là mức đầu ra; driver chỉ tác động lên các chân được phép theo cấu hình
board. Muốn đọc GPIO, gửi `VFS_CMD_READ`; driver phản hồi qua IPC bằng
`VFS_CMD_REPLY`. Các driver khác có thể định nghĩa ý nghĩa tham số riêng.
