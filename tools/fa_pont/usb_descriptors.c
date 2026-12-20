/*
 * fa_pont - descripteurs USB : un port série CDC-ACM, celui que reconnaît la
 * THEA1200 (pilote cdc_acm de son noyau Linux, vu comme /dev/ttyACM0).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
 */
#include "tusb.h"
#include "pico/unique_id.h"

#define USB_VID 0x2E8A        /* Raspberry Pi */
#define USB_PID 0x000A        /* Pico SDK CDC (stdio) : identifiant générique */

tusb_desc_device_t const desc_device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = USB_VID,
    .idProduct = USB_PID,
    .bcdDevice = 0x0110,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1
};

uint8_t const *tud_descriptor_device_cb(void) { return (uint8_t const *)&desc_device; }

enum { ITF_CDC = 0, ITF_CDC_DATA, ITF_TOTAL };
#define EP_NOTIF 0x81
#define EP_OUT   0x02
#define EP_IN    0x82
#define CONFIG_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)

uint8_t const desc_configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_TOTAL, 0, CONFIG_LEN, 0x80, 100),
    TUD_CDC_DESCRIPTOR(ITF_CDC, 4, EP_NOTIF, 8, EP_OUT, EP_IN, 64),
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index) { (void)index; return desc_configuration; }

static char numero[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
static char const *chaines[] = {
    (const char[]){ 0x09, 0x04 },   /* langue : anglais */
    "Fanou",
    "fa_pont THEA1200",
    numero,
    "fa_pont serie",
};

static uint16_t desc_str[32 + 1];

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;
    uint8_t n;
    if (index == 0) {
        memcpy(&desc_str[1], chaines[0], 2);
        n = 1;
    } else {
        const char *s;
        if (index >= sizeof(chaines) / sizeof(chaines[0])) return NULL;
        if (index == 3) pico_get_unique_board_id_string(numero, sizeof(numero));
        s = chaines[index];
        n = (uint8_t)strlen(s);
        if (n > 32) n = 32;
        for (uint8_t i = 0; i < n; i++) desc_str[1 + i] = s[i];
    }
    desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return desc_str;
}
