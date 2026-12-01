#pragma once

#include <nds.h>

#define DSPICO_USB_BUFFER_SIZE 512

typedef struct
{
    uint8_t endpoint_address;

    const uint8_t *buffer;

    uint32_t buffer_length;
    uint32_t remaining;
    uint32_t buffer_offset;

    uint8_t current_buffer;

    bool transfer_active;
} dcd_in_endpoint_t;


typedef struct
{
    u8 endpoint_address;

    u8 *buffer;

    u32 buffer_length;
    u32 buffer_offset;
    u32 total_received;

    u8 current_buffer;

    bool transfer_active;
} dcd_out_endpoint_t;

void in_begin_transfer(dcd_in_endpoint_t *ep, u8 *buffer, u32 length);
void in_process_transfer_complete(dcd_in_endpoint_t *ep, u32 transferred_bytes);

void out_begin_transfer(dcd_out_endpoint_t *ep, u8 *buffer, u32 length);
void out_process_transfer_complete(dcd_out_endpoint_t *ep, u32 transferred_bytes);

void sendCommand(const u8 *command, u32 flags);