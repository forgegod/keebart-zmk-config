/* SPDX-License-Identifier: MIT */

#include "keebart_preset_common.h"
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_RECEIVER)
#include <zmk/peripheral_status_sync.h>
#include <zmk/events/central_battery_peripheral_state_changed.h>
#include <zmk/events/central_hid_indicators_peripheral_state_changed.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_LAYER_PERIPHERAL_SOURCE_SYNCED)
#include <zmk/events/layer_peripheral_state_changed.h>
#include <zmk/layer_peripheral.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_MODIFIERS_PERIPHERAL_SOURCE_SYNCED)
#include <zmk/events/modifiers_peripheral_state_changed.h>
#include <zmk/modifiers_peripheral.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_PROFILE_PERIPHERAL_SOURCE_SYNCED)
#include <zmk/events/profile_peripheral_state_changed.h>
#include <zmk/profile_peripheral.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL_SOURCE_SYNCED)
#include <zmk/events/wpm_peripheral_state_changed.h>
#include <zmk/wpm_peripheral.h>
#endif

/* The status module caches values across connections. A host output write or
 * an unrelated status event cannot establish the layer for this session. */
static bool status_received;
static bool layer_synced;

#if KEEBART_SPLIT_STATUS
static struct peripheral_power power_state(void) {
    return (struct peripheral_power){local_battery(), local_charging()};
}

static ssize_t read_power(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf,
                          uint16_t len, uint16_t offset) {
    struct peripheral_power power = power_state();
    return bt_gatt_attr_read(conn, attr, buf, len, offset, &power, sizeof(power));
}

static ssize_t write_output(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf,
                            uint16_t len, uint16_t offset, uint8_t flags) {
    if (offset || len != sizeof(struct central_output)) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const struct central_output *output = buf;
    if (output->transport > KSM_TRANSPORT_NONE) {
        return BT_GATT_ERR(BT_ATT_ERR_VALUE_NOT_ALLOWED);
    }
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    pending.transport = output->transport;
    pending.profiles_bonded = output->bonded & BIT_MASK(KSM_PROFILE_COUNT);
    pending.profiles_connected = output->connected & BIT_MASK(KSM_PROFILE_COUNT);
    pending.locks = output->caps_word & KSM_LOCK_CAPS_WORD;
    k_spin_unlock(&state_lock, key);
    request_frame();
    return len;
}

BT_GATT_SERVICE_DEFINE(keebart_status, BT_GATT_PRIMARY_SERVICE(KEEBART_UUID(0x9b23711a7020)),
                       BT_GATT_CHARACTERISTIC(KEEBART_STATUS_UUID,
                                              BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY |
                                                  BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                                              BT_GATT_PERM_READ_ENCRYPT |
                                                  BT_GATT_PERM_WRITE_ENCRYPT,
                                              read_power, write_output, NULL),
                       BT_GATT_CCC(NULL, BT_GATT_PERM_READ_ENCRYPT | BT_GATT_PERM_WRITE_ENCRYPT));

static void send_power(struct k_work *work) {
    struct peripheral_power power = power_state();
    bt_gatt_notify(NULL, &keebart_status.attrs[2], &power, sizeof(power));
}
static K_WORK_DEFINE(power_work, send_power);

static int power_changed(const zmk_event_t *eh) {
    if (zmk_split_bt_peripheral_is_connected()) {
        k_work_submit(&power_work);
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(keebart_power, power_changed);
#if IS_ENABLED(CONFIG_ZMK_BATTERY)
ZMK_SUBSCRIPTION(keebart_power, zmk_battery_state_changed);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(keebart_power, zmk_usb_conn_state_changed);
#endif
#endif

static void preset_snapshot(ksm_state_t *state) {
    state->peripheral_battery = local_battery();
    state->peripheral_charging = local_charging();
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    bool received = status_received;
    bool have_layer = layer_synced;
    k_spin_unlock(&state_lock, key);
    if (!state->peripheral_connected) {
        set_layer(state, 0, "OFFLINE");
        return;
    }
    if (!have_layer) {
        set_layer(state, 0, "SYNCING");
    }
    if (!received) {
        return;
    }
#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_RECEIVER)
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL_SOURCE_SYNCED)
    state->wpm = zmk_wpm_peripheral_get_state();
#endif
#if IS_ENABLED(CONFIG_ZMK_LAYER_PERIPHERAL_SOURCE_SYNCED)
    if (have_layer) {
        struct zmk_layer_peripheral_state layer = zmk_layer_peripheral_get_state();
        set_layer(state, layer.index, layer.label);
    }
#endif
#if IS_ENABLED(CONFIG_ZMK_MODIFIERS_PERIPHERAL_SOURCE_SYNCED)
    state->mods = keebart_mods(zmk_modifiers_peripheral_get_state());
#endif
#if IS_ENABLED(CONFIG_ZMK_PROFILE_PERIPHERAL_SOURCE_SYNCED)
    struct zmk_profile_peripheral_state profile = zmk_profile_peripheral_get_state();
    if (profile.index < KSM_PROFILE_COUNT) {
        state->active_profile = profile.index;
        uint8_t bit = BIT(profile.index);
        state->profiles_bonded = (state->profiles_bonded & ~bit) | (profile.bonded ? bit : 0);
        state->profiles_connected =
            (state->profiles_connected & ~bit) | (profile.connected ? bit : 0);
    }
#endif
#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_CENTRAL_BATTERY)
    state->central_battery = zmk_peripheral_status_sync_get_central_battery();
    state->central_charging = zmk_peripheral_status_sync_get_central_battery_charging();
#endif
#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_HID_INDICATORS)
    state->locks |= zmk_peripheral_status_sync_get_hid_indicators() &
                    (KSM_LOCK_NUM | KSM_LOCK_CAPS | KSM_LOCK_SCROLL);
#endif
#endif
}

static void preset_event(const zmk_event_t *eh) {
    const struct zmk_split_peripheral_status_changed *link =
        as_zmk_split_peripheral_status_changed(eh);
    if (link) {
        pending.peripheral_connected = link->connected;
    }
    if (link && !link->connected) {
        status_received = false;
        layer_synced = false;
        pending.transport = KSM_TRANSPORT_NONE;
        pending.profiles_bonded = pending.profiles_connected = pending.locks = pending.wpm = 0;
        memset(pending.wpm_history, 0, sizeof(pending.wpm_history));
    }
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL_SOURCE_SYNCED)
    const struct zmk_wpm_peripheral_state_changed *wpm = as_zmk_wpm_peripheral_state_changed(eh);
    if (wpm) {
        sample_wpm(wpm->state);
        if (wpm->state) {
            last_input_ms = k_uptime_get_32();
        }
    }
#endif
}

ZMK_SUBSCRIPTION(keebart, zmk_split_peripheral_status_changed);

#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_RECEIVER)
static int synced_event(const zmk_event_t *eh) {
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    if (pending.peripheral_connected) {
        status_received = true;
#if IS_ENABLED(CONFIG_ZMK_LAYER_PERIPHERAL_SOURCE_SYNCED)
        if (as_zmk_layer_peripheral_state_changed(eh)) {
            layer_synced = true;
        }
#endif
        preset_event(eh);
    }
    k_spin_unlock(&state_lock, key);
    request_frame();
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(keebart_sync, synced_event);
#if IS_ENABLED(CONFIG_ZMK_LAYER_PERIPHERAL_SOURCE_SYNCED)
ZMK_SUBSCRIPTION(keebart_sync, zmk_layer_peripheral_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_MODIFIERS_PERIPHERAL_SOURCE_SYNCED)
ZMK_SUBSCRIPTION(keebart_sync, zmk_modifiers_peripheral_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_PROFILE_PERIPHERAL_SOURCE_SYNCED)
ZMK_SUBSCRIPTION(keebart_sync, zmk_profile_peripheral_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL_SOURCE_SYNCED)
ZMK_SUBSCRIPTION(keebart_sync, zmk_wpm_peripheral_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_CENTRAL_BATTERY)
ZMK_SUBSCRIPTION(keebart_sync, zmk_central_battery_peripheral_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_HID_INDICATORS)
ZMK_SUBSCRIPTION(keebart_sync, zmk_central_hid_indicators_peripheral_state_changed);
#endif
#endif
