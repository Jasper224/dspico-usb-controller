/*
 * SPDX-FileCopyrightText: Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 * SPDX-FileCopyrightText: Copyright (c) 2020 Ha Thach (tinyusb.org)
 * SPDX-License-Identifier: MIT
 *
 * This file is part of the TinyUSB stack.
 */

#include "common/tusb_types.h"
#include "nds/card.h"
#include "nds/interrupts.h"
#include "tusb_option.h"

#if CFG_TUD_ENABLED && (CFG_TUSB_MCU == OPT_MCU_DSPICO)

// #include "pico.h"
// #include "hardware/sync.h"
// #include "dspico_usb.h"

#include <nds.h>

#include "UsbCardCommands.h"
#include "dspico_usb.h"

#include "device/dcd.h"

//--------------------------------------------------------------------+
// MACRO TYPEDEF CONSTANT ENUM DECLARATION
//--------------------------------------------------------------------+

volatile static bool sUsbIrqPending = false;

static dcd_in_endpoint_t sInEndpoints[16] = {
  {.endpoint_address = TUSB_DIR_IN_MASK | 0},
  {.endpoint_address = TUSB_DIR_IN_MASK | 1},
  {.endpoint_address = TUSB_DIR_IN_MASK | 2},
  {.endpoint_address = TUSB_DIR_IN_MASK | 3},
  {.endpoint_address = TUSB_DIR_IN_MASK | 4},
  {.endpoint_address = TUSB_DIR_IN_MASK | 5},
  {.endpoint_address = TUSB_DIR_IN_MASK | 6},
  {.endpoint_address = TUSB_DIR_IN_MASK | 7},
  {.endpoint_address = TUSB_DIR_IN_MASK | 8},
  {.endpoint_address = TUSB_DIR_IN_MASK | 9},
  {.endpoint_address = TUSB_DIR_IN_MASK | 10},
  {.endpoint_address = TUSB_DIR_IN_MASK | 11},
  {.endpoint_address = TUSB_DIR_IN_MASK | 12},
  {.endpoint_address = TUSB_DIR_IN_MASK | 13},
  {.endpoint_address = TUSB_DIR_IN_MASK | 14},
  {.endpoint_address = TUSB_DIR_IN_MASK | 15},
};

static dcd_out_endpoint_t sOutEndpoints[16] = {
  {.endpoint_address = 0},
  {.endpoint_address = 1},
  {.endpoint_address = 2},
  {.endpoint_address = 3},
  {.endpoint_address = 4},
  {.endpoint_address = 5},
  {.endpoint_address = 6},
  {.endpoint_address = 7},
  {.endpoint_address = 8},
  {.endpoint_address = 9},
  {.endpoint_address = 10},
  {.endpoint_address = 11},
  {.endpoint_address = 12},
  {.endpoint_address = 13},
  {.endpoint_address = 14},
  {.endpoint_address = 15},
};

// Defined in dspico-firmware/src/usbEventQueue.h
enum
{
    USB_EVENT_NONE = 0,
    USB_EVENT_BUS_RESET = 1,
    USB_EVENT_UNPLUGGED = 2,
    USB_EVENT_SOF = 0x20000000,
    USB_EVENT_SUSPEND = 3,
    USB_EVENT_RESUME = 4,
    USB_EVENT_SETUP_RECEIVED = 0x40000000,
    USB_EVENT_XFER_COMPLETE = 0x30000000
};

// static void sendCommand(const u8 *command) {
//   cardPolledTransfer(USB_DEFAULT_COMMAND_FLAGS, NULL, 0, command);
// }

void usbIrqHandler(void) {
  sUsbIrqPending = true;
}

// Processes incoming usb requests. Should be called in main loop
void dcd_task(void) {
  if (!sUsbIrqPending){
    return;
  }

  sUsbIrqPending = false;
  
  u32 event;
  bool lastEvent;

  do {
    
    cardPolledTransfer(USB_GET_EVENT_FLAGS, &event, 1, USB_GET_EVENT);
    lastEvent = (event >> 31) != 0; // last event marker in last bit
    event &= ~(1<<31); // remove the last event bit from event

    if (event == USB_EVENT_NONE) {
      break;
    }
    // else if ((event & USB_EVENT_SETUP_RECEIVED) == USB_EVENT_SETUP_RECEIVED) {
    else if ((event >> 30) == 1) {
      //USB_EVENT_SETUP_RECEIVED
      tusb_control_request_t setup;
      setup.wLength = (event >> 16) & 0x1FFF;
      u32 direction = (event >> 29) & 1;
      setup.wIndex = event & 0xFFFF;

      cardPolledTransfer(USB_GET_EVENT_FLAGS, &event, 1, USB_GET_EVENT);

      lastEvent = (event >> 31) != 0;
      event &= ~(1 << 31);
      setup.wValue = event & 0xFFFF;
      setup.bRequest = (event >> 16) & 0xFF;
      setup.bmRequestType = (event >> 24) & 0x7F;
      setup.bmRequestType_bit.direction = direction;
      dcd_event_setup_received(0, (const u8*)&setup, true);
    }
    else if ((event >> 28) == 2) {
      //USB_EVENT_SOF
      dcd_event_sof(0, event & 0x7FF, true);
    }
    else if ((event >> 28) == 3) {
      //USB_EVENT_XFER_COMPLETE
      u32 endpoint = event & 0xFF;
      u32 transferredBytes = (event >> 8) & 0x1FFF;
      if (tu_edpt_dir(endpoint) == TUSB_DIR_IN) {
        in_process_transfer_complete(&sInEndpoints[endpoint & ~0x80], transferredBytes);
      }
      else {
        out_process_transfer_complete(&sOutEndpoints[endpoint & ~0x80], transferredBytes);
      }
    }
    else if (event == USB_EVENT_BUS_RESET) {
      dcd_event_bus_reset(0, TUSB_SPEED_FULL, true);
    }
    else if (event == USB_EVENT_UNPLUGGED) {
      dcd_event_bus_signal(0, DCD_EVENT_UNPLUGGED, true);
    }
    else if (event == USB_EVENT_SUSPEND) {
      dcd_event_bus_signal(0, DCD_EVENT_SUSPEND, true);
    }
    else if (event == USB_EVENT_RESUME) {
      dcd_event_bus_signal(0, DCD_EVENT_RESUME, true);
    }
  }
  while (!lastEvent);
  
}

/*------------------------------------------------------------------*/
/* Controller API
 *------------------------------------------------------------------*/

// Initialize controller to device mode
bool dcd_init(uint8_t rhport, const tusb_rhport_init_t* rh_init) {
  (void) rhport;
  (void) rh_init;

  // Setup of the interrupt handler
  irqDisable(IRQ_CARD_LINE);
  irqSet(IRQ_CARD_LINE, usbIrqHandler);
  irqEnable(IRQ_CARD_LINE);
  
  sendCommand(USB_COMMAND_INIT, USB_DEFAULT_COMMAND_FLAGS);
  return true;
}

bool dcd_deinit(uint8_t rhport) {
  (void) rhport;

  irqDisable(IRQ_CARD_LINE);
  irqSet(IRQ_CARD_LINE, NULL);
  irqEnable(IRQ_CARD_LINE);
  sendCommand(USB_COMMAND_DEINIT, USB_DEFAULT_COMMAND_FLAGS);
  return true;
}

void dcd_int_enable(__unused uint8_t rhport) {
  (void) rhport;

  sendCommand(USB_COMMAND_INTERRUPT_ENABLE, USB_DEFAULT_COMMAND_FLAGS);
  irqEnable(IRQ_CARD_LINE);
}

void dcd_int_disable(__unused uint8_t rhport) {
  (void) rhport;
  irqDisable(IRQ_CARD_LINE);
  sendCommand(USB_COMMAND_INTERRUPT_DISABLE, USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_set_address(uint8_t rhport, uint8_t dev_addr) {
  (void) rhport;
  (void) dev_addr;
  sendCommand(USB_COMMAND_BEGIN_SET_ADDRESS, USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_remote_wakeup(__unused uint8_t rhport) {
  (void) rhport;
  sendCommand(USB_COMMAND_REMOTE_WAKEUP, USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_disconnect(__unused uint8_t rhport) {
  (void) rhport;
  sendCommand(USB_COMMAND_DISCONNECT, USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_connect(__unused uint8_t rhport) {
  (void) rhport;
  sendCommand(USB_COMMAND_CONNECT, USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_sof_enable(uint8_t rhport, bool en) {
  (void) rhport;
  sendCommand(en ? USB_COMMAND_SOF_ENABLE : USB_COMMAND_SOF_DISABLE, USB_DEFAULT_COMMAND_FLAGS);
}

/*------------------------------------------------------------------*/
/* DCD Endpoint port
 *------------------------------------------------------------------*/

// Invoked when a control transfer's status stage is complete.
// May help DCD to prepare for next control transfer, this API is optional.
void dcd_edpt0_status_complete(uint8_t rhport, tusb_control_request_t const* request) {
  (void) rhport;

  if (request->bmRequestType_bit.recipient == TUSB_REQ_RCPT_DEVICE &&
      request->bmRequestType_bit.type == TUSB_REQ_TYPE_STANDARD &&
      request->bRequest == TUSB_REQ_SET_ADDRESS) {
    sendCommand(USB_COMMAND_FINISH_SET_ADDRESS((u8) request->wValue), USB_DEFAULT_COMMAND_FLAGS);
  }
}

bool dcd_edpt_open(uint8_t rhport, tusb_desc_endpoint_t const* desc_edpt) {
  (void) rhport;
  sendCommand(USB_COMMAND_EP_OPEN(desc_edpt->bEndpointAddress, desc_edpt->wMaxPacketSize, desc_edpt->bmAttributes.xfer), USB_DEFAULT_COMMAND_FLAGS);
  return true;
}

void dcd_edpt_close_all(uint8_t rhport) {
  (void) rhport;
  sendCommand(USB_COMMAND_EP_CLOSE_ALL, USB_DEFAULT_COMMAND_FLAGS);
}

bool dcd_edpt_xfer(uint8_t rhport, uint8_t ep_addr, uint8_t *buffer, uint16_t total_bytes) {
  (void)rhport;

  if (tu_edpt_dir(ep_addr) == TUSB_DIR_IN) {
    in_begin_transfer(&sInEndpoints[ep_addr & ~0x80], buffer, total_bytes);
  }
  else {
    out_begin_transfer(&sOutEndpoints[ep_addr & ~0x80], buffer, total_bytes);
  }
  return true;
}

void dcd_edpt_stall(uint8_t rhport, uint8_t ep_addr) {
  (void)rhport;
  sendCommand(USB_COMMAND_EP_STALL(ep_addr), USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_edpt_clear_stall(uint8_t rhport, uint8_t ep_addr) {
  (void) rhport;
  sendCommand(USB_COMMAND_EP_CLEAR_STALL(ep_addr), USB_DEFAULT_COMMAND_FLAGS);
}

void dcd_edpt_close(uint8_t rhport, uint8_t ep_addr) {
  (void) rhport;
  sendCommand(USB_COMMAND_EP_CLOSE(ep_addr), USB_DEFAULT_COMMAND_FLAGS);
}

#endif
