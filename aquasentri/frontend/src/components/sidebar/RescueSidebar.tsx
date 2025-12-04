import { useEffect, useState, useRef } from "react";
import type { Rescue } from "../../types/rescue";
import { StatusBadge } from "../ui/StatusBadge";
import { LifeguardDecisionPanel } from "./LifeguardDecisionPanel";

type Props = {
  rescues: Rescue[];
  staleRescues: Set<string>;
  onFocus?: (rescue: Rescue) => void;
  hideHeader?: boolean;
};

export function RescueSidebar({ rescues, staleRescues, onFocus, hideHeader }: Props) {
  const [historyOpen, setHistoryOpen] = useState(false);
  const [search, setSearch] = useState("");
  const [sortNewestFirst, setSortNewestFirst] = useState(true);
  const [history, setHistory] = useState<Rescue[]>([]);
  const [selectedRescue, setSelectedRescue] = useState<string | null>(null);
  const historyEventSourceRef = useRef<EventSource | null>(null);

  const baseUrl =
    import.meta.env.VITE_API_BASE_URL ?? "http://localhost:5050/api";

  // Fetch completed rescues when dropdown opens
  useEffect(() => {
    if (!historyOpen) {
      if (historyEventSourceRef.current) {
        historyEventSourceRef.current.close();
        historyEventSourceRef.current = null;
      }
      return;
    }

    const fetchCompleted = async () => {
      try {
        const res = await fetch(`${baseUrl}/rescues/completed`);
        if (!res.ok) return;
        const data: Rescue[] = await res.json();
        setHistory(data);
      } catch (err) {
        console.error("Failed to fetch completed rescues:", err);
      }
    };

    fetchCompleted();

    const eventSource = new EventSource(`${baseUrl}/rescues/stream`);
    historyEventSourceRef.current = eventSource;

    eventSource.onmessage = (event) => {
      try {
        const message = JSON.parse(event.data);

        if (message.type === "rescue_update") {
          const rescue = message.data;
          if (["success", "fail", "cancelled"].includes(rescue.status)) {
            setHistory((prev) => {
              const exists = prev.some((r) => r.id === rescue.id);
              if (exists) {
                return prev.map((r) => (r.id === rescue.id ? rescue : r));
              } else {
                return [rescue, ...prev];
              }
            });
          }
        } else if (message.type === "completed_reset") {
          setHistory([]);
        }
      } catch (err) {
        console.error("Failed to parse SSE message:", err);
      }
    };

    return () => {
      eventSource.close();
    };
  }, [historyOpen, baseUrl]);

  // API call helpers
  const updateRescue = async (rescue: Partial<Rescue>) => {
    try {
      const res = await fetch(`${baseUrl}/rescues/update`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(rescue),
      });

      if (!res.ok) {
        console.error("Failed to update rescue:", await res.text());
      }
    } catch (err) {
      console.error("Error updating rescue:", err);
    }
  };

  const handleDispatchDrone = async (rescueId: string, lifeguardId: string) => {
    const rescue = rescues.find((r) => r.id === rescueId);
    if (!rescue) return;

    await updateRescue({
      ...rescue,
      status: "drone_dispatched",
      lifeguardId,
      dispatchMethod: "drone",
      dispatchedAt: new Date().toISOString(),
    });
  };

  const handleManualDispatch = async (rescueId: string, lifeguardId: string) => {
    const rescue = rescues.find((r) => r.id === rescueId);
    if (!rescue) return;

    await updateRescue({
      ...rescue,
      status: "manual_dispatch",
      lifeguardId,
      dispatchMethod: "manual",
      dispatchedAt: new Date().toISOString(),
    });
  };

  const handleCancel = async (rescueId: string, reason: string) => {
    const rescue = rescues.find((r) => r.id === rescueId);
    if (!rescue) return;

    await updateRescue({
      ...rescue,
      status: "cancelled",
      notes: reason,
      completedAt: new Date().toISOString(),
    });
  };

  const handleConfirmArrival = async (rescueId: string) => {
    const rescue = rescues.find((r) => r.id === rescueId);
    if (!rescue) return;

    await updateRescue({
      ...rescue,
      status: "arrived",
      arrivedAt: new Date().toISOString(),
    });
  };

  const handleConfirmSuccess = async (rescueId: string) => {
    const rescue = rescues.find((r) => r.id === rescueId);
    if (!rescue) return;

    await updateRescue({
      ...rescue,
      status: "success",
      completedAt: new Date().toISOString(),
    });
  };

  const handleClearHistory = async () => {
    try {
      const res = await fetch(`${baseUrl}/rescues/completed/reset`, {
        method: "POST",
      });

      if (res.ok) {
        setHistory([]);
      }
    } catch (err) {
      console.error("Error clearing history:", err);
    }
  };

  // Filter history
  const filtered = history
    .filter((r) => r.id.toLowerCase().includes(search.toLowerCase()))
    .sort((a, b) =>
      sortNewestFirst
        ? new Date(b.updatedAt).getTime() - new Date(a.updatedAt).getTime()
        : new Date(a.updatedAt).getTime() - new Date(b.updatedAt).getTime()
    );

  return (
    <div className="flex h-full flex-col bg-slate-950/95 text-slate-50">
      {!hideHeader && (
        <div className="border-b border-slate-800 px-4 py-3">
          <h1 className="text-lg font-semibold">Active Rescues</h1>
        </div>
      )}

      {/* Active Rescues Section */}
      <div className="flex-1 space-y-3 overflow-y-auto px-4 py-4">
        {rescues.length === 0 && (
          <div className="text-center text-sm text-slate-400">
            No active rescues
          </div>
        )}

        {rescues.map((r) => {
          const isStale = staleRescues.has(r.id);
          const isSelected = selectedRescue === r.id;

          return (
            <div
              key={r.id}
              className={`rounded-lg border p-4 transition ${
                isStale
                  ? "border-red-500/70 bg-red-900/20"
                  : isSelected
                  ? "border-sky-400/70 bg-sky-900/20"
                  : "border-slate-700/70 bg-slate-900/70"
              }`}
            >
              <button
                onClick={() => {
                  onFocus?.(r);
                  setSelectedRescue(isSelected ? null : r.id);
                }}
                className="w-full text-left"
              >
                <div className="flex items-center justify-between">
                  <div className="flex items-center gap-2">
                    <span className="font-semibold">{r.id}</span>
                    {isStale && (
                      <span className="flex items-center gap-1 text-xs text-red-400">
                        <svg
                          className="h-3 w-3 animate-pulse"
                          fill="currentColor"
                          viewBox="0 0 20 20"
                        >
                          <path
                            fillRule="evenodd"
                            d="M10 18a8 8 0 100-16 8 8 0 000 16zM8.707 7.293a1 1 0 00-1.414 1.414L8.586 10l-1.293 1.293a1 1 0 101.414 1.414L10 11.414l1.293 1.293a1 1 0 001.414-1.414L11.414 10l1.293-1.293a1 1 0 00-1.414-1.414L10 8.586 8.707 7.293z"
                            clipRule="evenodd"
                          />
                        </svg>
                        No Signal
                      </span>
                    )}
                  </div>
                  <StatusBadge status={r.status} />
                </div>

                <div className="mt-2 text-xs text-slate-400">
                  Person @ {r.personLat.toFixed(4)}, {r.personLon.toFixed(4)}
                </div>
                <div className="text-xs text-slate-400">
                  Drone @ {r.droneLat.toFixed(4)}, {r.droneLon.toFixed(4)}
                </div>
                {r.droneEtaSec != null && r.droneEtaSec > 0 && (
                  <div className="mt-1 text-xs font-medium text-sky-400">
                    ETA: {r.droneEtaSec}s
                  </div>
                )}
              </button>

              {/* Decision panel for selected rescue */}
              {isSelected && (
                <div className="mt-3 pt-3 border-t border-slate-700">
                  <LifeguardDecisionPanel
                    rescue={r}
                    onDispatchDrone={handleDispatchDrone}
                    onManualDispatch={handleManualDispatch}
                    onCancel={handleCancel}
                    onConfirmArrival={handleConfirmArrival}
                    onConfirmSuccess={handleConfirmSuccess}
                  />
                </div>
              )}
            </div>
          );
        })}
      </div>

      {/* History Section */}
      <div className="border-t border-slate-800 px-4 py-4">
        <button
          className="flex w-full items-center justify-between text-sm font-semibold text-slate-300 hover:text-slate-100 transition"
          onClick={() => setHistoryOpen((o) => !o)}
        >
          <span>Previous Rescues</span>
          <span className="text-lg">{historyOpen ? "▾" : "▸"}</span>
        </button>

        {historyOpen && (
          <div className="mt-3 space-y-3">
            <input
              type="text"
              value={search}
              onChange={(e) => setSearch(e.target.value)}
              placeholder="Search by ID…"
              className="w-full rounded border border-slate-700 bg-slate-800 px-3 py-2 text-sm text-slate-200 placeholder-slate-500 focus:border-sky-500 focus:outline-none"
            />

            <div className="flex items-center justify-between gap-2">
              <button
                onClick={() => setSortNewestFirst((s) => !s)}
                className="flex items-center gap-1.5 rounded bg-slate-700 px-2 py-1 text-xs text-slate-200 transition hover:bg-slate-600"
              >
                {sortNewestFirst ? "Newest First" : "Oldest First"}
              </button>

              <button
                onClick={handleClearHistory}
                className="rounded bg-red-700 px-2 py-1 text-xs text-red-100 transition hover:bg-red-600"
              >
                Clear All
              </button>
            </div>

            <div className="max-h-80 space-y-2 overflow-y-auto">
              {filtered.length === 0 && (
                <p className="text-center text-xs text-slate-400">
                  {history.length === 0
                    ? "No completed rescues yet."
                    : "No rescues match your search."}
                </p>
              )}

              {filtered.map((r) => (
                <button
                  key={r.id}
                  onClick={() => onFocus?.(r)}
                  className="w-full rounded border border-slate-700 bg-slate-900 p-3 text-left transition hover:border-slate-600 hover:bg-slate-800"
                >
                  <div className="flex items-center justify-between">
                    <span className="font-semibold text-sm">{r.id}</span>
                    <StatusBadge status={r.status} />
                  </div>
                  <p className="mt-1 text-xs text-slate-400">
                    {new Date(r.updatedAt).toLocaleString()}
                  </p>
                  {r.lifeguardId && (
                    <p className="mt-1 text-xs text-slate-500">
                      By: {r.lifeguardId}
                    </p>
                  )}
                </button>
              ))}
            </div>
          </div>
        )}
      </div>
    </div>
  );
}