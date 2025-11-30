from typing import Dict, List

from models import Rescue


# Active rescues shown on the map
_active_rescues: Dict[str, Rescue] = {}

# Completed rescues (success/fail) for history/log
_completed_rescues: Dict[str, Rescue] = {}


def upsert_rescue(rescue: Rescue) -> Rescue:
    """
    Update or insert a rescue.
    If status is success/fail, move to completed store.
    Otherwise, keep in active store.
    """
    if rescue.status in ("success", "fail"):
        # Move to completed store
        _completed_rescues[rescue.id] = rescue

        # Remove from active store if present
        if rescue.id in _active_rescues:
            del _active_rescues[rescue.id]
        
        return rescue

    # Otherwise, keep it active
    _active_rescues[rescue.id] = rescue
    return rescue


def get_rescues() -> List[Rescue]:
    """Return active rescues only (pending, in_progress)"""
    return sorted(_active_rescues.values(), key=lambda r: r.updatedAt, reverse=True)


def get_completed_rescues() -> List[Rescue]:
    """Return completed rescues (success, fail)"""
    return sorted(_completed_rescues.values(), key=lambda r: r.updatedAt, reverse=True)


def reset_rescues() -> None:
    """Clear active rescues only"""
    _active_rescues.clear()

def reset_completed() -> None:
    _completed_rescues.clear()


def reset_all() -> None:
    """Clear both active and completed rescues"""
    _active_rescues.clear()
    _completed_rescues.clear()