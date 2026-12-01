// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2023

#include <stdio.h>

#include <nds.h>

// #include <libtwl/rtos/rtosMutex.h>
// #include <libtwl/rtos/rtosEvent.h>
// #include <libtwl/rtos/rtosIrq.h>
// #include <libtwl/rtos/rtosThread.h>
// #include <libtwl/gfx/gfxStatus.h>
// #include <libtwl/mem/memExtern.h>

#include <tusb.h>

#include "button_mapping.h"
#include "nds/interrupts.h"

// rtos_mutex_t gCardMutex;

// static rtos_event_t sVBlankEvent;

// static rtos_thread_t sUsbThread;
// static u32 sUsbThreadStack[512];

//--------------------------------------------------------------------+
// USB HID
//--------------------------------------------------------------------+

// Sends pressed keys via usb. scanKeys() should be called before this function
void hid_task(void)
{

  uint32_t const btn = keysHeld();

  // Remote wakeup
  // if ( tud_suspended() && btn )
  // {
  //   // Wake up host if we are in suspend mode
  //   // and REMOTE_WAKEUP feature is enabled by host
  //   tud_remote_wakeup();
  // }

  	/*------------- Gamepad -------------*/
	if ( tud_hid_ready() )
	{
		// use to avoid send multiple consecutive zero report for keyboard
		static bool has_gamepad_key = false;

		if (btn != 0u) {
			hid_gamepad_report_t report = map_nds_to_gamepad(btn);
			tud_hid_gamepad_report(0, 0, 0, 0, 0, 0, 0, report.hat, report.buttons);

			has_gamepad_key = true;
		} else {
			if (has_gamepad_key) {
			tud_hid_gamepad_report(0, 0, 0, 0, 0, 0, 0, GAMEPAD_HAT_CENTERED, 0);
			}
			has_gamepad_key = false;
		}
	}
}


// Invoked when received GET_REPORT control request
// Application must fill buffer report's content and return its length.
// Return zero will cause the stack to STALL request
uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen)
{
    (void) itf;
    if (report_id != 0 || report_type != HID_REPORT_TYPE_INPUT || reqlen < sizeof(hid_gamepad_report_t))
        return 0;

    hid_gamepad_report_t report = map_nds_to_gamepad(keysHeld());
    memcpy(buffer, &report, sizeof(report));
    return sizeof(report);
}

// Invoked when received SET_REPORT control request or
// received data on OUT endpoint ( Report ID = 0, Type = 0 )
void tud_hid_set_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize)
{
	// TODO set LED based on CAPLOCK, NUMLOCK etc...
	(void) itf;
	(void) report_id;
	(void) report_type;
	(void) buffer;
	(void) bufsize;
}

//--------------------------------------------------------------------+
// Functions for dcd System
//--------------------------------------------------------------------+

// Should be overwritten by dcd driver and called in main loop before tud_task()
extern void dcd_task(void);

//--------------------------------------------------------------------+
// Main
//--------------------------------------------------------------------+

int main(int argc, char **argv)
{
    sysSetCardOwner(true);
    
    // DS INIT
    consoleDemoInit();
    keysSetRepeat(7, 5); // After 10 frames, repeat every 5 frames

    // init device stack on configured roothub port
    tusb_rhport_init_t dev_init = {.role = TUSB_ROLE_DEVICE, .speed = TUSB_SPEED_AUTO};
    tusb_init(BOARD_TUD_RHPORT, &dev_init);

    while (true)
    {
        swiWaitForVBlank();

        // Receive incoming tasks via usb.
        dcd_task();

        // Default tinyusb function to process incoming tasks
        tud_task();

        // Scan current pressed keys. Should be called once per frame
        scanKeys();

        // Send pressed keys via usb.
        hid_task();

        uint16_t keys_down = keysDown();
        uint16_t keys_held = keysHeld();
        uint16_t keys_up = keysUp();
        uint16_t keys_down_repeat = keysDownRepeat();

        consoleClear();

        printf("Key input test\n\n");

        const char *key_names[15] = {
            "A", "B", "Select", "Start", "Right", "Left", "Up", "Down", "R",
            "L", "X", "Y", "Touch", "Lid", "Debug"
        };

        printf("Down: ");
        for (int i = 0; i <= 14; i++)
        {
            if (keys_down & BIT(i))
                printf("%s ", key_names[i]);
        }

        printf("\n\nHeld: ");
        for (int i = 0; i <= 14; i++)
        {
            if (keys_held & BIT(i))
                printf("%s ", key_names[i]);
        }

        printf("\n\nUp: ");
        for (int i = 0; i <= 14; i++)
        {
            if (keys_up & BIT(i))
                printf("%s ", key_names[i]);
        }

        printf("\n\nRepeat: ");
        for (int i = 0; i <= 14; i++)
        {
            if (keys_down_repeat & BIT(i))
                printf("%s ", key_names[i]);
        }

    }

    return 0;
}

