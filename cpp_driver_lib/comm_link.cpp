// comm_link.cpp
#include "comm_link.h"

// static
comm_link* comm_link::active_link_ = nullptr;

comm_link::comm_link(uint8_t node_id,
                     SX1262* radio_module,
                     uint8_t version,
                     uint16_t crc_seed)
    : radio_(*radio_module),
      node_id_(node_id),
      pid_(0),
      version_(version & 0x0F),
      crc_seed_(crc_seed),
      has_packet_(false)
{
    active_link_ = this;

    // --- LoRa configuration (tune as desired) ---
    // 915 MHz, BW 125 kHz, SF 10, CR 4/7, sync word, 17 dBm, 8-symbol preamble
    // int16_t state = radio_.begin(915.0, 125.0, 10, 7, 0x12, 17, 8);
    // if (state != RADIOLIB_ERR_NONE) {
    //     Serial.print(F("Radio init failed, code = "));
    //     Serial.println(state);
    // }

    // // Extra tuning (optional)
    // radio_.setCRC(true);          // hardware CRC
    // radio_.setDio1Action(on_packet_static);
    // radio_.startReceive();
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

// CRC-16/CCITT-FALSE (poly 0x1021, seed = crc_seed_)
uint16_t comm_link::compute_crc(const uint8_t* data, uint8_t len) const {
    uint16_t crc = crc_seed_;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t b = 0; b < 8; b++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

// Build header + payload (+ CRC)
void comm_link::create_packet(uint8_t dest,
                              uint8_t mode,
                              const uint8_t* payload,
                              uint8_t plen,
                              uint8_t* out_buf,
                              uint8_t& out_len,
                              bool add_crc) {

    uint8_t idx = 0;

    // Byte 0: [version(4) | pid(4)]
    out_buf[idx++] = (uint8_t)((version_ & 0x0F) << 4) | (uint8_t)(pid_ & 0x0F);

    // Byte 1: destination
    out_buf[idx++] = dest;

    // Byte 2: mode
    out_buf[idx++] = mode;

    // Payload (may be empty)
    if (plen > 0 && payload != nullptr) {
        memcpy(&out_buf[idx], payload, plen);
        idx += plen;
    }

    // Software CRC at end (optional)
    if (add_crc) {
        uint16_t crc = compute_crc(out_buf, idx);
        out_buf[idx++] = (crc >> 8) & 0xFF;
        out_buf[idx++] = (crc     ) & 0xFF;
    }

    out_len = idx;
}

// Low-level TX
bool comm_link::send_packet(const uint8_t* buf, uint8_t len) {
    Serial.print(F("TX ["));
    Serial.print(len);
    Serial.print(F("]: "));

    for (uint8_t i = 0; i < len; i++) {
        Serial.print(F("0x"));
        if (buf[i] < 16) Serial.print('0');
        Serial.print(buf[i], HEX);
        Serial.print(' ');
    }
    Serial.println();

    int16_t state = radio_.transmit((uint8_t*)buf, len);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print(F("TX failed, err="));
        Serial.println(state);
        radio_.startReceive();
        return false;
    }

    // bump pid (0–15)
    pid_ = (pid_ + 1) & 0x0F;

    has_packet_ = false;
    radio_.startReceive();
    return true;
}

bool comm_link::send_packet_to(uint8_t dest,
                               uint8_t mode,
                               const uint8_t* payload,
                               uint8_t plen,
                               bool add_crc) {
    uint8_t buf[64];
    uint8_t len = 0;
    create_packet(dest, mode, payload, plen, buf, len, add_crc);
    return send_packet(buf, len);
}

// High-level RX + decode
bool comm_link::receive_packet(DecodedPacket& out) {
    if (!has_packet_) {
        return false;   // nothing new
    }

    has_packet_ = false;

    uint8_t buf[64];
    size_t  len = radio_.getPacketLength();
    if (len > sizeof(buf)) {
        len = sizeof(buf);
    }

    int16_t state = radio_.readData(buf, len);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print(F("RX readData error="));
        Serial.println(state);
        radio_.startReceive();
        out.valid = false;
        return true;    // we did "handle" something
    }

    out.rssi = radio_.getRSSI();
    out.snr  = radio_.getSNR();
    out.valid = false;
    out.crc_ok = false;

    if (len < 4) {   // header + at least wearable_id
        Serial.println(F("RX too short"));
        radio_.startReceive();
        return true;
    }

    uint8_t idx = 0;
    uint8_t header0 = buf[idx++];

    out.version   = header0 >> 4;
    out.packet_id = header0 & 0x0F;
    out.dest      = buf[idx++];
    out.mode      = buf[idx++];

    // Expect CRC on last 2 bytes
    if (len < idx + 1 + 2) {
        Serial.println(F("RX length too short for CRC"));
        radio_.startReceive();
        return true;
    }

    uint8_t data_len = len - 2; // everything except CRC
    uint16_t rx_crc  = ((uint16_t)buf[len - 2] << 8) | (uint16_t)buf[len - 1];
    uint16_t calc_crc= compute_crc(buf, data_len);

    out.crc_ok = (rx_crc == calc_crc);
    if (!out.crc_ok) {
        Serial.println(F("RX CRC mismatch"));
        radio_.startReceive();
        return true;    // drop
    }

    // first payload byte is always wearable_id
    out.wearable_id = buf[idx++];

    // basic dest/version filter (broadcast dest=0xFF bypasses addr match)
    if (out.dest != node_id_ && out.dest != 0xFF) {
        radio_.startReceive();
        return true;  // ignore silently
    }

    // decode by mode
    switch (out.mode) {
        case MODE_DATA: {
            if (data_len < idx + 4 + 3 + 3 + 2) {
                Serial.println(F("RX DATA length error"));
                break;
            }

            out.timestamp =
                ((uint32_t)buf[idx++] << 24) |
                ((uint32_t)buf[idx++] << 16) |
                ((uint32_t)buf[idx++] << 8 ) |
                ((uint32_t)buf[idx++]      );

            uint32_t lat_pack =
                ((uint32_t)buf[idx++] << 16) |
                ((uint32_t)buf[idx++] << 8 ) |
                ((uint32_t)buf[idx++]      );
            out.lat_dir = lat_pack & 0x01;
            out.lat_mag = lat_pack >> 1;

            uint32_t lon_pack =
                ((uint32_t)buf[idx++] << 16) |
                ((uint32_t)buf[idx++] << 8 ) |
                ((uint32_t)buf[idx++]      );
            out.lon_dir = lon_pack & 0x01;
            out.lon_mag = lon_pack >> 1;

            out.altitude =
                ((uint16_t)buf[idx++] << 8) |
                ((uint16_t)buf[idx++]     );

            out.valid = true;
            break;
        }

        case MODE_REQUEST: {
            // For now, just wearable_id in payload
            out.valid = true;
            break;
        }

        case MODE_SYNC: {
            if (data_len < idx + 1 + 12) {
                Serial.println(F("RX SYNC length error"));
                break;
            }

            // wearable_id may be 0xFF (broadcast to all)
            // already read as out.wearable_id

            out.sync_start_time =
                ((uint32_t)buf[idx++] << 24) |
                ((uint32_t)buf[idx++] << 16) |
                ((uint32_t)buf[idx++] << 8 ) |
                ((uint32_t)buf[idx++]      );
            out.sync_increment =
                ((uint32_t)buf[idx++] << 24) |
                ((uint32_t)buf[idx++] << 16) |
                ((uint32_t)buf[idx++] << 8 ) |
                ((uint32_t)buf[idx++]      );
            out.sync_period =
                ((uint32_t)buf[idx++] << 24) |
                ((uint32_t)buf[idx++] << 16) |
                ((uint32_t)buf[idx++] << 8 ) |
                ((uint32_t)buf[idx++]      );

            out.valid = true;
            break;
        }

        case MODE_ACK: {
            if (data_len < idx + 2) {
                Serial.println(F("RX ACK length error"));
                break;
            }
            out.ack_pid  = buf[idx++];
            out.ack_slot = buf[idx++];
            out.valid    = true;
            break;
        }

        default:
            Serial.println(F("RX invalid mode"));
            break;
    }

    radio_.startReceive();
    return true;
}
