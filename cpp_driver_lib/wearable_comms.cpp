// wearable_comms.cpp
#include "wearable_comms.h"

wearable_comms::wearable_comms(uint8_t wearable_id,
                               SX1262* radio_module)
    : comm_link(wearable_id, radio_module, 1),
      wearable_id_(wearable_id),
      start_time_ms_(0),
      increment_ms_(0),
      period_ms_(0),
      drone_id_(0xFF),
      slot_index_(0)
{}


// MODE_REQUEST, broadcast
bool wearable_comms::send_connection_request() {
    uint8_t payload[5];
    uint32_t now = millis();
    uint8_t idx = 0;
    payload[idx++] = wearable_id_;

    payload[idx++] = (now >> 24) & 0xFF;
    payload[idx++] = (now >> 16) & 0xFF;
    payload[idx++] = (now >> 8 ) & 0xFF;
    payload[idx++] = (now      ) & 0xFF;

    return send_packet_to(0xFF, MODE_REQUEST, payload, idx);
}

bool wearable_comms::wait_for_ack(uint32_t timeout_ms) {
    uint32_t t0 = millis();
    DecodedPacket pkt;

    while (millis() - t0 < timeout_ms) {
        if (receive_packet(pkt) && pkt.valid) {

            if (pkt.mode == MODE_ACK &&
                pkt.device_id == wearable_id_) {

                drone_id_ = pkt.device_id;     // ack came from drone
                slot_index_ = pkt.ack_slot; // assigned time slot

                Serial.print(F("Wearable: got ACK from drone "));
                Serial.print(drone_id_);
                Serial.print(F(" slot="));
                Serial.println(slot_index_);
                return true;
            }
            if (pkt.mode == MODE_SYNC &&
                (pkt.device_id == wearable_id_ ||
                 pkt.device_id == 0xFF)) {
                apply_sync(pkt);
                return true;
            }
        }
    }
    Serial.println(F("Wearable: ACK wait timeout"));
    return false;
}

void wearable_comms::apply_sync(const DecodedPacket& pkt) {
    start_time_ms_ = pkt.sync_start_time;
    increment_ms_  = pkt.sync_increment;
    period_ms_     = pkt.sync_period;

    Serial.print(F("Wearable: SYNC start="));
    Serial.print(start_time_ms_);
    Serial.print(F(" inc="));
    Serial.print(increment_ms_);
    Serial.print(F(" per="));
    Serial.println(period_ms_);
}

bool wearable_comms::establish_connection(uint32_t timeout_ms) {

    if (!send_connection_request()) {
        Serial.println(F("Wearable: failed to send connection request"));
        return false;
    }
    if (!wait_for_ack(timeout_ms)) {
        return false;
    }
    // SYNC may come separately; handled in process_incoming()
    return true;
}

void wearable_comms::process_incoming() {
    DecodedPacket pkt;
    while (receive_packet(pkt)) {
        if (!pkt.valid) continue;

        if (pkt.mode == MODE_SYNC &&
            (pkt.device_id == wearable_id_ ||
             pkt.device_id == 0xFF)) {
            apply_sync(pkt);
        }
        // You could also track per-packet ACK stats here if desired.
    }
}

bool wearable_comms::time_to_transmit() const {
    if (period_ms_ == 0 || increment_ms_ == 0) return false;

    uint32_t now = millis();
    if (now < start_time_ms_) return false;

    uint32_t elapsed = now - start_time_ms_;
    uint32_t cycle   = elapsed % period_ms_;

    // slot window
    uint32_t slot_start = slot_index_ * increment_ms_;
    uint32_t slot_end   = slot_start + 20;  // 20 ms window; tune as needed

    return (cycle >= slot_start && cycle < slot_end);
}

bool wearable_comms::send_gps_data(const GPSFix& fix) {
    if (!fix.valid || !fix.has_fix) {
        Serial.println(F("Wearable: no valid GPS fix"));
        return false;
    }

    uint8_t payload[1 + 4 + 3 + 3 + 2];
    uint8_t idx = 0;

    payload[idx++] = wearable_id_;

    payload[idx++] = (fix.epoch_s >> 24) & 0xFF;
    payload[idx++] = (fix.epoch_s >> 16) & 0xFF;
    payload[idx++] = (fix.epoch_s >> 8 ) & 0xFF;
    payload[idx++] = (fix.epoch_s      ) & 0xFF;

    uint32_t lat_pack = (fix.lat_mag << 1) | (fix.lat_dir & 0x01);
    payload[idx++] = (lat_pack >> 16) & 0xFF;
    payload[idx++] = (lat_pack >> 8 ) & 0xFF;
    payload[idx++] = (lat_pack      ) & 0xFF;

    uint32_t lon_pack = (fix.lon_mag << 1) | (fix.lon_dir & 0x01);
    payload[idx++] = (lon_pack >> 16) & 0xFF;
    payload[idx++] = (lon_pack >> 8 ) & 0xFF;
    payload[idx++] = (lon_pack      ) & 0xFF;

    payload[idx++] = (fix.altitude_m >> 8) & 0xFF;
    payload[idx++] = (fix.altitude_m      ) & 0xFF;

    uint8_t dest = (drone_id_ == 0xFF) ? 0xFF : drone_id_;
    return send_packet_to(dest, MODE_DATA, payload, idx);
}

bool wearable_comms::wait_for_ack_pid(uint8_t expected_pid,
                                      uint16_t timeout_ms) {
    uint32_t t0 = millis();
    DecodedPacket pkt;

    while (millis() - t0 < timeout_ms) {
        if (receive_packet(pkt) && pkt.valid) {
            if (pkt.mode == MODE_ACK &&
                pkt.device_id == wearable_id_ &&
                pkt.ack_pid == expected_pid) {
                Serial.print(F("Wearable: got data ACK pid="));
                Serial.println(expected_pid);
                return true;
            }
            if (pkt.mode == MODE_SYNC &&
                (pkt.device_id == wearable_id_ ||
                 pkt.device_id == 0xFF)) {
                apply_sync(pkt);
            }
        }
    }
    return false;
}

// reliable wrapper
bool wearable_comms::send_gps_data_reliable(const GPSFix& fix,
                                            uint8_t max_retries,
                                            uint16_t ack_timeout_ms) {
    for (uint8_t attempt = 0; attempt <= max_retries; ++attempt) {
        uint8_t pid_before = get_last_pid();
        if (!send_gps_data(fix)) return false;

        if (wait_for_ack_pid(pid_before, ack_timeout_ms)) {
            return true;
        }

        Serial.print(F("Wearable: ACK timeout, retry "));
        Serial.println(attempt + 1);
    }
    return false;
}
