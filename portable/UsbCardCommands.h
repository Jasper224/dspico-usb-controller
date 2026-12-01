#pragma once
#include <nds/card.h>

#define USB_COMMAND(command, byte0, byte1, byte2, byte3, byte4, byte5)     ((u8[]){(u8)(byte0), (u8)(byte1), (u8)(byte2), (u8)(byte3), (u8)(byte4), (u8)(byte5), (u8)(command), 0xE8})
#define USB_COMMAND_INIT                     USB_COMMAND(1, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_BEGIN_SET_ADDRESS        USB_COMMAND(2, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_REMOTE_WAKEUP            USB_COMMAND(3, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_CONNECT                  USB_COMMAND(4, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_DISCONNECT               USB_COMMAND(5, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_SOF_ENABLE               USB_COMMAND(6, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_SOF_DISABLE              USB_COMMAND(7, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_EP_CLOSE_ALL             USB_COMMAND(8, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_EP_STALL(ep)             USB_COMMAND(9, 0, 0, 0, 0, 0, ep)
#define USB_COMMAND_EP_CLEAR_STALL(ep)       USB_COMMAND(10, 0, 0, 0, 0, 0, ep)
#define USB_COMMAND_EP_CLOSE(ep)             USB_COMMAND(11, 0, 0, 0, 0, 0, ep)
#define USB_COMMAND_FINISH_SET_ADDRESS(addr) USB_COMMAND(12, 0, 0, 0, 0, 0, addr)
#define USB_COMMAND_EP_OPEN(ep, maxPktSize, xfer)     USB_COMMAND(13, maxPktSize, ((maxPktSize) >> 8) & 0x07, 0, 0, (xfer) & 3, ep)
#define USB_COMMAND_CLEAR_EVENT_QUEUE        USB_COMMAND(14, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_DEINIT                   USB_COMMAND(15, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_BEGIN_TRANSFER(ep, offset, length)     USB_COMMAND(16, length, (length) >> 8, (length) >> 16, (length) >> 24, offset, ep)
#define USB_COMMAND_INTERRUPT_ENABLE         USB_COMMAND(17, 0, 0, 0, 0, 0, 0)
#define USB_COMMAND_INTERRUPT_DISABLE        USB_COMMAND(18, 0, 0, 0, 0, 0, 0)

#define USB_WRITE_DATA(offset, endpoint, isLast, totalLength)     ((u8[]){(u8)(totalLength), (u8)((totalLength) >> 8), (u8)((totalLength) >> 16), (u8)((totalLength) >> 24), (u8)(isLast), (u8)(endpoint), (u8)(offset), (u8)(0xE9 | ((offset) >> 8))})
#define USB_READ_DATA(offset, endpoint)     ((u8[]){0, 0, 0, 0, (u8)(offset), (u8)((endpoint) | ((offset) >> 8)), (u8)((offset) >> 16), (u8)(0xEA | ((offset) >> 24))})
#define USB_GET_EVENT                        ((u8[]){0, 0, 0, 0, 0, 0, 0, 0xEB})

// #define USB_DEFAULT_COMMAND_SETTINGS    (MCCNT1_DIR_READ | MCCNT1_RESET_OFF | MCCNT1_CLK_6_7_MHZ | MCCNT1_LEN_0 | MCCNT1_CMD_SCRAMBLE |\
//     MCCNT1_LATENCY2(0) | MCCNT1_CLOCK_SCRAMBLER | MCCNT1_READ_DATA_DESCRAMBLE | MCCNT1_LATENCY1(0))

#define USB_DEFAULT_COMMAND_FLAGS    (CARD_ACTIVATE | CARD_nRESET | CARD_SEC_CMD | CARD_DELAY2(0) | CARD_SEC_EN | CARD_SEC_DAT | CARD_DELAY1(0))
#define USB_GET_EVENT_FLAGS     (CARD_ACTIVATE | CARD_nRESET | CARD_BLK_SIZE(7) | CARD_SEC_CMD | CARD_DELAY2(4) | CARD_SEC_EN | CARD_SEC_DAT | CARD_DELAY1(0))
#define USB_WRITE_DATA_FLAGS     (CARD_ACTIVATE | CARD_WR | CARD_nRESET | CARD_BLK_SIZE(1) | CARD_SEC_CMD | CARD_DELAY2(8) | CARD_SEC_EN | CARD_SEC_DAT | CARD_DELAY1(0))
#define USB_READ_DATA_FLAGS     (CARD_ACTIVATE | CARD_nRESET | CARD_BLK_SIZE(1) | CARD_SEC_CMD | CARD_DELAY2(4) | CARD_SEC_EN | CARD_DELAY1(0))
