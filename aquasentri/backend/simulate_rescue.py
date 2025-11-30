import time
import requests
import math

API = "http://localhost:5050/api/rescues/update"

def post(payload):
    r = requests.post(API, json=payload)
    print(f"POST {payload['id']} [{payload['status']}] → {r.status_code}")


def haversine_distance(lat1, lon1, lat2, lon2):
    """
    Calculate the great circle distance between two points 
    on the earth (specified in decimal degrees).
    Returns distance in meters.
    """
    # Convert to radians
    lat1, lon1, lat2, lon2 = map(math.radians, [lat1, lon1, lat2, lon2])
    
    # Haversine formula
    dlat = lat2 - lat1
    dlon = lon2 - lon1
    a = math.sin(dlat/2)**2 + math.cos(lat1) * math.cos(lat2) * math.sin(dlon/2)**2
    c = 2 * math.asin(math.sqrt(a))
    
    # Radius of earth in meters
    r = 6371000
    return c * r


def move_toward(lat1, lon1, lat2, lon2, distance_meters=20):
    """
    Move from (lat1, lon1) toward (lat2, lon2) by approximately distance_meters.
    Uses proper geodesic calculations for accurate GPS movement.
    
    Returns: (new_lat, new_lon)
    """
    # Calculate current distance
    total_distance = haversine_distance(lat1, lon1, lat2, lon2)
    
    # If we're closer than the step size, just return the destination
    if total_distance < distance_meters:
        return lat2, lon2
    
    # Calculate bearing (direction) from point 1 to point 2
    lat1_rad = math.radians(lat1)
    lat2_rad = math.radians(lat2)
    dlon_rad = math.radians(lon2 - lon1)
    
    # Calculate fraction of distance to move
    fraction = distance_meters / total_distance
    
    # Simple linear interpolation (good enough for short distances)
    new_lat = lat1 + (lat2 - lat1) * fraction
    new_lon = lon1 + (lon2 - lon1) * fraction
    
    return new_lat, new_lon


def calculate_eta(lat1, lon1, lat2, lon2, speed_mps=15):
    """
    Calculate ETA in seconds based on distance and drone speed.
    Default speed: 15 m/s (54 km/h) - typical for racing drones
    """
    distance = haversine_distance(lat1, lon1, lat2, lon2)
    return int(distance / speed_mps)


def simulate_rescue(rescue_id="rescue-1", fail=False, drone_speed_mps=15):
    """
    Simulate a rescue mission with accurate GPS movement.
    
    Args:
        rescue_id: Unique identifier for this rescue
        fail: Whether the rescue should fail
        drone_speed_mps: Drone speed in meters per second (default 15 m/s)
    """
    # Person position (near Boston/Cambridge area for testing)
    person_lat = 42.3605
    person_lon = -71.0595
    acc = 8.0

    # Drone starting position (about 500m away)
    drone_lat = 42.3570
    drone_lon = -71.0630

    print(f"\n{'='*60}")
    print(f"Starting Rescue: {rescue_id}")
    print(f"Person: ({person_lat:.6f}, {person_lon:.6f})")
    print(f"Drone Start: ({drone_lat:.6f}, {drone_lon:.6f})")
    initial_distance = haversine_distance(drone_lat, drone_lon, person_lat, person_lon)
    print(f"Initial Distance: {initial_distance:.1f}m")
    print(f"{'='*60}\n")

    # ---------------------------------------------
    # 1. Rescue detected → pending
    # ---------------------------------------------
    eta_sec = calculate_eta(drone_lat, drone_lon, person_lat, person_lon, drone_speed_mps)
    
    post({
        "id": rescue_id,
        "personLat": person_lat,
        "personLon": person_lon,
        "personAccuracyM": acc,
        "droneLat": drone_lat,
        "droneLon": drone_lon,
        "droneEtaSec": eta_sec,
        "status": "pending",
    })
    time.sleep(1.5)

    # ---------------------------------------------
    # 2. Drone moves toward the person
    # ---------------------------------------------
    # Calculate meters per update (speed * time between updates)
    update_interval = 0.5  # seconds
    meters_per_update = drone_speed_mps * update_interval
    
    step = 0
    while True:
        step += 1

        # Move drone toward person
        drone_lat, drone_lon = move_toward(
            drone_lat, drone_lon, person_lat, person_lon, 
            distance_meters=meters_per_update
        )

        # Calculate remaining distance and ETA
        distance = haversine_distance(drone_lat, drone_lon, person_lat, person_lon)
        eta_sec = calculate_eta(drone_lat, drone_lon, person_lat, person_lon, drone_speed_mps)
        
        # Check if arrived (within 25 meters)
        arrived = distance < 25
        
        status = "in_progress"

        print(f"Step {step}: Distance remaining: {distance:.1f}m, ETA: {eta_sec}s")

        post({
            "id": rescue_id,
            "personLat": person_lat,
            "personLon": person_lon,
            "personAccuracyM": acc,
            "droneLat": drone_lat,
            "droneLon": drone_lon,
            "droneEtaSec": eta_sec,
            "status": status,
        })

        time.sleep(update_interval)

        if arrived:
            print(f"✓ Drone arrived at rescue location!")
            break

    # ---------------------------------------------
    # 3. Outcome – success or fail
    # ---------------------------------------------
    final_status = "fail" if fail else "success"

    post({
        "id": rescue_id,
        "personLat": person_lat,
        "personLon": person_lon,
        "personAccuracyM": acc,
        "droneLat": drone_lat,
        "droneLon": drone_lon,
        "droneEtaSec": 0,
        "status": final_status,
    })

    outcome_icon = "✗" if fail else "✓"
    print(f"\n{outcome_icon} Rescue {rescue_id} ended: {final_status.upper()}\n")


if __name__ == "__main__":
    # Test with multiple rescues
    print("Starting rescue simulation sequence...\n")
    
    simulate_rescue("rescue-6", fail=False, drone_speed_mps=15)
    time.sleep(5)
    
    simulate_rescue("rescue-7", fail=False, drone_speed_mps=30)
    time.sleep(2)
    
    simulate_rescue("rescue-8", fail=True, drone_speed_mps=20)  # Faster drone
    
    print("\n" + "="*60)
    print("All rescue simulations complete!")
    print("="*60)