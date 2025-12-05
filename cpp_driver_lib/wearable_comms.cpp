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
      slot_index_(0),
      last_tx_cycle_(0xFFFFFFFF)   // add this member in the header
{}


// MODE_REQUEST, broadcast
bool wearable_comms::send_connection_request() {
    uint8_t payload[1 + 4];
    uint32_t now = ::millis();
    uint8_t idx = 0;
    payload[idx++] = wearable_id_;

    payload[idx++] = (now >> 24) & 0xFF;
    payload[idx++] = (now >> 16) & 0xFF;
    payload[idx++] = (now >> 8 ) & 0xFF;
    payload[idx++] = (now      ) & 0xFF;

    return send_packet_to(0xFF, MODE_REQUEST, payload, idx);
}


void wearable_comms::apply_sync(const DecodedPacket& pkt) {
    uint32_t now = ::millis();
    slot_index_ = pkt.time_slot;

    // Compute difference
    int32_t delta = (int32_t)pkt.sync_start_time - (int32_t)now;

    // (PREVENTS SLOT BEING CONTINUOUSLY PUSHED FORWARD)
    if (last_tx_cycle_ != 0xFFFFFFFF) {
        uint32_t cycle_now  = (now - start_time_ms_) / period_ms_;
        uint32_t cycle_sync = (pkt.sync_start_time - start_time_ms_) / period_ms_;

        if (cycle_sync <= last_tx_cycle_) {
            // This sync is for an old cycle → ignore
            return;
        }
    }

    // If difference is absurdly large, clamp
    if (abs(delta) > 1000) {
        delta = 500;
    }

    start_time_ms_ = now + delta;
    increment_ms_  = pkt.sync_increment;
    period_ms_     = pkt.sync_period;

    Serial.print("Wearable SYNC: new start_time = ");
    Serial.println(start_time_ms_);
}


bool wearable_comms::establish_connection(uint32_t timeout_ms) {
    if (!send_connection_request()) {
        Serial.println(F("Wearable: failed to send connection request"));
        return false;
    }
    if (!wait_for_ack_pid(get_last_pid(), timeout_ms)) {
        return false;
    }
    // SYNC may come separately; handled in process_incoming()
    return true;
}

void wearable_comms::process_incoming() {
    DecodedPacket pkt;
    while (receive_packet(pkt)) {
        if (!pkt.valid) continue;

        if (pkt.mode == MODE_SYNC) {
            Serial.println(F("Syncing..."));
            apply_sync(pkt);
        }
    }
}

bool wearable_comms::time_to_transmit(){
    if (period_ms_ == 0 || increment_ms_ == 0) return false;

    uint32_t now = ::millis();
    if (now < start_time_ms_) return false;

    uint32_t elapsed = now - start_time_ms_;
    
    if (period_ms_ == 0) return false;
    uint32_t cycle = elapsed % period_ms_;
    uint32_t cycle_index = elapsed / period_ms_;

    if (cycle_index == last_tx_cycle_) {
        return false;
    }

    uint32_t slot_start = slot_index_ * increment_ms_;
  
    if (slot_start >= period_ms_) {
        Serial.println(F("ERROR: Invalid slot timing"));
        return false;
    }
    
    uint32_t guard_ms = 100;
    uint32_t slot_end = slot_start + (increment_ms_ - guard_ms);

    if (cycle >= slot_start && cycle < slot_end) {
        last_tx_cycle_ = cycle_index;
        return true;
    }
    return false;
}

bool wearable_comms::send_gps_data(const GPSFix& fix) {
    Serial.println(F("Sending Data"));
    // if (!fix.valid || !fix.has_fix) {
    //     Serial.println(F("Wearable: no valid GPS fix"));
    //     return false;
    // }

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

        Serial.print(F("Wearable: DATA ACK timeout, retry "));
        Serial.println(attempt + 1);
    }
    return false;
}
