#ifndef BUTTON_MAPPING_H
#define BUTTON_MAPPING_H

#include <tusb.h>

// Maps NDS keys to a TinyUSB gamepad report.
// Returns a fully populated hid_gamepad_report_t.
hid_gamepad_report_t map_nds_to_gamepad(uint32_t keys_held);

#endif // BUTTON_MAPPING_H