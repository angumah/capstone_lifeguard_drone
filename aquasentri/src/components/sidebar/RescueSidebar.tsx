import { useEffect, useState } from "react";
import type { Rescue } from "../../types";
import { StatusBadge } from "../ui/StatusBadge";

type Props = {
  rescues: Rescue[];
  onFocus?: (rescue: Rescue) => void;
  hideHeader?: boolean;
};

export function RescueSidebar({ rescues, onFocus, hideHeader }: Props) {
  const [historyOpen, setHistoryOpen] = useState(false);
  const [search, setSearch] = useState("");
  const [sortNewestFirst, setSortNewestFirst] = useState(true);
  const [history, setHistory] = useState<Rescue[]>([]);

  const baseUrl =
    import.meta.env.VITE_API_BASE_URL ?? "http://localhost:5050/api";

  // Fetch completed rescues from backend
  useEffect(() => {
    if (!historyOpen) return;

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
    const interval = setInterval(fetchCompleted, 2000);
    return () => clearInterval(interval);
  }, [historyOpen, baseUrl]);

  // Filter and sort history
  const filtered = history
    .filter((r) => r.id.toLowerCase().includes(search.toLowerCase()))
    .sort((a, b) =>
      sortNewestFirst
        ? new Date(b.updatedAt).getTime() - new Date(a.updatedAt).getTime()
        : new Date(a.updatedAt).getTime() - new Date(b.updatedAt).getTime()
    );

  const handleClearHistory = async () => {
    try {
      const res = await fetch(`${baseUrl}/rescues/completed/reset`, {
        method: "POST",
      })

      if (res.ok) {
        setHistory([])
      } else {
        console.error("Failed to clear history.")
      }
    } catch (err) {
      console.error("Error clearing history:", err);
    }
  };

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

        {rescues.map((r) => (
          <button
            key={r.id}
            onClick={() => onFocus?.(r)}
            className="w-full rounded-lg border border-slate-700/70 bg-slate-900/70 p-4 text-left transition hover:border-sky-400/60 hover:bg-slate-900"
          >
            <div className="flex items-center justify-between">
              <span className="font-semibold">{r.id}</span>
              <StatusBadge status={r.status} />
            </div>
            <div className="mt-2 text-xs text-slate-400">
              Person @ {r.personLat.toFixed(4)}, {r.personLon.toFixed(4)}
            </div>
            <div className="text-xs text-slate-400">
              Drone @ {r.droneLat.toFixed(4)}, {r.droneLon.toFixed(4)}
            </div>
            {r.droneEtaSec && r.droneEtaSec !== null && r.droneEtaSec > 0 && (
              <div className="mt-1 text-xs font-medium text-sky-400">
                ETA: {r.droneEtaSec}s
              </div>
            )}
          </button>
        ))}
      </div>

      {/* Previous Rescues Dropdown */}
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
            {/* Search bar */}
            <input
              type="text"
              value={search}
              onChange={(e) => setSearch(e.target.value)}
              placeholder="Search by ID…"
              className="w-full rounded border border-slate-700 bg-slate-800 px-3 py-2 text-sm text-slate-200 placeholder-slate-500 focus:border-sky-500 focus:outline-none focus:ring-1 focus:ring-sky-500"
            />

            {/* Filter + Clear buttons */}
            <div className="flex items-center justify-between gap-2">
              <button
                onClick={() => setSortNewestFirst((s) => !s)}
                className="flex items-center gap-1.5 rounded bg-slate-700 px-2 py-1 text-xs text-slate-200 transition hover:bg-slate-600"
              >
                <svg
                  className="h-3 w-3"
                  fill="none"
                  stroke="currentColor"
                  viewBox="0 0 24 24"
                >
                  <path
                    strokeLinecap="round"
                    strokeLinejoin="round"
                    strokeWidth={2}
                    d="M3 4h13M3 8h9m-9 4h6m4 0l4-4m0 0l4 4m-4-4v12"
                  />
                </svg>
                <span>{sortNewestFirst ? "Newest First" : "Oldest First"}</span>
              </button>

              <button
                onClick={handleClearHistory}
                className="flex items-center gap-1.5 rounded bg-red-700 px-2 py-1 text-xs text-red-100 transition hover:bg-red-600"
              >
                <svg
                  className="h-3 w-3"
                  fill="none"
                  stroke="currentColor"
                  viewBox="0 0 24 24"
                >
                  <path
                    strokeLinecap="round"
                    strokeLinejoin="round"
                    strokeWidth={2}
                    d="M19 7l-.867 12.142A2 2 0 0116.138 21H7.862a2 2 0 01-1.995-1.858L5 7m5 4v6m4-6v6m1-10V4a1 1 0 00-1-1h-4a1 1 0 00-1 1v3M4 7h16"
                  />
                </svg>
                <span>Clear All</span>
              </button>
            </div>

            {/* History items */}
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
                    <span
                      className={`text-xs font-medium ${
                        r.status === "success"
                          ? "text-emerald-400"
                          : "text-rose-400"
                      }`}
                    >
                      {r.status === "success" ? "✓ Success" : "✗ Failed"}
                    </span>
                  </div>
                  <p className="mt-1 text-xs text-slate-400">
                    {new Date(r.updatedAt).toLocaleString()}
                  </p>
                  <div className="mt-1 text-xs text-slate-500">
                    Person: {r.personLat.toFixed(4)}, {r.personLon.toFixed(4)}
                  </div>
                </button>
              ))}
            </div>
          </div>
        )}
      </div>
    </div>
  );
}