/* SPDX-License-Identifier: MIT */

#include "keebart_preset_common.h"
#include <zmk/endpoints.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/modifiers_state_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/hid.h>
#include <zmk/hid_indicators.h>
#include <zmk/keymap.h>
#include <zmk/wpm.h>
#if IS_ENABLED(CONFIG_ZMK_BLE)
#include <zmk/ble.h>
#include <zmk/events/ble_active_profile_changed.h>
#endif

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE)
#include <zephyr/bluetooth/conn.h>
static struct bt_conn *peer;
#if KEEBART_SPLIT_STATUS
/* These boards have one split peer. Never discover services on host connections. */
static const struct bt_uuid *const status_uuid = KEEBART_STATUS_UUID;
static struct bt_gatt_read_params read_power;
static struct bt_gatt_subscribe_params subscription;
static uint16_t status_handle;
static struct central_output last_output;
static uint8_t retries;
static void discover_power(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(power_work, discover_power);

/* Split discovery competes for ATT buffers on reconnect. Retry after 200,
 * 400, 800, 1600 and 3200 ms, sharing one budget across read and CCC write. */
static void retry_power(struct bt_conn *conn) {
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    if (conn == peer && retries < 5) {
        k_work_reschedule(&power_work, K_MSEC(200U << retries));
        retries++;
    }
    k_spin_unlock(&state_lock, key);
}

static bool receive_power(struct bt_conn *conn, const struct peripheral_power *power) {
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    bool current = conn == peer;
    if (current) {
        pending.peripheral_battery = power->level <= 100 ? power->level : KSM_BATTERY_UNKNOWN;
        pending.peripheral_charging = power->charging != 0;
    }
    k_spin_unlock(&state_lock, key);
    if (current) {
        request_frame();
    }
    return current;
}

static uint8_t power_notify(struct bt_conn *conn, struct bt_gatt_subscribe_params *params,
                            const void *data, uint16_t length) {
    /* Zephyr also reports a failed CCC write here with NULL data. Only the
     * subscribe completion schedules a retry for that failure. */
    if (!data || (length == sizeof(struct peripheral_power) && !receive_power(conn, data))) {
        return BT_GATT_ITER_STOP;
    }
    return BT_GATT_ITER_CONTINUE;
}

static void power_subscribed(struct bt_conn *conn, uint8_t err,
                             struct bt_gatt_subscribe_params *params) {
    if (err) {
        retry_power(conn);
        return;
    }
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    bool current = conn == peer;
    if (current) {
        status_handle = params->value_handle;
        last_output.transport = UINT8_MAX;
    }
    k_spin_unlock(&state_lock, key);
    if (current) {
        request_frame();
    }
}

static uint8_t power_found(struct bt_conn *conn, uint8_t err, struct bt_gatt_read_params *params,
                           const void *data, uint16_t length) {
    if (err || !data || length != sizeof(struct peripheral_power)) {
        retry_power(conn);
        return BT_GATT_ITER_STOP;
    }
    if (!receive_power(conn, data)) {
        return BT_GATT_ITER_STOP;
    }
    uint16_t handle = params->by_uuid.start_handle;
    subscription.notify = power_notify;
    subscription.subscribe = power_subscribed;
    subscription.value = BT_GATT_CCC_NOTIFY;
    subscription.min_security = BT_SECURITY_L2;
    subscription.value_handle = handle;
    subscription.ccc_handle = handle + 1; /* CCC immediately follows our value. */
    atomic_set_bit(subscription.flags, BT_GATT_SUBSCRIBE_FLAG_VOLATILE);
    if (bt_gatt_subscribe(conn, &subscription)) {
        retry_power(conn);
    }
    return BT_GATT_ITER_STOP;
}

static void discover_power(struct k_work *work) {
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    struct bt_conn *conn = peer ? bt_conn_ref(peer) : NULL;
    k_spin_unlock(&state_lock, key);
    if (!conn) {
        return;
    }
    read_power.func = power_found;
    read_power.by_uuid.uuid = status_uuid;
    read_power.by_uuid.start_handle = BT_ATT_FIRST_ATTRIBUTE_HANDLE;
    read_power.by_uuid.end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE;
    if (bt_gatt_read(conn, &read_power)) {
        retry_power(conn);
    }
    bt_conn_unref(conn);
}

#endif

static void secured(struct bt_conn *conn, bt_security_t level, enum bt_security_err err) {
    struct bt_conn_info info;
    if (err || level < BT_SECURITY_L2 || bt_conn_get_info(conn, &info)) {
        return;
    }
    if (info.role != BT_CONN_ROLE_CENTRAL) {
        request_frame();
        return;
    }
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    if (peer) {
        k_spin_unlock(&state_lock, key);
        return;
    }
    peer = bt_conn_ref(conn);
    pending.peripheral_connected = true;
#if KEEBART_SPLIT_STATUS
    retries = 0;
    /* Give the keyboard split service first access to ATT buffers. */
    k_work_reschedule(&power_work, K_MSEC(100));
#endif
    k_spin_unlock(&state_lock, key);
    request_frame();
}

static void disconnected(struct bt_conn *conn, uint8_t reason) {
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    bool split = peer == conn;
    if (split) {
        peer = NULL;
#if KEEBART_SPLIT_STATUS
        status_handle = 0;
        k_work_cancel_delayable(&power_work);
#endif
        pending.peripheral_connected = false;
        pending.peripheral_battery = KSM_BATTERY_UNKNOWN;
        pending.peripheral_charging = false;
    }
    k_spin_unlock(&state_lock, key);
    if (split) {
        bt_conn_unref(conn);
    }
    request_frame();
}

BT_CONN_CB_DEFINE(keebart_link) = {.security_changed = secured, .disconnected = disconnected};

#endif

#if KEEBART_SPLIT_STATUS
static void sync_output(const ksm_state_t *state) {
    struct central_output output = {state->transport, state->profiles_bonded,
                                    state->profiles_connected, state->locks & KSM_LOCK_CAPS_WORD};
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    uint16_t handle = status_handle;
    struct bt_conn *conn =
        peer && handle && memcmp(&output, &last_output, sizeof(output)) ? bt_conn_ref(peer) : NULL;
    k_spin_unlock(&state_lock, key);
    if (conn) {
        if (!bt_gatt_write_without_response(conn, handle, &output, sizeof(output), false)) {
            key = k_spin_lock(&state_lock);
            if (conn == peer) {
                last_output = output;
            }
            k_spin_unlock(&state_lock, key);
        }
        bt_conn_unref(conn);
    }
}
#endif

static void preset_snapshot(ksm_state_t *state) {
    state->wpm = zmk_wpm_get_state();
    state->central_battery = local_battery();
    state->central_charging = local_charging();
    state->transport = zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB ? KSM_TRANSPORT_USB
                                                                               : KSM_TRANSPORT_BLE;
#if IS_ENABLED(CONFIG_ZMK_BLE)
    state->active_profile = zmk_ble_active_profile_index();
    for (unsigned i = 0; i < MIN(KSM_PROFILE_COUNT, ZMK_BLE_PROFILE_COUNT); i++) {
        if (!zmk_ble_profile_is_open(i)) {
            state->profiles_bonded |= BIT(i);
        }
        if (zmk_ble_profile_is_connected(i)) {
            state->profiles_connected |= BIT(i);
        }
    }
#endif
    uint8_t index = zmk_keymap_highest_layer_active();
    set_layer(state, index, zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index)));
    state->mods =
        keebart_mods(zmk_hid_get_explicit_mods() | zmk_hid_get_keyboard_report()->body.modifiers);
    state->locks =
        zmk_hid_indicators_get_current_profile() & (KSM_LOCK_NUM | KSM_LOCK_CAPS | KSM_LOCK_SCROLL);
#if DT_HAS_COMPAT_STATUS_OKAY(zmk_behavior_caps_word)
    /* v0.3 has no getter. Its caps-word device data consists of one active bool. */
#define CAPS_WORD_DEVICE(node) DEVICE_DT_GET(node),
    static const struct device *const devices[] = {
        DT_FOREACH_STATUS_OKAY(zmk_behavior_caps_word, CAPS_WORD_DEVICE)};
    for (unsigned i = 0; i < ARRAY_SIZE(devices); i++) {
        if (device_is_ready(devices[i]) && *(const bool *)devices[i]->data) {
            state->locks |= KSM_LOCK_CAPS_WORD;
        }
    }
#endif
#if KEEBART_SPLIT_STATUS
    sync_output(state);
#endif
}

static void preset_event(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev && ev->state) {
        memset(pending.last_key, 0, sizeof(pending.last_key));
        keebart_format_key_label(ev->usage_page, ev->keycode, pending.last_key,
                                 sizeof(pending.last_key));
        last_input_ms = k_uptime_get_32();
    }
    const struct zmk_wpm_state_changed *wpm = as_zmk_wpm_state_changed(eh);
    if (wpm) {
        sample_wpm(wpm->state);
    }
}

ZMK_SUBSCRIPTION(keebart, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(keebart, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(keebart, zmk_keycode_state_changed);
ZMK_SUBSCRIPTION(keebart, zmk_modifiers_state_changed);
ZMK_SUBSCRIPTION(keebart, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(keebart, zmk_wpm_state_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(keebart, zmk_ble_active_profile_changed);
#endif
