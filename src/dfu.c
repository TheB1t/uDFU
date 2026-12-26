// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// libusb_stm32 uses CMSIS headers. Keep libopencm3 headers out of this file.
#include <stddef.h>
#include "stm32_compat.h"
#include "usb.h"
#include "usb_dfu.h"

#include "app.h"
#include "chip.h"
#include "dfu.h"

// The default IDs belong to ST. Set your own for a product.
#ifndef UDFU_USB_VID
#define UDFU_USB_VID    0x0483
#endif
#ifndef UDFU_USB_PID
#define UDFU_USB_PID    0xDF11
#endif
#ifndef UDFU_NAME
#define UDFU_NAME       "DFU bootloader"
#endif

#define EP0_SIZE        64
#define BLOCK_SIZE      PAGE_SIZE

struct config {
    struct usb_config_descriptor    config;
    struct usb_interface_descriptor interface;
    struct usb_dfu_func_desc        dfu;
} __attribute__((packed));

static const struct usb_device_descriptor device_desc = {
    .bLength            = sizeof(device_desc),
    .bDescriptorType    = USB_DTYPE_DEVICE,
    .bcdUSB             = VERSION_BCD(2, 0, 0),
    .bMaxPacketSize0    = EP0_SIZE,
    .idVendor           = UDFU_USB_VID,
    .idProduct          = UDFU_USB_PID,
    .bcdDevice          = VERSION_BCD(1, 0, 0),
    .iManufacturer      = 1,
    .iProduct           = 2,
    .bNumConfigurations = 1,
};

static const struct config config_desc = {
    .config = {
        .bLength             = sizeof(config_desc.config),
        .bDescriptorType     = USB_DTYPE_CONFIGURATION,
        .wTotalLength        = sizeof(config_desc),
        .bNumInterfaces      = 1,
        .bConfigurationValue = 1,
        .bmAttributes        = USB_CFG_ATTR_RESERVED,
        .bMaxPower           = USB_CFG_POWER_MA(100),
    },
    .interface = {
        .bLength             = sizeof(config_desc.interface),
        .bDescriptorType     = USB_DTYPE_INTERFACE,
        .bInterfaceClass     = USB_CLASS_DFU,
        .bInterfaceSubClass  = USB_DFU_SUBCLASS_DFU,
        .bInterfaceProtocol  = USB_DFU_PROTO_DFU,
        .iInterface          = 3,
    },
    .dfu = {
        .bLength             = sizeof(config_desc.dfu),
        .bDescriptorType     = USB_DTYPE_DFU_FUNCTIONAL,
        .bmAttributes        = USB_DFU_ATTR_CAN_DNLOAD | USB_DFU_ATTR_WILL_DETACH,
        .wDetachTimeout      = 255,
        .wTransferSize       = BLOCK_SIZE,
        .bcdDFUVersion       = VERSION_BCD(1, 1, 0),    // 1.1a selects ST extensions
    },
};

static const struct usb_string_descriptor lang_desc   = USB_ARRAY_DESC(USB_LANGID_ENG_US);
static const struct usb_string_descriptor vendor_desc = USB_STRING_DESC("uDFU");
static const struct usb_string_descriptor name_desc   = USB_STRING_DESC(UDFU_NAME);
static const struct usb_string_descriptor target_desc = USB_STRING_DESC("Application");

static const struct usb_string_descriptor* const strings[] = {
    &lang_desc, &vendor_desc, &name_desc, &target_desc,
};

static usbd_device usb;
static uint32_t    buffer[(offsetof(usbd_ctlreq, data) + BLOCK_SIZE) / 4];

static uint8_t state  = USB_DFU_STATE_DFU_IDLE;
static uint8_t status = USB_DFU_STATUS_OK;
static bool    done   = false;

static void fail(uint8_t reason) {
    state  = USB_DFU_STATE_DFU_ERROR;
    status = reason;
}

// The result goes to the host on the next GETSTATUS.
static void download(usbd_ctlreq* req) {
    uint32_t offset = req->wValue * BLOCK_SIZE;

    // An empty block ends the download. In the idle state it is an error.
    if (req->wLength == 0) {
        if (state == USB_DFU_STATE_DFU_IDLE || !app_finish())
            fail(USB_DFU_STATUS_ERR_NOTDONE);
        else
            state = USB_DFU_STATE_DFU_MANIFESTSYNC;
        return;
    }

    state = USB_DFU_STATE_DFU_DNLOADSYNC;
    if (offset + req->wLength > APP_END - APP_START)
        fail(USB_DFU_STATUS_ERR_ADDRESS);
    else if (!app_write_page(offset, req->data, req->wLength))
        fail(USB_DFU_STATUS_ERR_VERIFY);
}

static void next_state(void) {
    switch (state) {
        case USB_DFU_STATE_DFU_DNLOADSYNC:
            state = USB_DFU_STATE_DFU_DNLOADIDLE;
            break;

        case USB_DFU_STATE_DFU_MANIFESTSYNC:
            state = USB_DFU_STATE_DFU_MANIFEST;
            break;

        case USB_DFU_STATE_DFU_MANIFEST:
            // The main loop resets the chip after this reply.
            state = USB_DFU_STATE_DFU_IDLE;
            done  = true;
            break;
    }
}

static usbd_respond dfu_request(usbd_device* dev, usbd_ctlreq* req) {
    switch (req->bRequest) {
        case USB_DFU_DNLOAD:
            if (state == USB_DFU_STATE_DFU_ERROR)
                return usbd_fail;
            download(req);
            return usbd_ack;

        case USB_DFU_GETSTATUS:
            next_state();
            req->data[0] = status;
            req->data[1] = 0;       // poll timeout, 3 bytes
            req->data[2] = 0;
            req->data[3] = 0;
            req->data[4] = state;
            req->data[5] = 0;
            dev->status.data_count = 6;
            return usbd_ack;

        case USB_DFU_GETSTATE:
            req->data[0] = state;
            dev->status.data_count = 1;
            return usbd_ack;

        case USB_DFU_CLRSTATUS:
        case USB_DFU_ABORT:
            state  = USB_DFU_STATE_DFU_IDLE;
            status = USB_DFU_STATUS_OK;
            return usbd_ack;

        case USB_DFU_DETACH:
            NVIC_SystemReset();

        default:
            return usbd_fail;
    }
}

// The library handles the rest of the standard requests.
static usbd_respond interface_request(usbd_device* dev, usbd_ctlreq* req) {
    switch (req->bRequest) {
        case USB_STD_SET_INTERFACE:
            return req->wValue == 0 ? usbd_ack : usbd_fail;

        case USB_STD_GET_INTERFACE:
            req->data[0] = 0;
            dev->status.data_count = 1;
            return usbd_ack;

        default:
            return usbd_fail;
    }
}

static usbd_respond on_control(usbd_device* dev, usbd_ctlreq* req,
                               usbd_rqc_callback* callback)
{
    (void)callback;

    switch (req->bmRequestType & (USB_REQ_TYPE | USB_REQ_RECIPIENT)) {
        case USB_REQ_CLASS    | USB_REQ_INTERFACE: return dfu_request(dev, req);
        case USB_REQ_STANDARD | USB_REQ_INTERFACE: return interface_request(dev, req);
        default:                                   return usbd_fail;
    }
}

static usbd_respond on_descriptor(usbd_ctlreq* req, void** address, uint16_t* size) {
    const uint8_t* desc  = NULL;
    uint8_t        type  = req->wValue >> 8;
    uint8_t        index = req->wValue;

    if (type == USB_DTYPE_DEVICE)
        desc = (const uint8_t*)&device_desc;
    if (type == USB_DTYPE_CONFIGURATION)
        desc = (const uint8_t*)&config_desc;
    if (type == USB_DTYPE_STRING && index < sizeof(strings) / sizeof(strings[0]))
        desc = (const uint8_t*)strings[index];

    if (desc == NULL)
        return usbd_fail;

    // The first byte is the size. The configuration is several descriptors in a row.
    *address = (void*)desc;
    *size    = type == USB_DTYPE_CONFIGURATION ? sizeof(config_desc) : desc[0];
    return usbd_ack;
}

static usbd_respond on_config(usbd_device* dev, uint8_t config) {
    (void)dev;
    return config <= 1 ? usbd_ack : usbd_fail;
}

void dfu_init(void) {
    usbd_init(&usb, &usbd_hw, EP0_SIZE, buffer, sizeof(buffer));
    usbd_reg_control(&usb, on_control);
    usbd_reg_descr(&usb, on_descriptor);
    usbd_reg_config(&usb, on_config);
    usbd_enable(&usb, true);
    usbd_connect(&usb, true);
}

void dfu_poll(void) {
    usbd_poll(&usb);
}

bool dfu_done(void) {
    return done;
}

enum udfu_state dfu_state(void) {
    switch (state) {
        case USB_DFU_STATE_DFU_IDLE:  return UDFU_IDLE;
        case USB_DFU_STATE_DFU_ERROR: return UDFU_ERROR;
        default:                      return UDFU_BUSY;
    }
}
