// comm_link.cpp
#include "comm_link.h"

// static
comm_link* comm_link::active_link_ = nullptr;

comm_link::comm_link(uint8_t node_id,
                     SX1262* radio_module,
                     uint8_t version)
    : radio_(*radio_module),
      node_id_(node_id),
      pid_(0),
      version_(version & 0x0F),
      has_packet_(false)
{
    active_link_ = this;
}


bool comm_link::startUp() {
    // --- LoRa configuration (tune as desired) ---
    // 915 MHz, BW 125 kHz, SF 10, CR 4/7, sync word, 17 dBm, 8-symbol preamble
    // int16_t state = radio_.begin(915.0, 125.0, 10, 7, 0x12, 17, 8);
    // if (state != RADIOLIB_ERR_NONE) {
    //     Serial.print(F("Radio init failed, code = "));
    //     Serial.println(state);
    // }

    int16_t state = radio_.begin(915.0, 500.0, 7, 5, 0x12, 15, 8, 0.0);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print("Radio init failed, code = ");
        Serial.println(state);
        return false;
    }

    radio_.setCRC(true);
    radio_.setPacketReceivedAction(on_packet_static);
    radio_.startReceive();

    return true;
}


// static ISR trampoline
void comm_link::on_packet_static() {
    if (active_link_) {
        active_link_->on_packet_isr();
    }
}

// instance ISR handler
void comm_link::on_packet_isr() {
    has_packet_ = true;
}

// Build header + payload
void comm_link::create_packet(uint8_t dest,
                              uint8_t mode,
                              const uint8_t* payload,
                              uint8_t plen,
                              uint8_t* out_buf,
                              uint8_t& out_len) {

    uint8_t idx = 0;

    out_buf[idx++] = (version_ << 4) | (pid_ & 0x0F);
    out_buf[idx++] = dest;
    out_buf[idx++] = mode;


    // Payload (may be empty)
    if (plen > 0) {
        memcpy(&out_buf[idx], payload, plen);
        idx += plen;
    }

    out_len = idx;
}



bool comm_link::send_packet_to(uint8_t dest,
                               uint8_t mode,
                               const uint8_t* payload,
                               uint8_t plen) {
    uint8_t buf[64];
    uint8_t len = 0;
    create_packet(dest, mode, payload, plen, buf, len);
    Serial.print("TX [");
    Serial.print(len);
    Serial.println("]");

    int16_t state = radio_.transmit(buf, len);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print("TX failed, err=");
        Serial.println(state);
        radio_.startReceive();
        return false;
    }

    pid_ = (pid_ + 1) & 0x0F;
    radio_.startReceive();

    return true;
}

// High-level RX + decode
bool comm_link::receive_packet(DecodedPacket& out) {
    if (!has_packet_) {
        // Serial.println("No packet found");
        return false;
    }

    has_packet_ = false;

    uint8_t buf[64];
    size_t len = radio_.getPacketLength();

    if (len > sizeof(buf)) {
        len = sizeof(buf);
    }

    int16_t state = radio_.readData(buf, len);
    radio_.startReceive();

    if (state != RADIOLIB_ERR_NONE) {
        Serial.print(F("RX readData error="));
        Serial.println(state);
        out.valid = false;
        return false;
    }

    if (len < 3) {
        out.valid = false;
        return false;
    }

    uint8_t idx = 0;

    // --- Header ---
    uint8_t header0 = buf[idx++];
    out.version     = header0 >> 4;
    out.packet_id   = header0 & 0x0F;
    out.dest        = buf[idx++];
    out.mode        = buf[idx++];

    // RSSI/SNR
    out.rssi = radio_.getRSSI();
    out.snr  = radio_.getSNR();

        // Destination filter
    if (out.dest != node_id_ && out.dest != 0xFF) {
        out.valid = false;
        return false;
    }

    // Version check
    if (out.version != version_) {
        out.valid = false;
        return false;
    }

    uint8_t temp_device_id = 0xFF;
    uint8_t payload_len = len - idx;
    out.valid = true;

        switch (out.mode) {
        case MODE_DATA:
        case MODE_REQUEST:
        case MODE_SYNC:
        case MODE_ACK:
            if (payload_len >= 1) {
                temp_device_id = buf[idx];  // First byte is always device_id
            }
            break;
        case MODE_CONFIRM:
            if (payload_len >= 1) {
                temp_device_id = buf[idx];  // station_id
            }
            break;
        case MODE_ALERT:
            if (payload_len >= 1) {
                temp_device_id = buf[idx];  // drone_id
            }
            break;
    }

    // FILTER: Ignore packets from ourselves
    if (temp_device_id == node_id_) {
        // Serial.println(F("Ignoring own packet"));
        out.valid = false;
        return false;
    }

    switch (out.mode) {

        // -------------------------------------------------
        // MODE_DATA: wearable → drone GPS packet
        // Payload:
        // [0] wearable_id
        // [1..4] timestamp
        // [5..7] lat_pack
        // [8..10] lon_pack
        // [11..12] altitude
        // -------------------------------------------------
        case MODE_DATA: {

            if (payload_len < 1 + 4 + 3 + 3 + 2) {
                Serial.println(F("RX DATA length error"));
                out.valid = false;
                break;
            }

            out.device_id = buf[idx++];

            out.timestamp =
                ((uint32_t)buf[idx]   << 24) |
                ((uint32_t)buf[idx+1] << 16) |
                ((uint32_t)buf[idx+2] << 8 ) |
                ((uint32_t)buf[idx+3]);
            idx += 4;

            uint32_t lat_pack =
                ((uint32_t)buf[idx]   << 16) |
                ((uint32_t)buf[idx+1] << 8 ) |
                ((uint32_t)buf[idx+2]);
            idx += 3;
            out.lat_dir = lat_pack & 0x01;
            out.lat_mag = lat_pack >> 1;

            uint32_t lon_pack =
                ((uint32_t)buf[idx]   << 16) |
                ((uint32_t)buf[idx+1] << 8 ) |
                ((uint32_t)buf[idx+2]);
            idx += 3;
            out.lon_dir = lon_pack & 0x01;
            out.lon_mag = lon_pack >> 1;

            out.altitude =
                ((uint16_t)buf[idx]   << 8) |
                ((uint16_t)buf[idx+1]);
            idx += 2;

            break;
        }

        // -------------------------------------------------
        // MODE_ACK: drone → wearable
        // Payload:
        // [0] drone_id (we reuse wearable_id field)
        // [1] ack_pid
        // [2] ack_slot
        // [3..6] timestamp
        // -------------------------------------------------
        case MODE_ACK: {
            if (payload_len < 1 + 1) {
                Serial.println(F("RX ACK length error"));
                out.valid = false;
                break;
            }

            Serial.println("ACK Received");

            out.device_id = buf[idx++];  // drone_id
            out.ack_pid = buf[idx++];
            break;
        }

        // -------------------------------------------------
        // MODE_REQUEST: wearable → drone connection request
        // Payload:
        // [0] wearable_id
        // [1..4] timestamp
        // -------------------------------------------------
        case MODE_REQUEST: {
            if (payload_len < 1 + 4) {
                Serial.println(F("RX REQ length error"));
                out.valid = false;
                break;
            }

            out.device_id = buf[idx++];

            out.timestamp =
                ((uint32_t)buf[idx]   << 24) |
                ((uint32_t)buf[idx+1] << 16) |
                ((uint32_t)buf[idx+2] << 8 ) |
                ((uint32_t)buf[idx+3]);
            idx += 4;

            break;
        }

        // -------------------------------------------------
        // MODE_SYNC: drone → all wearables
        // Payload (current version, no extra timestamp):
        // [0] drone_id
        // [1..4] sync_start_time
        // [5..8] sync_increment
        // [9..12] sync_period
        // -------------------------------------------------
        case MODE_SYNC: {
            if (payload_len < 1 + 4 + 4 + 4) {
                Serial.println(F("RX SYNC length error"));
                out.valid = false;
                break;
            }

            out.device_id = buf[idx++];  // drone_id

            out.sync_start_time =
                ((uint32_t)buf[idx]   << 24) |
                ((uint32_t)buf[idx+1] << 16) |
                ((uint32_t)buf[idx+2] << 8 ) |
                ((uint32_t)buf[idx+3]);
            idx += 4;

            out.sync_increment =
                ((uint32_t)buf[idx]   << 24) |
                ((uint32_t)buf[idx+1] << 16) |
                ((uint32_t)buf[idx+2] << 8 ) |
                ((uint32_t)buf[idx+3]);
            idx += 4;

            out.sync_period =
                ((uint32_t)buf[idx]   << 24) |
                ((uint32_t)buf[idx+1] << 16) |
                ((uint32_t)buf[idx+2] << 8 ) |
                ((uint32_t)buf[idx+3]);
            idx += 4;

            out.time_slot = buf[idx++];
            break;
        }

        case MODE_CONFIRM: {
            if (payload_len < 1 + 1){
                Serial.println(F("RX LIFEGUARD CONFIRMATION length error"));
                out.valid = false;
                break;
            }

            out.station_id = buf[idx++];
            out.wearable_id = buf[idx++];
            out.command = buf[idx++];
            break;
        }

        default: {
            Serial.println(F("RX invalid mode"));
            out.valid = false;
            break;
        }
    }

    return out.valid;
}

bool comm_link::wait_for_ack_pid(uint8_t expected_pid,
                                      uint16_t timeout_ms) {
    uint32_t t0 = ::millis();
    DecodedPacket pkt;

    while (::millis() - t0 < timeout_ms) {
        if (receive_packet(pkt) && pkt.valid) {

            // Correct ACK matching
            if (pkt.mode == MODE_ACK &&
                pkt.dest == node_id_ &&
                pkt.ack_pid == expected_pid) {

                Serial.print(F("Received: got data ACK pid="));
                Serial.println(expected_pid);
                return true;
            }
        }
    }
    return false;
}

