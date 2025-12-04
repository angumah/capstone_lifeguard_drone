import { useEffect, useState, useRef } from "react";
import type { Rescue } from "../types";
import { useToast } from "../hooks/useToast";

// Track last update time per rescue
const lastUpdateTimes = new Map<string, number>();
const STALE_WARNING_THRESHOLD = 10000; // 10 seconds without update = show warning

export function useRescues() {
  const [rescues, setRescues] = useState<Rescue[]>([]);
  const [staleRescues, setStaleRescues] = useState<Set<string>>(new Set());
  const previous = useRef<Rescue[]>([]);
  const { toast } = useToast();
  const eventSourceRef = useRef<EventSource | null>(null);
  const staleCheckIntervalRef = useRef<number | null>(null);

  const baseUrl =
    import.meta.env.VITE_API_BASE_URL ?? "http://localhost:5050/api";

  // Check for stale rescues every 2 seconds
  useEffect(() => {
    const checkStaleRescues = () => {
      const now = Date.now();
      const currentStale = new Set<string>();

      rescues.forEach((r) => {
        // SKIP pending rescues - they're in countdown mode and don't need backend updates
        if (r.status === "pending") {
          return;
        }

        const lastSeen = lastUpdateTimes.get(r.id);
        if (!lastSeen) return;

        const timeSinceUpdate = now - lastSeen;
        
        // Only mark in_progress rescues as stale (drone should be sending updates)
        if (
          timeSinceUpdate > STALE_WARNING_THRESHOLD &&
          r.status === "in_progress"
        ) {
          currentStale.add(r.id);

          // Show warning toast when connection is first lost
          if (!staleRescues.has(r.id)) {
            toast({
              title: `Connection Lost - ${r.id}`,
              description: "No updates received from drone",
              variant: "destructive",
              duration: 5000,
            });
          }
        }
      });

      setStaleRescues(currentStale);
    };

    staleCheckIntervalRef.current = window.setInterval(checkStaleRescues, 2000);

    return () => {
      if (staleCheckIntervalRef.current) {
        clearInterval(staleCheckIntervalRef.current);
      }
    };
  }, [rescues, staleRescues, toast]);

  // Handle rescue updates
  const handleRescueUpdate = (newRescues: Rescue[]) => {

    newRescues.forEach((r) => {
      const rescueUpdateTime = new Date(r.updatedAt).getTime();
      const lastSeen = lastUpdateTimes.get(r.id);

      // Update last seen time if this is a new update
      if (!lastSeen || rescueUpdateTime > lastSeen) {
        lastUpdateTimes.set(r.id, rescueUpdateTime);
      }

      // Check for status transitions to success/fail
      const before = previous.current.find((p) => p.id === r.id);
      if (
        before &&
        before.status !== r.status &&
        (r.status === "success" || r.status === "fail")
      ) {
        toast({
          title: `Rescue ${r.id}`,
          description:
            r.status === "success"
              ? "Rescue completed successfully 🚁"
              : "Rescue failed ✗",
          variant: r.status === "success" ? "success" : "destructive",
        });

        // Clean up tracking for completed rescue
        lastUpdateTimes.delete(r.id);
      }
    });

    // Clean up tracking for rescues that disappeared
    previous.current.forEach((prev) => {
      const stillActive = newRescues.find((r) => r.id === prev.id);
      if (!stillActive) {
        lastUpdateTimes.delete(prev.id);
      }
    });

    previous.current = newRescues;
    setRescues(newRescues);
  };

  // Set up SSE connection
  useEffect(() => {
    console.log("📡 Connecting to SSE stream...");

    const eventSource = new EventSource(`${baseUrl}/rescues/stream`);
    eventSourceRef.current = eventSource;

    eventSource.onopen = () => {
      console.log("✅ SSE connection established");
    };

    eventSource.onmessage = (event) => {
      try {
        const message = JSON.parse(event.data);

        switch (message.type) {
          case "connected":
            console.log("📡 SSE connected");
            break;

          case "initial_state":
            console.log("📦 Received initial state:", message.rescues.length, "rescues");
            handleRescueUpdate(message.rescues);
            break;

          case "rescue_update":
            console.log("🔄 Rescue update:", message.data.id);
            // Fetch current state to get all rescues
            fetch(`${baseUrl}/rescues`)
              .then((res) => res.json())
              .then((data) => handleRescueUpdate(data))
              .catch((err) => console.error("Failed to fetch rescues:", err));
            break;

          case "rescues_reset":
            console.log("🗑️ Rescues reset");
            setRescues([]);
            lastUpdateTimes.clear();
            break;

          case "completed_reset":
            console.log("🗑️ Completed rescues reset");
            // History component will handle this
            break;

          default:
            console.log("📨 Unknown message type:", message.type);
        }
      } catch (err) {
        console.error("Failed to parse SSE message:", err);
      }
    };

    eventSource.onerror = (error) => {
      console.error("❌ SSE connection error:", error);
      eventSource.close();

      // Reconnect after 3 seconds
      setTimeout(() => {
        console.log("🔄 Reconnecting to SSE...");
        // The effect will run again and create a new connection
      }, 3000);
    };

    // Cleanup on unmount
    return () => {
      console.log("🔌 Closing SSE connection");
      eventSource.close();
    };
  }, [baseUrl]);

  return { rescues, staleRescues };
}