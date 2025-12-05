

## Data Packet (Wearable -> Drone)
    Header:
    Version      4 bits
    Packet ID    4 bits
    Destination  8 bits
    Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 100=alert, 101=action_request)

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
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 100=alert, 101=action_request)

Payload:
wearable_id  8 bits
timestamp    32 bits

## ACK Packet
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits

Payload:
device_id    8 bits
ack_pid      8 bits

## SYNC Packet
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits (unicast to specific wearable)
Mode         8 bits

Payload:
drone_id         8 bits
sync_start_time  32 bits (offset from now)
sync_increment   32 bits
sync_period      32 bits
time_slot        8 bits (assigned slot for THIS wearable)


## Lifeguard Alert
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 100=alert, 101=action_request)

Payload:
drone_id     8 bits
drone_lattitude 23 bits
drone_lat_dir 1 bits
drone_longitude 23 bit
drone lon_dir 1 bit
drone_altitude 16 bits
drone_current_draw 16 bits

wearable_id  8 bits
wearable_lattitude 23 bits
wearable_lat_dir 1 bit 
wearable_longitude 23 bits
wearable_lat_dir 1 bits
wearable_altitude 16 bits

timestamp 32 bits

## Lifeguard Confirmation
Header:
Version      4 bits
Packet ID    4 bits
Destination  8 bits
Mode         8 bits   (00=data, 01=req, 10=sync, 11=ack, 100=alert, 101=action_request)

Payload:
station_id     8 bits
command        8 bits (00000000=cancel, 00000001=confirm)
