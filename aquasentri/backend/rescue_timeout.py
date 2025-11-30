"""
Rescue timeout monitoring system.
Automatically marks rescues as failed if they haven't received updates within the timeout period.
"""
from datetime import datetime, timezone, timedelta
import threading
import time
from typing import Optional

from models import Rescue
from state_store import get_rescues, upsert_rescue

# Timeout configuration
# If a rescue in "in_progress" or "pending" hasn't been updated in this many seconds, mark as failed
RESCUE_TIMEOUT_SECONDS = 30  # Reasonable for water rescue scenarios

# Check interval - how often we check for timeouts
CHECK_INTERVAL_SECONDS = 5


class RescueTimeoutMonitor:
    """
    Background thread that monitors rescue operations for timeouts.
    Runs independently and marks stale rescues as failed.
    """
    
    def __init__(self, timeout_seconds: int = RESCUE_TIMEOUT_SECONDS):
        self.timeout_seconds = timeout_seconds
        self.running = False
        self.thread: Optional[threading.Thread] = None
        
    def start(self):
        """Start the timeout monitor in a background thread"""
        if self.running:
            return
            
        self.running = True
        self.thread = threading.Thread(target=self._monitor_loop, daemon=True)
        self.thread.start()
        print(f"✓ Rescue timeout monitor started (timeout: {self.timeout_seconds}s)")
        
    def stop(self):
        """Stop the timeout monitor"""
        self.running = False
        if self.thread:
            self.thread.join(timeout=2)
        print("✓ Rescue timeout monitor stopped")
        
    def _monitor_loop(self):
        """Main monitoring loop - runs in background thread"""
        while self.running:
            try:
                self._check_timeouts()
            except Exception as e:
                print(f"⚠️  Error in timeout monitor: {e}")
            
            time.sleep(CHECK_INTERVAL_SECONDS)
    
    def _check_timeouts(self):
        """Check all active rescues for timeouts"""
        rescues = get_rescues()
        now = datetime.now(timezone.utc)
        
        for rescue in rescues:
            # Only check rescues that are in progress or pending
            if rescue.status not in ("pending", "in_progress"):
                continue
            
            # Parse the last update time
            try:
                last_update = datetime.fromisoformat(rescue.updatedAt)
                
                # Ensure timezone awareness
                if last_update.tzinfo is None:
                    last_update = last_update.replace(tzinfo=timezone.utc)
                
                # Calculate time since last update
                time_since_update = (now - last_update).total_seconds()
                
                # If timeout exceeded, mark as failed
                if time_since_update > self.timeout_seconds:
                    print(f"⚠️  Rescue {rescue.id} timed out ({time_since_update:.1f}s since last update)")
                    
                    # Create updated rescue with failed status
                    failed_rescue = Rescue(
                        id=rescue.id,
                        personLat=rescue.personLat,
                        personLon=rescue.personLon,
                        personAccuracyM=rescue.personAccuracyM,
                        droneLat=rescue.droneLat,
                        droneLon=rescue.droneLon,
                        droneEtaSec=None,
                        status="fail",
                        updatedAt=now.isoformat()
                    )
                    
                    # Update the rescue
                    upsert_rescue(failed_rescue)
                    print(f"✗ Rescue {rescue.id} marked as FAILED (timeout)")
                    
            except Exception as e:
                print(f"⚠️  Error processing rescue {rescue.id}: {e}")


# Global monitor instance
_monitor: Optional[RescueTimeoutMonitor] = None


def start_timeout_monitor(timeout_seconds: int = RESCUE_TIMEOUT_SECONDS):
    """Start the global timeout monitor"""
    global _monitor
    
    if _monitor is None:
        _monitor = RescueTimeoutMonitor(timeout_seconds)
    
    _monitor.start()


def stop_timeout_monitor():
    """Stop the global timeout monitor"""
    global _monitor
    
    if _monitor:
        _monitor.stop()


def get_monitor() -> Optional[RescueTimeoutMonitor]:
    """Get the global monitor instance"""
    return _monitor