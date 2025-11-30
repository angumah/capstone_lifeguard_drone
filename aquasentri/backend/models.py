from dataclasses import dataclass, asdict, field
from datetime import datetime, timezone
from typing import Literal, Optional, Dict, Any


RescueStatus = Literal["pending", "in_progress", "success", "fail"]


@dataclass
class Rescue:
    """
    In-memory representation of a rescue.

    This should match the TypeScript `Rescue` type used in the frontend.
    """
    id: str

    personLat: float
    personLon: float
    personAccuracyM: float

    droneLat: float
    droneLon: float
    droneEtaSec: Optional[float]

    status: RescueStatus
    updatedAt: str = field(default_factory=lambda: datetime.utcnow().isoformat()) # ISO-8601 string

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
            if status not in ("pending", "in_progress", "success", "fail"):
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
            updatedAt=now_iso,
        )

    def to_dict(self) -> Dict[str, Any]:
        return asdict(self)

