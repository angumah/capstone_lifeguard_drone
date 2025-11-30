from flask import Flask, jsonify, request, Response
from flask_cors import CORS
import json
import time
from queue import Queue
from threading import Lock

from models import Rescue
from state_store import get_rescues, upsert_rescue, reset_rescues, get_completed_rescues, reset_completed
from rescue_timeout import start_timeout_monitor, stop_timeout_monitor
import atexit

# SSE - Server Sent Events clients management
sse_clients: list[Queue] = []
sse_clients_lock = Lock()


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
        Upsert a rescue record and notify SSE clients.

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
        
        # Notify all SSE clients about the update
        notify_sse_clients({
            "type": "rescue_update",
            "data": rescue.to_dict()
        })
        
        return rescue.to_dict(), 200

    @app.post("/api/rescues/reset")
    def reset():
        """Reset only active rescues"""
        reset_rescues()
        
        # Notify clients about reset
        notify_sse_clients({
            "type": "rescues_reset"
        })
        
        return {"status": "reset"}, 200

    @app.post("/api/rescues/completed/reset")
    def reset_completed_rescues():
        """Reset only completed rescues history"""
        reset_completed()
        
        # Notify clients about completed reset
        notify_sse_clients({
            "type": "completed_reset"
        })
        
        return {"status": "reset"}, 200

    @app.get("/api/rescues/stream")
    def stream_rescues():
        """
        SSE endpoint for real-time rescue updates.
        Clients connect once and receive push notifications.
        """
        def event_stream():
            # Create a queue for this client
            client_queue: Queue = Queue()
            
            # Register this client
            with sse_clients_lock:
                sse_clients.append(client_queue)
            
            try:
                # Send initial connection message
                yield f"data: {json.dumps({'type': 'connected'})}\n\n"
                
                # Send current state immediately
                rescues = [r.to_dict() for r in get_rescues()]
                yield f"data: {json.dumps({'type': 'initial_state', 'rescues': rescues})}\n\n"
                
                # Keep connection alive and send updates
                while True:
                    try:
                        # Wait for message with timeout to send keepalive
                        message = client_queue.get(timeout=15)
                        yield f"data: {json.dumps(message)}\n\n"
                    except:
                        # Send keepalive comment every 15 seconds
                        yield ": keepalive\n\n"
                        
            except GeneratorExit:
                # Client disconnected
                pass
            finally:
                # Unregister this client
                with sse_clients_lock:
                    if client_queue in sse_clients:
                        sse_clients.remove(client_queue)

        return Response(
            event_stream(),
            mimetype="text/event-stream",
            headers={
                "Cache-Control": "no-cache",
                "X-Accel-Buffering": "no",
                "Connection": "keep-alive",
            }
        )

    return app


def notify_sse_clients(message: dict):
    """Send a message to all connected SSE clients"""
    with sse_clients_lock:
        # Remove dead clients
        dead_clients = []
        for client in sse_clients:
            try:
                client.put_nowait(message)
            except:
                dead_clients.append(client)
        
        # Clean up dead clients
        for client in dead_clients:
            sse_clients.remove(client)


app = create_app()

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5050, debug=True, threaded=True)