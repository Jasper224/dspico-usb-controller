
#include "dspico_usb.h"

#include "UsbCardCommands.h"

#include "device/dcd.h"
#include "host/hcd.h"
#include "nds/card.h"
#include "nds/dma.h"

// #include <nds/card.h>
// #include <nds/dma.h>

void sendCommand(const u8 *command, u32 flags)
{
    cardWriteCommand(command);
    // REG_MCCNT0 = (REG_MCCNT0 & ~(MCCNT0_MODE_MASK | MCCNT0_ROM_XFER_IRQ)) | MCCNT0_MODE_ROM | (irq ? MCCNT0_ROM_XFER_IRQ : 0) | MCCNT0_ENABLE;
    REG_AUXSPICNT = (REG_AUXSPICNT & ~(CARD_SPI_ENABLE | CARD_IRQ)) | CARD_ENABLE;
    REG_ROMCTRL = flags;
    while (REG_ROMCTRL & CARD_BUSY);
}

// Prepares and sends a usb block. If start_transfer is false, the block will only be prepared in DMA memory and only be send by using USB_COMMAND_BEGIN_TRANSFER. This can be used to prepare data that will be send in a later date, improving performance.
static void in_send_usb_block(dcd_in_endpoint_t *ep, bool start_transfer)
{
    u32 length = ep->buffer_length - ep->buffer_offset;

    if (length > DSPICO_USB_BUFFER_SIZE){
		length = DSPICO_USB_BUFFER_SIZE;
	}

    if (length > 0)
    {
        #ifdef ARM9
        DC_FlushRange(ep->buffer + ep->buffer_offset, length);
        #endif
        // DMA: RAM -> card interface.
		dmaSetParams(3, ep->buffer + ep->buffer_offset, (void *)&REG_CARD_DATA_RD, (DMA_ENABLE | DMA_START_CARD | DMA_32_BIT | DMA_REPEAT | DMA_DST_FIX | 1));

        sendCommand(USB_WRITE_DATA(ep->current_buffer, ep->endpoint_address, start_transfer, length), USB_WRITE_DATA_FLAGS);

		dmaStopSafe(3);

        ep->buffer_offset += length;
        ep->current_buffer = 1 - ep->current_buffer;
    }
    else if (start_transfer)
    {
		// zero length transfer
        sendCommand(USB_WRITE_DATA(ep->current_buffer, ep->endpoint_address, true, 0), USB_DEFAULT_COMMAND_FLAGS);
    }
}

void in_begin_transfer(
    dcd_in_endpoint_t *ep,
    u8 *buffer,
    u32 length
)
{

    ep->buffer = buffer;
    ep->buffer_length = length;
    ep->remaining = length;
    ep->buffer_offset = 0;
    ep->current_buffer = 0;
    ep->transfer_active = true;

    // Prepare the first two DSPico buffers.
    in_send_usb_block(ep, true);
    in_send_usb_block(ep, false);
}

void in_process_transfer_complete(
    dcd_in_endpoint_t *ep,
    u32 transferred_bytes
)
{
    if (ep->transfer_active)
	{
		ep->remaining -= transferred_bytes;

		if (ep->remaining == 0)
		{
			dcd_event_xfer_complete(0, ep->endpoint_address, ep->buffer_length, XFER_RESULT_SUCCESS, true);
            ep->transfer_active = false;
		}
		else
		{
			u32 length = ep->remaining;

			if (length > DSPICO_USB_BUFFER_SIZE){
				length = DSPICO_USB_BUFFER_SIZE;
			}

			// Tell the DSPico to start tranferring the next buffer.
			// cardPolledTransfer(USB_DEFAULT_COMMAND_FLAGS, NULL, 0, USB_COMMAND_BEGIN_TRANSFER(ep->endpoint_address, 1 - ep->current_buffer, length));
            sendCommand(USB_COMMAND_BEGIN_TRANSFER(ep->endpoint_address, 1 - ep->current_buffer, length), USB_DEFAULT_COMMAND_FLAGS);

			// Prepare the following buffer.
			in_send_usb_block(ep, false);
		}
	} else 
	{
		// This seems to happen only once on the control endpoint.
		dcd_event_xfer_complete(0, ep->endpoint_address, transferred_bytes, XFER_RESULT_SUCCESS, true);
	}
}

// static void out_receive_usb_block(dcd_out_endpoint_t *ep)
// {
//     u32 length = ep->total_received - ep->buffer_offset;

//     if (length == 0)
// 	{
//         return;
// 	}

//     if (length > DSPICO_USB_BUFFER_SIZE)
// 	{
//         length = DSPICO_USB_BUFFER_SIZE;
// 	}

//     if (length == DSPICO_USB_BUFFER_SIZE)
//     {
// 		dmaSetParams(3, (void *)REG_CARD_DATA_RD, ep->buffer + ep->buffer_offset, (DMA_ENABLE | DMA_START_CARD | DMA_32_BIT | DMA_REPEAT | DMA_SRC_FIX | 1));
//     }

// 	u32 response;
// 	cardPolledTransfer(USB_READ_DATA_FLAGS, &response, sizeof(response), USB_READ_DATA(ep->current_buffer, ep->endpoint_address));

//     // In the optimal case the data has the size of the dma buffer and thus the dma will be used for the datatransfer
//     if (length == DSPICO_USB_BUFFER_SIZE)
//     {
//         dmaStopSafe(3);
//     }

//     // Using the dma with smaller sizes is not advised. The default cpu read function without dma has a minimal blocksize of 0x4. If the last block does not have this size, this special case is needed.
//     else if (length & 3)
//     {
//         uint8_t *target = ep->buffer + ep->buffer_offset + length;
//         uint8_t *dst = ep->buffer + ep->buffer_offset;

//         do
//         {
//             if (card_romIsDataReady())
//             {
//                 uint32_t data = card_romGetData();

//                 if (dst + 3 < target)
//                 {
//                     *(uint32_t *)dst = data;
//                     dst += 4;
//                 }
//                 else if (dst < target)
//                 {
//                     *dst++ = data & 0xFF;

//                     if (dst < target)
//                     {
//                         *dst++ = (data >> 8) & 0xFF;

//                         if (dst < target)
//                             *dst++ = (data >> 16) & 0xFF;
//                     }
//                 }
//             }

//         } while (card_romIsBusy());
//     }
//     // The default cpu reading function can be used in cases that the length is dividable by 0x4
//     else
//     {
//         card_romCpuRead(
//             (uint32_t *)(ep->buffer + ep->buffer_offset),
//             length >> 2
//         );
//         cardRead((void *)(ep->buffer + ep->buffer_offset), size_t offset, size_t len, uint32_t flags)
//     }

//     ep->buffer_offset += length;
//     ep->current_buffer = 1 - ep->current_buffer;
// }

static void out_receive_usb_block(dcd_out_endpoint_t *ep)
{
    uint32_t length = ep->total_received - ep->buffer_offset;
    u8 * dest = ep->buffer + ep->buffer_offset;

    if (length == 0)
        return;

    if (length > DSPICO_USB_BUFFER_SIZE)
        length = DSPICO_USB_BUFFER_SIZE;

    
    #ifdef ARM9
    DC_FlushRange(dest, length);
    #endif

    // Read the payload from the DSPico card data register.
    dmaSetParams(3, (void *)&REG_CARD_DATA_RD, dest, DMA_ENABLE | DMA_START_CARD | DMA_32_BIT | DMA_REPEAT | DMA_SRC_FIX | 1);

    // Issue the DSPico command that makes the payload available.
    sendCommand(USB_READ_DATA(ep->current_buffer, ep->endpoint_address), USB_READ_DATA_FLAGS);

    dmaStopSafe(3);

    ep->buffer_offset += length;
    ep->current_buffer = 1 - ep->current_buffer;
}

void out_begin_transfer(dcd_out_endpoint_t *ep, u8 *buffer, u32 length)
{
    ep->buffer = buffer;
    ep->buffer_length = length;
    ep->buffer_offset = 0;
    ep->total_received = 0;
    ep->current_buffer = 0;
    ep->transfer_active = true;

    u32 receive_length = length;

    if (receive_length > DSPICO_USB_BUFFER_SIZE)
        receive_length = DSPICO_USB_BUFFER_SIZE;

    // cardPolledTransfer(USB_DEFAULT_COMMAND_FLAGS, NULL, 0, USB_COMMAND_BEGIN_TRANSFER(ep->endpoint_address, ep->current_buffer, receive_length));
    sendCommand(USB_COMMAND_BEGIN_TRANSFER(ep->endpoint_address, ep->current_buffer, receive_length), USB_DEFAULT_COMMAND_FLAGS);
}

void out_process_transfer_complete(
    dcd_out_endpoint_t *ep,
    u32 transferred_bytes
)
{
    if (ep->transfer_active){


        ep->total_received += transferred_bytes;

        // Determine how much data remains after the current block.
        int32_t length =
            (int32_t)ep->buffer_length -
            (int32_t)ep->buffer_offset -
            DSPICO_USB_BUFFER_SIZE;

        if (length > DSPICO_USB_BUFFER_SIZE){
            length = DSPICO_USB_BUFFER_SIZE;
        }

        // Prepare the other buffer if the current one was full.
        if (transferred_bytes == DSPICO_USB_BUFFER_SIZE && length > 0)
        {
            // cardPolledTransfer(USB_DEFAULT_COMMAND_FLAGS, NULL, 0, USB_COMMAND_BEGIN_TRANSFER(ep->endpoint_address, ep->buffer_offset, length));
            sendCommand(USB_COMMAND_BEGIN_TRANSFER(ep->endpoint_address, ep->buffer_offset, length), USB_DEFAULT_COMMAND_FLAGS);
        }

        // Retrieve the received data.
        out_receive_usb_block(ep);

        // A short packet or exhausted receive buffer finishes the transfer.
        if (transferred_bytes < DSPICO_USB_BUFFER_SIZE || length == 0)
        {

            dcd_event_xfer_complete(0, ep->endpoint_address, ep->buffer_offset, XFER_RESULT_SUCCESS, true );
            ep->transfer_active = false;
        }
    }
    else {
        // Following Gericoms implementation. Reason to why is unknown.
        dcd_event_xfer_complete(0, ep->endpoint_address, ep->buffer_offset, XFER_RESULT_SUCCESS, true );
    }
}