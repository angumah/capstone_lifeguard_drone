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

    uint8_t wearable_id;  // source ID (wearable)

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

    // ACK packet fields
    uint8_t  ack_pid;
    uint8_t  ack_slot;

    bool     valid;
    bool     crc_ok;
};

class comm_link {
public:
    enum PacketMode : uint8_t {
        MODE_DATA    = 0,
        MODE_REQUEST = 1,
        MODE_SYNC    = 2,
        MODE_ACK     = 3
    };

    comm_link(uint8_t node_id,
              SX1262* radio_module,
              uint8_t version = 1,
              uint16_t crc_seed = 0xFFFF);

    bool send_packet_to(uint8_t dest,
                        uint8_t mode,
                        const uint8_t* payload,
                        uint8_t plen,
                        bool add_crc = true);

    bool receive_packet(DecodedPacket& out);

    uint8_t  get_node_id()   const { return node_id_; }
    uint8_t  get_version()   const { return version_; }
    uint8_t  get_last_pid()  const { return pid_; }
    uint16_t get_crc_seed()  const { return crc_seed_; }

protected:
    SX1262&  radio_;
    uint8_t  node_id_;
    uint8_t  pid_;         // 4-bit rolling packet id
    uint8_t  version_;     // 4-bit
    uint16_t crc_seed_;    // can be keyed for “auth”

    volatile bool has_packet_;

    void create_packet(uint8_t dest,
                       uint8_t mode,
                       const uint8_t* payload,
                       uint8_t plen,
                       uint8_t* out_buf,
                       uint8_t& out_len,
                       bool add_crc);

    bool send_packet(const uint8_t* buf, uint8_t len);

    uint16_t compute_crc(const uint8_t* data, uint8_t len) const;

    static void on_packet_static();
    void        on_packet_isr();

    static comm_link* active_link_;
};

#endif // COMM_LINK_H
