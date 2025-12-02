// drone_comms.cpp
#include "drone_comms.h"

using std::vector;

drone_comms::drone_comms(uint8_t drone_id,
                         SX1262* radio_module,
                         uint16_t crc_seed)
    : comm_link(drone_id, radio_module, 1, crc_seed),
      period_ms_(30000),      // 30 s cycle
      increment_ms_(30000),
      sync_start_ms_(0),
      max_devices_(8)
{}

WearableState* drone_comms::find_device(uint8_t id) {
    for (auto& d : devices_) {
        if (d.id == id) return &d;
    }
    return nullptr;
}

bool drone_comms::add_device(uint8_t id) {
    if (devices_.size() >= max_devices_) {
        Serial.println(F("Drone: max devices reached"));
        return false;
    }
    if (find_device(id)) {
        Serial.println(F("Drone: device already present"));
        return true;
    }

    WearableState st{};
    st.id = id;
    st.slot_index = devices_.size();  // assign next slot
    st.last_rx_time_ms = millis();
    devices_.push_back(st);
    update_increment();

    Serial.print(F("Drone: added wearable "));
    Serial.print(id);
    Serial.print(F(" slot="));
    Serial.println(st.slot_index);

    return true;
}

void drone_comms::update_increment() {
    if (devices_.empty()) {
        increment_ms_ = period_ms_;
    } else {
        increment_ms_ = period_ms_ / devices_.size();
    }
}

bool drone_comms::send_ack(uint8_t wearable_id,
                           uint8_t from_pid,
                           uint8_t slot_index) {
    uint8_t payload[1 + 2];
    uint8_t idx = 0;

    payload[idx++] = wearable_id;
    payload[idx++] = from_pid;
    payload[idx++] = slot_index;

    return send_packet_to(wearable_id, MODE_ACK, payload, idx);
}

bool drone_comms::send_sync_to_all() {
    if (devices_.empty()) return true;

    sync_start_ms_ = millis() + 500; // next cycle start in 0.5s

    uint8_t payload[1 + 12];
    uint8_t idx = 0;

    payload[idx++] = 0xFF;  // wearable_id wildcard

    uint32_t start = sync_start_ms_;
    uint32_t inc   = increment_ms_;
    uint32_t per   = period_ms_;

    payload[idx++] = (start >> 24) & 0xFF;
    payload[idx++] = (start >> 16) & 0xFF;
    payload[idx++] = (start >> 8 ) & 0xFF;
    payload[idx++] = (start      ) & 0xFF;

    payload[idx++] = (inc >> 24) & 0xFF;
    payload[idx++] = (inc >> 16) & 0xFF;
    payload[idx++] = (inc >> 8 ) & 0xFF;
    payload[idx++] = (inc      ) & 0xFF;

    payload[idx++] = (per >> 24) & 0xFF;
    payload[idx++] = (per >> 16) & 0xFF;
    payload[idx++] = (per >> 8 ) & 0xFF;
    payload[idx++] = (per      ) & 0xFF;

    Serial.print(F("Drone: sending SYNC start="));
    Serial.print(start);
    Serial.print(F(" inc="));
    Serial.print(inc);
    Serial.print(F(" per="));
    Serial.println(per);

    return send_packet_to(0xFF, MODE_SYNC, payload, idx);
}

void drone_comms::handle_conn_request(const DecodedPacket& pkt) {
    uint8_t wid = pkt.wearable_id;
    if (!add_device(wid)){
        Serial.println("Cannot add device!");
        return;
    }

    WearableState* d = find_device(wid);
    if (!d) return;

    send_ack(wid, pkt.packet_id, d->slot_index);

    // Optionally send a fresh sync whenever topology changes
    send_sync_to_all();
}

void drone_comms::handle_data(const DecodedPacket& pkt) {
    uint8_t wid = pkt.wearable_id;
    WearableState* d = find_device(wid);
    if (!d) {
        if (!add_device(wid)) return;
        d = find_device(wid);
        if (!d) return;
    }

    d->last_rx_time_ms  = millis();
    d->last_timestamp_s = pkt.timestamp;
    d->last_lat_mag     = pkt.lat_mag;
    d->last_lat_dir     = pkt.lat_dir;
    d->last_lon_mag     = pkt.lon_mag;
    d->last_lon_dir     = pkt.lon_dir;
    d->last_altitude    = pkt.altitude;

    Serial.print(F("Drone: DATA from "));
    Serial.print(wid);
    Serial.print(F(" RSSI="));
    Serial.print(pkt.rssi);
    Serial.print(F(" SNR="));
    Serial.println(pkt.snr);

    // ACK the data
    send_ack(wid, pkt.packet_id, d->slot_index);
}

void drone_comms::process_incoming() {
    DecodedPacket pkt;
    while (receive_packet(pkt)) {
        if (!pkt.valid || !pkt.crc_ok) continue;
        Serial.println("Packet Received....");
        switch (pkt.mode) {
            case MODE_REQUEST:
                handle_conn_request(pkt);
                break;
            case MODE_DATA:
                handle_data(pkt);
                break;
            case MODE_SYNC:
                // future: multi-drone?
                break;
            case MODE_ACK:
                // drone usually sends ACK, not receives it
                break;
        }
    }
}

void drone_comms::check_timeouts(uint32_t timeout_ms) {
    uint32_t now = millis();
    for (auto& d : devices_) {
        if (now - d.last_rx_time_ms > timeout_ms) {
            on_wearable_timeout(d);
        }
    }
}

// hook into your control layer here
void drone_comms::on_wearable_timeout(const WearableState& st) {
    Serial.print(F("Drone: wearable "));
    Serial.print(st.id);
    Serial.println(F(" timed out – DEPLOY to last known location!"));

    // here is where you call into your control stack:
    //   control_go_to(st.last_lat_mag, st.last_lat_dir,
    //                 st.last_lon_mag, st.last_lon_dir,
    //                 st.last_altitude);
}