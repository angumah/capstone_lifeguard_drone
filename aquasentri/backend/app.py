from __future__ import annotations

from flask import Flask, jsonify, request
from flask_cors import CORS

from models import Rescue
from state_store import get_rescues, upsert_rescue, reset_rescues, get_completed_rescues, reset_completed
from rescue_timeout import start_timeout_monitor, stop_timeout_monitor
import atexit


def create_app() -> Flask:
    app = Flask(__name__)

    # CORS - Cross-Origin Resource Sharing
    CORS(
        app,
        resources={r"/api/*": {"origins": ["http://localhost:5173"]}},
    )

    # Start the timeout monitor when app is created
    start_timeout_monitor(timeout_seconds=30)
    
    # Ensure monitor stops when app shuts down
    atexit.register(stop_timeout_monitor)

    @app.get("/api/health")
    def health() -> tuple[dict, int]:
        return {"status": "ok"}, 200

    @app.get("/api/rescues")
    def list_rescues():
        """Return only active rescues (pending, in_progress)"""
        rescues = [r.to_dict() for r in get_rescues()]
        return jsonify(rescues), 200

    @app.get("/api/rescues/completed")
    def list_completed():
        """Return completed rescues (success, fail)"""
        rescues = [r.to_dict() for r in get_completed_rescues()]
        return jsonify(rescues), 200

    @app.post("/api/rescues/update")
    def update_rescue():
        """
        Upsert a rescue record.

        Example JSON:
        {
          "id": "rescue-1",
          "personLat": 42.3605,
          "personLon": -71.0595,
          "personAccuracyM": 8,
          "droneLat": 42.3592,
          "droneLon": -71.0605,
          "droneEtaSec": 12,
          "status": "in_progress"
        }
        """
        if not request.is_json:
            return {"error": "Expected application/json body"}, 400

        payload = request.get_json(silent=True) or {}

        try:
            rescue = Rescue.from_payload(payload)
        except ValueError as exc:
            return {"error": str(exc)}, 400

        upsert_rescue(rescue)
        return rescue.to_dict(), 200

    @app.post("/api/rescues/reset")
    def reset():
        """Reset only active rescues"""
        reset_rescues()
        return {"status": "reset"}, 200

    @app.post("/api/rescues/completed/reset")
    def reset_completed_rescues():
        """Reset only completed rescues history"""
        reset_completed()
        return {"status": "reset"}, 200

    return app


app = create_app()

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5050, debug=True)