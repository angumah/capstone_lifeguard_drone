
## Data Packet (Wearable -> Drone)
    Header:
    Version      4 bits
    Packet ID    4 bits
    Destination  8 bits
    Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack)

    Payload:
    wearable_id  8 bits
    timestamp    32 bits
    lat_mag      23 bits
    lat_dir      1 bit
    lon_mag      23 bits
    lon_dir      1 bit
    Altitude     16 bits


    Total = 128 bits = 16 bytes


## Request Connection
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack)

Payload:
wearable_id  8 bits
timestamp    32 bits

## ACK PacketHeader:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack)

Payload:
device_id    8 bits
uint8_t  ack_pid;
uint8_t  ack_slot;
timestamp    32 bits



## SYNC Packet
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack)

Payload:
drone_id     8 bits
uint32_t sync_start_time;
uint32_t sync_increment;
uint32_t sync_period;
timestamp    32 bits

## Lifeguard Alert
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 101=alert)

Payload:
drone_id     8 bits
drone_lattitude
drone_longitude
drone_current

wearable_id  8 bits
wearable_lattitude
wearable_longitude
wearable_altitude

## Lifeguard Alert
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 101=alert)

Payload:
drone_id     8 bits
drone_lattitude
drone_longitude
drone_current

wearable_id  8 bits
wearable_lattitude
wearable_longitude
wearable_altitude

## Lifeguard Confirmation
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 101=alert 011=action_request)

Payload:
station_id     8 bits
command        8 bits (00000000=cancel, 00000001=confirm)