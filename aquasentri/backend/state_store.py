from typing import Dict, List
from models import Rescue


# Active rescues shown on the map (pending decisions or active missions)
_active_rescues: Dict[str, Rescue] = {}

# Completed rescues (success/fail/cancelled) for history/log
_completed_rescues: Dict[str, Rescue] = {}


def upsert_rescue(rescue: Rescue) -> Rescue:
    """
    Update or insert a rescue.
    
    Active statuses: pending, manual_dispatch, drone_dispatched, in_progress, arrived
    Completed statuses: success, fail, cancelled
    """
    # Completed rescues move to history
    if rescue.status in ("success", "fail", "cancelled"):
        _completed_rescues[rescue.id] = rescue
        
        # Remove from active store if present
        if rescue.id in _active_rescues:
            del _active_rescues[rescue.id]
        
        return rescue

    # All other statuses stay active
    _active_rescues[rescue.id] = rescue
    return rescue


def get_rescues() -> List[Rescue]:
    """
    Return active rescues (pending, manual_dispatch, drone_dispatched, in_progress, arrived)
    Sorted by most recently updated first
    """
    return sorted(_active_rescues.values(), key=lambda r: r.updatedAt, reverse=True)


def get_completed_rescues() -> List[Rescue]:
    """
    Return completed rescues (success, fail, cancelled)
    Sorted by most recently completed first
    """
    return sorted(_completed_rescues.values(), key=lambda r: r.updatedAt, reverse=True)


def reset_rescues() -> None:
    """Clear active rescues only"""
    _active_rescues.clear()


def reset_completed() -> None:
    """Clear completed history"""
    _completed_rescues.clear()


def reset_all() -> None:
    """Clear both active and completed rescues"""
    _active_rescues.clear()
    _completed_rescues.clear()