from dataclasses import dataclass, asdict, field
from datetime import datetime, timezone, timedelta
from typing import Literal, Optional, Dict, Any


# Updated statuses to match your workflow:
# wearable detects -> pending -> 15s countdown -> auto-dispatch OR cancel
RescueStatus = Literal[
    "pending",           # Alert received, 15-second countdown active
    "drone_dispatched",  # Drone approved for dispatch (auto or manual confirmation)
    "in_progress",       # Drone actively traveling to person
    "arrived",           # Drone arrived at location, awaiting lifeguard pickup confirmation
    "success",           # Person rescued successfully by lifeguard
    "fail",              # Rescue failed or person not found
    "cancelled"          # False alarm or cancelled by operator
]


@dataclass
class Rescue:
    """
    In-memory representation of a rescue.
    
    Workflow:
    1. Wearable detects water -> "pending" (15-second countdown starts)
    2. Lifeguard can cancel OR let countdown expire
    3. At 0 seconds: "drone_dispatched" (automatic)
    4. Drone travels: "in_progress" -> "arrived" 
    5. Lifeguard confirms: "success" (person saved)
    """
    id: str

    # Person location (from wearable GPS)
    personLat: float
    personLon: float
    personAccuracyM: float

    # Drone location (if dispatched)
    droneLat: float
    droneLon: float
    droneEtaSec: Optional[float]

    # Status tracking
    status: RescueStatus
    
    # Timestamps
    detectedAt: str = field(default_factory=lambda: datetime.now(timezone.utc).isoformat())
    updatedAt: str = field(default_factory=lambda: datetime.now(timezone.utc).isoformat())
    dispatchedAt: Optional[str] = None   # When lifeguard made decision
    arrivedAt: Optional[str] = None      # When drone arrived (if applicable)
    completedAt: Optional[str] = None    # When rescue finished
    
    # Auto-dispatch countdown (15 seconds from detection)
    autoDispatchAt: Optional[str] = None  # When auto-dispatch will trigger (detectedAt + 15s)
    
    # Operator metadata
    dispatchMethod: Optional[str] = None      # "drone" or "manual"
    notes: Optional[str] = None               # Operator notes

    @classmethod
    def from_payload(cls, payload: Dict[str, Any]) -> "Rescue":
        """
        Construct / update a Rescue from a JSON payload.
        Raises ValueError if required fields are missing or invalid.
        """
        try:
            rid = str(payload["id"])
            person_lat = float(payload["personLat"])
            person_lon = float(payload["personLon"])
            person_acc = float(payload.get("personAccuracyM", 10.0))

            drone_lat = float(payload.get("droneLat", person_lat))
            drone_lon = float(payload.get("droneLon", person_lon))
            drone_eta = payload.get("droneEtaSec")
            if drone_eta is not None:
                drone_eta = float(drone_eta)

            status = payload.get("status", "pending")
            valid_statuses = (
                "pending", "drone_dispatched", 
                "in_progress", "arrived", "success", "fail", "cancelled"
            )
            if status not in valid_statuses:
                raise ValueError(f"Invalid status: {status}")

        except KeyError as exc:
            raise ValueError(f"Missing required field: {exc.args[0]}") from exc
        except (TypeError, ValueError) as exc:
            raise ValueError(f"Invalid field value: {exc}") from exc

        now_iso = datetime.now(timezone.utc).isoformat()
        
        # Calculate auto-dispatch time (15 seconds from detection)
        detected_at_str = payload.get("detectedAt", now_iso)
        detected_at = datetime.fromisoformat(detected_at_str.replace('Z', '+00:00'))
        if detected_at.tzinfo is None:
            detected_at = detected_at.replace(tzinfo=timezone.utc)
        
        auto_dispatch_at = detected_at + timedelta(seconds=15)
        auto_dispatch_at_iso = auto_dispatch_at.isoformat()

        return cls(
            id=rid,
            personLat=person_lat,
            personLon=person_lon,
            personAccuracyM=person_acc,
            droneLat=drone_lat,
            droneLon=drone_lon,
            droneEtaSec=drone_eta,
            status=status,  # type: ignore[arg-type]
            detectedAt=detected_at_str,
            updatedAt=now_iso,
            dispatchedAt=payload.get("dispatchedAt"),
            arrivedAt=payload.get("arrivedAt"),
            completedAt=payload.get("completedAt"),
            autoDispatchAt=auto_dispatch_at_iso,
            dispatchMethod=payload.get("dispatchMethod"),
            notes=payload.get("notes"),
        )

    def to_dict(self) -> Dict[str, Any]:
        return asdict(self)