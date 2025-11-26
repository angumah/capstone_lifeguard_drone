// wearable_comms.h
#ifndef WEARABLE_COMMS_H
#define WEARABLE_COMMS_H

#include "comm_link.h"
#include "gps_driver.h"

class wearable_comms : public comm_link {
public:

    wearable_comms(uint8_t wearable_id,
                   SX1262* radio_module,
                   uint16_t crc_seed = 0xABCD);


    // connection / sync
    bool establish_connection(uint32_t timeout_ms = 3000);
    void process_incoming();  // handle SYNC / ACK

    // schedule info
    uint32_t get_start_time() const { return start_time_ms_; }
    uint32_t get_increment()  const { return increment_ms_; }
    uint32_t get_period()     const { return period_ms_; }
    uint8_t  get_drone_id()   const { return drone_id_; }
    uint8_t  get_slot_index() const { return slot_index_; }

    // time-based
    bool time_to_transmit() const;

    // GPS data send (one-shot)
    bool send_gps_data(const GPSFix& fix);

    // Reliable send (with retransmissions & ACK checking)
    bool send_gps_data_reliable(const GPSFix& fix,
                                uint8_t max_retries = 3,
                                uint16_t ack_timeout_ms = 400);

private:
    uint8_t  wearable_id_;

    // schedule
    uint32_t start_time_ms_;
    uint32_t increment_ms_;
    uint32_t period_ms_;
    uint8_t  drone_id_;
    uint8_t  slot_index_;  // assigned by drone in ACK

    // internal helpers
    bool send_connection_request();
    bool wait_for_ack(uint32_t timeout_ms);
    void apply_sync(const DecodedPacket& pkt);

    bool wait_for_ack_pid(uint8_t expected_pid,
                          uint16_t timeout_ms);
};

#endif // WEARABLE_COMMS_H
