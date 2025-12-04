from dataclasses import dataclass, asdict, field
from datetime import datetime, timezone
from typing import Literal, Optional, Dict, Any


# Updated statuses to match your workflow:
# wearable detects -> pending -> lifeguard decides -> manual_dispatch OR drone_dispatched
RescueStatus = Literal[
    "pending",           # Alert received from wearable, awaiting lifeguard decision
    "manual_dispatch",   # Lifeguard going manually (no drone needed)
    "drone_dispatched",  # Lifeguard approved drone dispatch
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
    1. Wearable detects water -> "pending" (alert sent to station)
    2. Lifeguard decides -> "manual_dispatch" OR "drone_dispatched"
    3. If drone: "in_progress" (traveling) -> "arrived" (at location)
    4. Lifeguard confirms -> "success" (person saved)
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
    
    # Operator metadata
    lifeguardId: Optional[str] = None         # Which lifeguard is handling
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
                "pending", "manual_dispatch", "drone_dispatched", 
                "in_progress", "arrived", "success", "fail", "cancelled"
            )
            if status not in valid_statuses:
                raise ValueError(f"Invalid status: {status}")

        except KeyError as exc:
            raise ValueError(f"Missing required field: {exc.args[0]}") from exc
        except (TypeError, ValueError) as exc:
            raise ValueError(f"Invalid field value: {exc}") from exc

        now_iso = datetime.now(timezone.utc).isoformat()

        return cls(
            id=rid,
            personLat=person_lat,
            personLon=person_lon,
            personAccuracyM=person_acc,
            droneLat=drone_lat,
            droneLon=drone_lon,
            droneEtaSec=drone_eta,
            status=status,  # type: ignore[arg-type]
            detectedAt=payload.get("detectedAt", now_iso),
            updatedAt=now_iso,
            dispatchedAt=payload.get("dispatchedAt"),
            arrivedAt=payload.get("arrivedAt"),
            completedAt=payload.get("completedAt"),
            lifeguardId=payload.get("lifeguardId"),
            dispatchMethod=payload.get("dispatchMethod"),
            notes=payload.get("notes"),
        )

    def to_dict(self) -> Dict[str, Any]:
        return asdict(self)