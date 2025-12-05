// comm_link.h
#ifndef COMM_LINK_H
#define COMM_LINK_H

#include <Arduino.h>
#include <RadioLib.h>
#include <stdint.h>

struct DecodedPacket {
    int16_t rssi;
    float   snr;

    uint8_t version;      // 4-bit
    uint8_t packet_id;    // 4-bit
    uint8_t dest;
    uint8_t mode;         // 0=data,1=req,2=sync,3=ack

    uint8_t device_id;  // source ID (wearable)

    // DATA packet fields
    uint32_t timestamp;
    uint32_t lat_mag;
    uint8_t  lat_dir;
    uint32_t lon_mag;
    uint8_t  lon_dir;
    uint16_t altitude;

    // SYNC packet fields
    uint32_t sync_start_time;
    uint32_t sync_increment;
    uint32_t sync_period;
    uint8_t time_slot;

    // ACK packet fields
    uint8_t  ack_pid;

    // CONFIRM packet fields
    uint8_t station_id;
    uint8_t wearable_id;
    uint8_t command;

    bool     valid;
};

class comm_link {
public:
    enum PacketMode : uint8_t {
        MODE_DATA    = 0,
        MODE_REQUEST = 1,
        MODE_SYNC    = 2,
        MODE_ACK     = 3,
        MODE_ALERT   = 4,
        MODE_CONFIRM = 5
    };

    comm_link(uint8_t node_id,
              SX1262* radio_module,
              uint8_t version = 1);

    bool startUp();

    bool send_packet_to(uint8_t dest,
                        uint8_t mode,
                        const uint8_t* payload,
                        uint8_t plen);

    bool receive_packet(DecodedPacket& out);

    bool wait_for_ack_pid(uint8_t expected_pid, uint16_t timeout_ms);
    uint8_t  get_node_id()   const { return node_id_; }
    uint8_t  get_version()   const { return version_; }
    uint8_t  get_last_pid()  const { return pid_ - 1; }
protected:
    SX1262&  radio_;
    uint8_t  node_id_;
    uint8_t  pid_;         // 4-bit rolling packet id
    uint8_t  version_;     // 4-bit

    volatile bool has_packet_;

    void create_packet(uint8_t dest,
                       uint8_t mode,
                       const uint8_t* payload,
                       uint8_t plen,
                       uint8_t* out_buf,
                       uint8_t& out_len);

    static void on_packet_static();
    void        on_packet_isr();

    static comm_link* active_link_;
};

#endif // COMM_LINK_H
