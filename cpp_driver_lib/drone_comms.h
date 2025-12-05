// drone_comms.h
#ifndef DRONE_COMMS_H
#define DRONE_COMMS_H

#include "comm_link.h"
#include <vector>

struct WearableState {
    uint8_t  id;
    uint8_t  slot_index;
    uint32_t last_rx_time_ms;
    uint32_t last_timestamp_s;
    uint32_t last_lat_mag;
    uint8_t  last_lat_dir;
    uint32_t last_lon_mag;
    uint8_t  last_lon_dir;
    uint16_t last_altitude;
    bool alerted;  // track active alerts
};

class drone_comms : public comm_link {
public:
    drone_comms(uint8_t drone_id,
                SX1262* radio_module);

    void process_incoming();
    void check_timeouts(uint32_t timeout_ms);

    uint32_t get_period();
    bool send_sync_to_all();

    const std::vector<WearableState>& devices() const { return devices_; }

    // plug your flight-control layer here:
    void on_wearable_timeout(const WearableState& st);

private:
    std::vector<WearableState> devices_;

    uint32_t period_ms_;    // full cycle
    uint32_t increment_ms_; // slot spacing
    uint32_t sync_start_ms_;
    uint8_t  max_devices_;
    uint8_t drone_id_;

    WearableState* find_device(uint8_t id);
    bool           add_device(uint8_t id);

    void update_increment();
    bool send_ack(uint8_t wearable_id, uint8_t from_pid);
    bool wait_for_command(uint16_t timeout_ms);

    void handle_conn_request(const DecodedPacket& pkt);
    void handle_data(const DecodedPacket& pkt);
    void print_details(const DecodedPacket& pkt);

    void send_to_lifeguard(const WearableState& st);
    void deploy(uint8_t wearable_id);
    void receive_command(const DecodedPacket& pkt);

};

#endif // DRONE_COMMS_H
