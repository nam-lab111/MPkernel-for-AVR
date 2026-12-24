/*
 * File:   app1.c
 * Author: lknam
 *
 * Created on Ng�y 10 th�ng 12 n?m 2026, 00:32
 */

//Đây là nơi lập trình ứng dụng, bên dưới là các mã lệnh điều khiển ví dụ nhẹ
//This is where application programming takes place, below are example control commands

#include <stdint.h>
#include "hal_avr.h"
#include "sched.h"
#include "vfs.h"
#include "ramdisk.h"

//Toàn bộ lệnh ví dụ dưới đây đều dùng VFS để điều khiển các bóng LED theo chân GPIO
//All the example commands below use VFS to control LEDs via GPIO pins
static void app_blink_pb0(void) {
    //Ở đây dùng k_sleep(); của hệ thống làm Tick, nếu không thích thì dùng hàm delay bình thường
    //Here, `k_sleep()` (based on system ticks) is used; if you prefer otherwise, you can simply use a standard delay function.
    k_sleep(20);
    while (1) {
        //Ở đây bạn không thích hoặc thích dùng VFS đều đc, không ép buộc, nhưng hãy nhớ cận thận
        //Here, you can use VFS or not, no obligation, but please be careful
        vfs_request(HEX_DEV_PORTB, VFS_CMD_IOCTL, 0, HAL_LED_PIN_MASK);
        k_sleep(250);
    }
}

static void led_1(void) {
    k_sleep(20);
    while (1) {
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED1_MASK, 1);
        k_sleep(200);
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED1_MASK, 0);
        k_sleep(200);
    }
}

static void led_2(void) {
    k_sleep(20);
    while (1) {
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED2_MASK, 1);
        k_sleep(300);
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED2_MASK, 0);
        k_sleep(300);
    }
}
//Kết thúc ví dụ
//End of example


//Đăng ký lệnh khởi động dùng hàm AUTO_REGISTER_APP("mã (ID) tiến trình", "hàm", "số ô nhớ cần dùng cho tiến trình").
//Registration of startup commands using the AUTO_REGISTER_APP("process ID", "function", "amount of memory required for the process").
//Lưu ý: đối với tiến trình đăng ký tại tệp C này, đều dùng mã ID 0x02xxU, còn đối với PID 1 thì dùng những mã đã định nghĩa trong ramdisk.h.
//Note: For the registration process in this C file, the ID code 0x02xxU is used, whereas for PID 1, the codes defined in ramdisk.h are used.
AUTO_REGISTER_APP(0x0201U, app_blink_pb0, 80);
AUTO_REGISTER_APP(0x0202U, led_1, 80);
AUTO_REGISTER_APP(0x0203U, led_2, 80);