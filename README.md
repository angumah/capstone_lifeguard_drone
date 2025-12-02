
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
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack)

Payload:
wearable_id  8 bits
timestamp    32 bits

