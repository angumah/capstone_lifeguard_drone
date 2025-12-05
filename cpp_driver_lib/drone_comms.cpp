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

bool drone_comms::send_ack(uint8_t node_id_, uint8_t from_pid) {
    uint8_t payload[1 + 1];
    uint8_t idx = 0;

    // [0] drone_id (sender ID)
    payload[idx++] = this->drone_id_;
    // [1] ack_pid
    payload[idx++] = from_pid;

    Serial.println(F("Sending ACK..."));
    return send_packet_to(node_id_, MODE_ACK, payload, idx);
}

bool drone_comms::send_sync_to_all() {
    if (devices_.empty()) {
        return true;
    }

    update_increment();

    const uint32_t offset_ms = 500;
    const uint32_t inc = increment_ms_;
    const uint32_t per = period_ms_;

    sync_start_ms_ = ::millis() + offset_ms;

    Serial.print(F("Drone: sending SYNC to "));
    Serial.print(devices_.size());
    Serial.print(F(" wearables, offset="));
    Serial.print(offset_ms);
    Serial.print(F(" inc="));
    Serial.print(inc);
    Serial.print(F(" per="));
    Serial.println(per);

    // Send UNICAST SYNC to each wearable with their specific slot
    for (WearableState &dev : devices_) {
        uint8_t payload[1 + 4 + 4 + 4 + 1];
        uint8_t idx = 0;

        // Drone ID
        payload[idx++] = drone_id_;

        // Offset (when to start counting from)
        payload[idx++] = (offset_ms >> 24) & 0xFF;
        payload[idx++] = (offset_ms >> 16) & 0xFF;
        payload[idx++] = (offset_ms >> 8) & 0xFF;
        payload[idx++] = (offset_ms) & 0xFF;

        // Increment
        payload[idx++] = (inc >> 24) & 0xFF;
        payload[idx++] = (inc >> 16) & 0xFF;
        payload[idx++] = (inc >> 8 ) & 0xFF;
        payload[idx++] = (inc) & 0xFF;

        // Period
        payload[idx++] = (per >> 24) & 0xFF;
        payload[idx++] = (per >> 16) & 0xFF;
        payload[idx++] = (per >> 8) & 0xFF;
        payload[idx++] = (per) & 0xFF;

        // THIS wearable's slot assignment
        payload[idx++] = dev.slot_index;

        Serial.print(F("  -> Wearable "));
        Serial.print(dev.id);
        Serial.print(F(" assigned slot "));
        Serial.println(dev.slot_index);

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
    send_ack(wid, pkt.packet_id);

    // Whenever topology changes push sync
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
    send_ack(wid, pkt.packet_id);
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
    uint16_t current = 30; //(A)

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
    payload[idx++] = st.id;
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

    uint32_t alert_start = ::millis();
    const uint32_t ALERT_TIMEOUT = 15000;
    uint8_t retries = 0;
    const uint8_t MAX_RETRIES = 5;
    
    while (retries < MAX_RETRIES && (::millis() - alert_start < ALERT_TIMEOUT)) {
        if (wait_for_ack_pid(get_last_pid(), 187)) {
            Serial.println(F("ACK received"));
            wait_for_command(15000);
            return;
        }
        
        retries++;
        Serial.print(F("Alert ACK timeout, retry "));
        Serial.println(retries);
        
        if (!send_packet_to(lifeguard_id, MODE_ALERT, payload, idx)) {
            Serial.println(F("Failed to resend alert"));
        }
    }
    
    Serial.println(F("Lifeguard alert failed - deploying drone"));
    deploy(st.id);
}

bool drone_comms::wait_for_command(uint16_t timeout_ms) {
    uint32_t t0 = ::millis();
    DecodedPacket pkt;

    while (::millis() - t0 < timeout_ms) {
        if (receive_packet(pkt) && pkt.valid) {
            if (pkt.mode == MODE_CONFIRM &&
                pkt.dest == drone_id_) {

                Serial.print(F("Received: got command"));
                receive_command(pkt);
                return true;
            }
        }
    }
    return false;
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