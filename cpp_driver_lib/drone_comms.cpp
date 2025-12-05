// drone_comms.cpp
#include "drone_comms.h"
#include "gps_driver.h"

using std::vector;

drone_comms::drone_comms(uint8_t drone_id,
                         SX1262* radio_module)
    : comm_link(drone_id, radio_module, 1),
      period_ms_(5000),           // full TDMA cycle length
      increment_ms_(5000),        // will be updated when devices join
      drone_id_(drone_id),
      sync_start_ms_(0),
      max_devices_(8)
{}

WearableState* drone_comms::find_device(uint8_t id) {
    for (auto& d : devices_) {
        if (d.id == id) return &d;
    }
    return nullptr;
}

uint32_t drone_comms::get_period() {
    return period_ms_;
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
    st.slot_index = devices_.size();  // assign next slot index
    st.last_rx_time_ms = millis();
    devices_.push_back(st);

    // Recompute increment based on #devices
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

bool drone_comms::send_ack(uint8_t node_id_,
                           uint8_t from_pid,
                           uint8_t slot_index) {
    uint8_t payload[1 + 1 + 1 + 4];
    uint8_t idx = 0;

    // [0] drone_id (sender ID)
    payload[idx++] = this->drone_id_;
    // [1] ack_pid
    payload[idx++] = from_pid;
    // [2] slot_index assigned to this wearable
    payload[idx++] = slot_index;

    // [3..6] timestamp (optional, can be millis() for now)
    uint32_t ts = millis();
    payload[idx++] = (ts >> 24) & 0xFF;
    payload[idx++] = (ts >> 16) & 0xFF;
    payload[idx++] = (ts >> 8 ) & 0xFF;
    payload[idx++] = (ts      ) & 0xFF;

    Serial.println(F("Sending ACK..."));
    return send_packet_to(node_id_, MODE_ACK, payload, idx);
}

bool drone_comms::send_sync_to_all() {
    if (devices_.empty()) {
        // nothing to sync
        return true;
    }

    // Make sure increment_ms_ matches current #devices
    update_increment();

    // We now define sync_start_time in the packet as an OFFSET,
    // i.e., "start slot 0 this many ms after you receive this SYNC".
    const uint32_t offset_ms = 500;   // 0.5s after SYNC reception
    const uint32_t inc       = increment_ms_;
    const uint32_t per       = period_ms_;

    // For our own bookkeeping we can track when WE think the cycle starts
    sync_start_ms_ = millis() + offset_ms;

    // Payload layout:
    // [0]    drone_id
    // [1..4] offset_ms      (was sync_start_time earlier)
    // [5..8] increment_ms
    // [9..12] period_ms
    // [13..16] ts (optional debug/version)
    uint8_t payload[1 + 4 + 4 + 4 + 4];
    uint8_t idx = 0;

    payload[idx++] = drone_id_;

    // offset_ms
    payload[idx++] = (offset_ms >> 24) & 0xFF;
    payload[idx++] = (offset_ms >> 16) & 0xFF;
    payload[idx++] = (offset_ms >> 8 ) & 0xFF;
    payload[idx++] = (offset_ms      ) & 0xFF;

    // increment_ms
    payload[idx++] = (inc >> 24) & 0xFF;
    payload[idx++] = (inc >> 16) & 0xFF;
    payload[idx++] = (inc >> 8 ) & 0xFF;
    payload[idx++] = (inc      ) & 0xFF;

    // period_ms
    payload[idx++] = (per >> 24) & 0xFF;
    payload[idx++] = (per >> 16) & 0xFF;
    payload[idx++] = (per >> 8 ) & 0xFF;
    payload[idx++] = (per      ) & 0xFF;

    // optional timestamp (could be used as schedule_version later)
    uint32_t ts = millis();
    payload[idx++] = (ts >> 24) & 0xFF;
    payload[idx++] = (ts >> 16) & 0xFF;
    payload[idx++] = (ts >> 8 ) & 0xFF;
    payload[idx++] = (ts      ) & 0xFF;

    Serial.print(F("Drone: sending SYNC offset="));
    Serial.print(offset_ms);
    Serial.print(F(" inc="));
    Serial.print(inc);
    Serial.print(F(" per="));
    Serial.println(per);

    // Send a unicast SYNC to each known wearable
    for (WearableState &dev : devices_) {
        send_packet_to(dev.id, MODE_SYNC, payload, idx);
    }
    return true;
}

void drone_comms::handle_conn_request(const DecodedPacket& pkt) {
    uint8_t wid = pkt.device_id;
    if (!add_device(wid)) {
        Serial.println(F("Cannot add device!"));
        return;
    }

    WearableState* d = find_device(wid);
    if (!d) return;

    // ACK back to wearable with its slot index
    send_ack(wid, pkt.packet_id, d->slot_index);

    // Whenever topology changes, you can optionally push a fresh SYNC
    send_sync_to_all();
}

void drone_comms::handle_data(const DecodedPacket& pkt) {
    uint8_t wid = pkt.device_id;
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
    print_details(pkt);

    // ACK the data, reusing its assigned slot
    send_ack(wid, pkt.packet_id, d->slot_index);
}

void drone_comms::process_incoming() {
    DecodedPacket pkt;
    while (receive_packet(pkt)) {
        if (!pkt.valid) continue;

        Serial.println(F("Packet Received...."));
        switch (pkt.mode) {
            case MODE_REQUEST:
                handle_conn_request(pkt);
                break;
            case MODE_DATA:
                handle_data(pkt);
                break;
            case MODE_SYNC:
                // future: multi-drone? currently not used on drone
                break;
            case MODE_ACK:
                // drone usually sends ACKs, not receives them
                break;
            case MODE_CONFIRM:
                receive_command(pkt);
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

void drone_comms::on_wearable_timeout(const WearableState& st) {
    Serial.print(F("Drone: wearable "));
    Serial.print(st.id);
    Serial.println(F(" timed out – DEPLOY to last known location: "));
    Serial.print(F("Latitude: "));
    float lattitude = getLonLat(st.last_lat_mag, st.last_lat_dir);
    float longitude = getLonLat(st.last_lon_mag, st.last_lon_dir);
    float altitude = st.last_altitude;
    Serial.print(lattitude);
    Serial.print(F(" "));
    Serial.print(F("Longitude: "));
    Serial.print(longitude);
    Serial.print(F(" "));
    Serial.print(F("Altitude: "));
    Serial.println(altitude);

    send_to_lifeguard(st);


}

void drone_comms::send_to_lifeguard(const WearableState& st) {

    // Payload formation
    uint8_t payload[1 + 3 + 3 + 2 + 2 + 1 + 3 + 3 + 2 + 4];
    uint8_t idx = 0;

    uint32_t now = ::millis();

    // Dummy drone data for now
    uint32_t lat_mag = 40;
    uint8_t lat_dir = 0;
    uint32_t lon_mag = 170;
    uint8_t lon_dir = 1;
    uint16_t altitude_m = 20;
    uint16_t current = 40; //(A)

    payload[idx++] = drone_id_;

    //Drone
    uint32_t lat_pack = (lat_mag << 1) | (lat_dir & 0x01);
    payload[idx++] = (lat_pack >> 16) & 0xFF;
    payload[idx++] = (lat_pack >> 8 ) & 0xFF;
    payload[idx++] = (lat_pack) & 0xFF;

    uint32_t lon_pack = (lon_mag << 1) | (lon_dir & 0x01);
    payload[idx++] = (lon_pack >> 16) & 0xFF;
    payload[idx++] = (lon_pack >> 8 ) & 0xFF;
    payload[idx++] = (lon_pack) & 0xFF;

    payload[idx++] = (altitude_m >> 8) & 0xFF;
    payload[idx++] = (altitude_m) & 0xFF;

    payload[idx++] = (current >> 8) & 0xFF;
    payload[idx++] = (current) & 0xFF;

    // Wearable
    uint32_t w_lat_pack = (st.last_lat_mag << 1) | (st.last_lat_dir & 0x01);
    payload[idx++] = (w_lat_pack >> 16) & 0xFF;
    payload[idx++] = (w_lat_pack >> 8 ) & 0xFF;
    payload[idx++] = (w_lat_pack) & 0xFF;

    uint32_t w_lon_pack = (st.last_lon_mag << 1) | (st.last_lon_dir & 0x01);
    payload[idx++] = (w_lon_pack >> 16) & 0xFF;
    payload[idx++] = (w_lon_pack >> 8 ) & 0xFF;
    payload[idx++] = (w_lon_pack) & 0xFF;

    payload[idx++] = (st.last_altitude >> 8) & 0xFF;
    payload[idx++] = (st.last_altitude) & 0xFF;

    // Timestamp
    payload[idx++] = (now >> 24) & 0xFF;
    payload[idx++] = (now >> 16) & 0xFF;
    payload[idx++] = (now >> 8 ) & 0xFF;
    payload[idx++] = (now) & 0xFF;


    // Send packet
    uint8_t lifeguard_id = 0x01;  // Use broadcast or define LIFEGUARD_ID constant

    Serial.print(F("Sending alert to lifeguard for wearable "));
    Serial.println(st.id);
    
    if (!send_packet_to(lifeguard_id, MODE_ALERT, payload, idx)) {
        Serial.println(F("Failed to send initial alert"));
        return;
    }

    // Wait for ACK

    uint8_t retries = 0;
    const uint8_t MAX_RETRIES = 5;
    
    while (retries < MAX_RETRIES) {
        if (wait_for_ack_pid(get_last_pid(), 187)) {
            Serial.println(F("Lifeguard acknowledged alert"));
            return;  // Success!
        }
        retries++;
        Serial.print(F("Alert ACK timeout, retry "));
        Serial.println(retries);
        
        // Resend
        if (!send_packet_to(lifeguard_id, MODE_ALERT, payload, idx)) {
            Serial.println(F("Failed to resend alert"));
        }
    }
    
    Serial.println(F("Lifeguard alert failed after max retries"));
    Serial.println(F("Deploying drone now...."));
    
    deploy(st.id);
}

void drone_comms::deploy(uint8_t wearable_id){
    // end for demo purposes
    exit(0);
}

void drone_comms::receive_command(const DecodedPacket& pkt) {
    // Header

    if(pkt.dest != drone_id_ && pkt.dest != 0xFF && pkt.version != version_) {
        return;
    }

    // Payload

    uint8_t station = pkt.station_id;
    uint8_t command = pkt.command;

    switch (command) {
        case 0x00: {
            Serial.println("Drone deployment cancelled");
            // End for demo purposes
            exit(0);
        }

        case 0x01: {
            Serial.println("Drone deployed");
            // End for demo purposes
            deploy(pkt.wearable_id);
            break;
        }

        default: {
            Serial.println("Unknown command");
            break;
        }
    }
}

void drone_comms::print_details(const DecodedPacket& pkt) {

    Serial.println("Packet Details: ");
    
    int wid = pkt.device_id;
    float lattitude = getLonLat(pkt.lat_mag, pkt.lat_dir);
    float longitude = getLonLat(pkt.lon_mag, pkt.lon_dir);
    float altitude = pkt.altitude;

    Serial.print("Device: ");
    Serial.println(wid);
    Serial.print("Timestamp: ");
    Serial.println(pkt.timestamp);

    Serial.print("Lattitude: ");
    Serial.println(lattitude);

    Serial.print(F("Longitude: "));
    Serial.println(longitude);

    Serial.print(F("Altitude: "));
    Serial.println(altitude);
}