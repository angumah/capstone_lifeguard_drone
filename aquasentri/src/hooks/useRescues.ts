import { useEffect, useState, useRef } from "react";
import type { Rescue } from "../types";
import { useToast } from "../hooks/useToast";

export function useRescues() {
  const [rescues, setRescues] = useState<Rescue[]>([]);
  const previous = useRef<Rescue[]>([]);
  const { toast } = useToast();

  const baseUrl =
    import.meta.env.VITE_API_BASE_URL ?? "http://localhost:5050/api";

  async function fetchState() {
    try {
      const res = await fetch(`${baseUrl}/rescues`);
      if (!res.ok) return;

      const data: Rescue[] = await res.json();

      // Check for status transitions to success/fail
      data.forEach((r) => {
        const before = previous.current.find((p) => p.id === r.id);

        // If status just changed to success or fail, show toast immediately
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
        }
      });

    // Also check if any rescues disappeared (moved to completed)
      previous.current.forEach((prev) => {
        const stillActive = data.find((r) => r.id === prev.id);
        
        // If it was in_progress or pending and now gone, it completed
        if (!stillActive && (prev.status === "in_progress" || prev.status === "pending")) {
          // This rescue completed - it will be in the /completed endpoint
          // Toast was already shown above when status changed
        }
      });

      previous.current = data;
      setRescues(data);
    } catch (err) {
      console.error("Fetch failed:", err);
    }
  }

  useEffect(() => {
    fetchState();
    const interval = setInterval(fetchState, 1000);
    return () => clearInterval(interval);
  }, [baseUrl]);

  return rescues;
}