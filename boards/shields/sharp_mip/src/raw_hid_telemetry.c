/* SPDX-License-Identifier: MIT */

#include "raw_hid_telemetry.h"

#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/class/usb_hid.h>

#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

#include "../widgets/raw_hid_status.h"

#define REPORT_SIZE SHARP_MIP_RAW_HID_REPORT_SIZE
#define STALE_MS 125000

enum raw_hid_opcode {
    RAW_HID_TIME = 0xAA,
    RAW_HID_VOLUME = 0xAB,
    RAW_HID_LAYOUT = 0xAC,
    RAW_HID_ARTIST = 0xAD,
    RAW_HID_TITLE = 0xAE,
    RAW_HID_WEATHER = 0xAF,
    RAW_HID_COMPACT_MEDIA = 0xB0,
    RAW_HID_EXTENDED_MEDIA = 0xB1,
};

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT) ||                                          \
    IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA)
static void copy_printable(char *out, size_t capacity, const uint8_t *in, size_t len) {
    size_t written = 0;
    for (size_t i = 0; i < len && written < capacity - 1; i++) {
        if (in[i] >= 0x20 && in[i] <= 0x7E) {
            out[written++] = (char)in[i];
        }
    }
    while (written > 0 && out[written - 1] == ' ') {
        written--;
    }
    out[written] = '\0';
}
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
static void set_layout(struct sharp_mip_raw_hid_state *state, uint8_t index) {
    const char *token = CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUTS;
    uint8_t remaining = index;

    while (remaining > 0 && token != NULL) {
        const char *comma = strchr(token, ',');
        token = comma ? comma + 1 : NULL;
        remaining--;
    }
    state->layout[0] = '\0';
    if (token != NULL) {
        token += strspn(token, " \t\r\n\v\f");
        copy_printable(state->layout, sizeof(state->layout), (const uint8_t *)token,
                       strcspn(token, ","));
    }
    if (state->layout[0] == '\0') {
        snprintk(state->layout, sizeof(state->layout), "L%u", (unsigned int)index);
    }
}
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA)
static bool parse_media(struct sharp_mip_raw_hid_state *state, const uint8_t *report) {
    const uint8_t opcode = report[0];
    const uint8_t text_len = report[1];

    switch (opcode) {
    case RAW_HID_ARTIST:
    case RAW_HID_TITLE: {
        char *out = opcode == RAW_HID_ARTIST ? state->artist : state->title;
        if (text_len <= REPORT_SIZE - 2) {
            copy_printable(out, sizeof(state->title), report + 2, text_len);
            return true;
        }

        // macOS uses the title opcode with eight text bytes and zero report padding.
        const bool starts_with_text =
            (text_len >= 0x20 && text_len <= 0x7E) || (text_len >= 0xC2 && text_len <= 0xF4);
        if (opcode != RAW_HID_TITLE || !starts_with_text) {
            return false;
        }
        for (size_t i = 9; i < REPORT_SIZE; i++) {
            if (report[i] != 0) {
                return false;
            }
        }
        copy_printable(out, sizeof(state->title), report + 1, 8);
        return true;
    }
    case RAW_HID_COMPACT_MEDIA:
        copy_printable(state->compact_media, sizeof(state->compact_media), report + 1, 8);
        return true;
    case RAW_HID_EXTENDED_MEDIA:
        if (report[5] > 2 || report[6] > 21) {
            return false;
        }
        state->duration = (uint16_t)report[1] | (uint16_t)report[2] << 8;
        state->position = (uint16_t)report[3] | (uint16_t)report[4] << 8;
        state->playback_status = report[5];
        copy_printable(state->artist, sizeof(state->artist), report + 7, report[6]);
        state->fields |= SHARP_MIP_RAW_HID_HAS_PLAYBACK;
        return true;
    default:
        return false;
    }
}
#endif

bool sharp_mip_raw_hid_parse_report(struct sharp_mip_raw_hid_state *state, const uint8_t *buf,
                                    size_t len) {
    if (state == NULL || buf == NULL) {
        return false;
    }
    if (len == REPORT_SIZE + 1 && buf[0] == 0) {
        buf++;
        len--;
    }
    if (len != REPORT_SIZE) {
        return false;
    }

    switch (buf[0]) {
    case RAW_HID_TIME:
        if (buf[1] > 23 || buf[2] > 59) {
            return false;
        }
        state->hour = buf[1];
        state->minute = buf[2];
        state->fields |= SHARP_MIP_RAW_HID_HAS_TIME;
        break;
    case RAW_HID_VOLUME:
        if (buf[1] > 100) {
            return false;
        }
        state->volume = buf[1];
        state->fields |= SHARP_MIP_RAW_HID_HAS_VOLUME;
        break;
    case RAW_HID_LAYOUT:
        state->layout_index = buf[1];
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
        set_layout(state, state->layout_index);
#endif
        state->fields |= SHARP_MIP_RAW_HID_HAS_LAYOUT;
        break;
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER)
    case RAW_HID_WEATHER:
        state->temperature = buf[1] < 128 ? buf[1] : (int)buf[1] - 256;
        state->fields |= SHARP_MIP_RAW_HID_HAS_WEATHER;
        break;
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA)
    case RAW_HID_ARTIST:
    case RAW_HID_TITLE:
    case RAW_HID_COMPACT_MEDIA:
    case RAW_HID_EXTENDED_MEDIA:
        if (!parse_media(state, buf)) {
            return false;
        }
        break;
#endif
    default:
        return false;
    }

    state->connected = true;
    return true;
}

static struct k_spinlock telemetry_lock;
static struct sharp_mip_raw_hid_state latest;
static int64_t last_report_ms;

static bool is_stale(int64_t now) { return now - last_report_ms >= STALE_MS; }

void sharp_mip_raw_hid_get_snapshot(struct sharp_mip_raw_hid_state *out) {
    if (out == NULL) {
        return;
    }
    const bool usb_ready = zmk_usb_is_hid_ready();
    k_spinlock_key_t key = k_spin_lock(&telemetry_lock);
    *out = usb_ready && !is_stale(k_uptime_get()) ? latest : (struct sharp_mip_raw_hid_state){0};
    k_spin_unlock(&telemetry_lock, key);
}

static void expire_telemetry(struct k_work *work) {
    ARG_UNUSED(work);
    sharp_mip_raw_hid_status_notify();
}

K_WORK_DELAYABLE_DEFINE(expiry_work, expire_telemetry);

static void accept_output(const uint8_t *buf, size_t len) {
    k_spinlock_key_t key = k_spin_lock(&telemetry_lock);
    int64_t now = k_uptime_get();
    if (is_stale(now)) {
        latest = (struct sharp_mip_raw_hid_state){0};
    }
    bool accepted = sharp_mip_raw_hid_parse_report(&latest, buf, len);
    if (accepted) {
        last_report_ms = now;
    }
    k_spin_unlock(&telemetry_lock, key);

    if (accepted) {
        k_work_reschedule(&expiry_work, K_MSEC(STALE_MS));
        sharp_mip_raw_hid_status_notify();
    }
}

static int usb_connection_changed(const zmk_event_t *event) {
    ARG_UNUSED(event);
    k_spinlock_key_t key = k_spin_lock(&telemetry_lock);
    if (!zmk_usb_is_hid_ready()) {
        latest = (struct sharp_mip_raw_hid_state){0};
    }
    k_spin_unlock(&telemetry_lock, key);
    sharp_mip_raw_hid_status_notify();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sharp_mip_raw_hid, usb_connection_changed);
ZMK_SUBSCRIPTION(sharp_mip_raw_hid, zmk_usb_conn_state_changed);

BUILD_ASSERT(CONFIG_USB_HID_DEVICE_COUNT >= 2, "Sharp MIP Raw HID requires HID_1");
BUILD_ASSERT(CONFIG_HID_INTERRUPT_EP_MPS >= REPORT_SIZE, "HID endpoint must fit a 32-byte report");
BUILD_ASSERT(!IS_ENABLED(CONFIG_USB_DEVICE_INITIALIZE_AT_BOOT),
             "Sharp MIP Raw HID requires ZMK to enable USB");

static const uint8_t report_descriptor[] = {
    0x06, 0x60, 0xFF, /* Usage Page (0xFF60), a 16-bit HID item. */
    HID_USAGE(0x61),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),
    HID_LOGICAL_MIN8(0),
    HID_LOGICAL_MAX16(0xFF, 0),
    HID_REPORT_SIZE(8),
    HID_REPORT_COUNT(REPORT_SIZE),
    HID_USAGE(0x62),
    HID_INPUT(0x02),
    HID_USAGE(0x63),
    HID_OUTPUT(0x02),
    HID_END_COLLECTION,
};

static int set_report(const struct device *dev, struct usb_setup_packet *setup, int32_t *len,
                      uint8_t **data) {
    ARG_UNUSED(dev);
    if (setup == NULL || len == NULL || data == NULL || *data == NULL) {
        return -EINVAL;
    }
    if (setup->wValue != 0x0200) { /* Output report with no Report ID. */
        return -ENOTSUP;
    }
    if (*len != REPORT_SIZE && (*len != REPORT_SIZE + 1 || (*data)[0] != 0)) {
        return -EINVAL;
    }
    accept_output(*data, (size_t)*len);

    // Acknowledge the transfer even when the host sends a disabled provider's report.
    return 0;
}

#if IS_ENABLED(CONFIG_ENABLE_HID_INT_OUT_EP)
static void output_ready(const struct device *dev) {
    uint8_t report[CONFIG_HID_INTERRUPT_EP_MPS];
    uint32_t len;
    if (hid_int_ep_read(dev, report, sizeof(report), &len) == 0 && len <= sizeof(report)) {
        accept_output(report, len);
    }
}
#endif

static const struct hid_ops telemetry_ops = {
    .set_report = set_report,
#if IS_ENABLED(CONFIG_ENABLE_HID_INT_OUT_EP)
    .int_out_ready = output_ready,
#endif
};

static int raw_hid_init(void) {
    const struct device *dev = device_get_binding(CONFIG_USB_HID_DEVICE_NAME "_1");
    if (dev == NULL) {
        return -ENODEV;
    }
    usb_hid_register_device(dev, report_descriptor, sizeof(report_descriptor), &telemetry_ops);
    return usb_hid_init(dev);
}

/* HID class devices are ready after POST_KERNEL. Register before ZMK attaches USB. */
SYS_INIT(raw_hid_init, APPLICATION, 0);
