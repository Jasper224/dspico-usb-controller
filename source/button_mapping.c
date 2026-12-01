#include "button_mapping.h"
#include "class/hid/hid.h"
#include <nds/arm9/input.h>

hid_gamepad_report_t map_nds_to_gamepad(uint32_t keys_held) {
    hid_gamepad_report_t report = {0};

    report.buttons =
        ((keys_held & KEY_A) ? GAMEPAD_BUTTON_A : 0) |
        ((keys_held & KEY_B) ? GAMEPAD_BUTTON_B : 0) |
        ((keys_held & KEY_X) ? GAMEPAD_BUTTON_X : 0) |
        ((keys_held & KEY_Y) ? GAMEPAD_BUTTON_Y : 0) |

        ((keys_held & KEY_L) ? GAMEPAD_BUTTON_TL : 0) |
        ((keys_held & KEY_R) ? GAMEPAD_BUTTON_TR : 0) |

        ((keys_held & KEY_SELECT) ? GAMEPAD_BUTTON_SELECT : 0) |
        ((keys_held & KEY_START) ? GAMEPAD_BUTTON_START : 0);

    uint8_t hat = GAMEPAD_HAT_CENTERED;
    uint8_t dir =
        ((!!(keys_held & KEY_RIGHT)) << 0) |  // 0 or 0x01
        ((!!(keys_held & KEY_LEFT))  << 1) |  // 0 or 0x02
        ((!!(keys_held & KEY_UP))    << 2) |  // 0 or 0x04
        ((!!(keys_held & KEY_DOWN))  << 3);  // 0 or 0x08

    // Convert direction bits to hat value using lookup-free arithmetic
    static const uint8_t hat_lut[16] = {
        GAMEPAD_HAT_CENTERED,   // 0000 (nothing)
        GAMEPAD_HAT_RIGHT,      // 0001
        GAMEPAD_HAT_LEFT,       // 0010
        GAMEPAD_HAT_CENTERED,  // 0011
        GAMEPAD_HAT_UP,         // 0100
        GAMEPAD_HAT_UP_RIGHT,   // 0101
        GAMEPAD_HAT_UP_LEFT,    // 0110
        GAMEPAD_HAT_UP,//0111
        GAMEPAD_HAT_DOWN,       // 1000
        GAMEPAD_HAT_DOWN_RIGHT,  // 1001
        GAMEPAD_HAT_DOWN_LEFT,   // 1010
        GAMEPAD_HAT_DOWN,//1011
        GAMEPAD_HAT_CENTERED,    // 1100
        GAMEPAD_HAT_RIGHT, //1101
        GAMEPAD_HAT_LEFT,  //1110
        GAMEPAD_HAT_CENTERED    // 1111 (all directions - invalid)
    };
    hat = hat_lut[dir & 0xF];

    report.hat = hat;

    return report;
}