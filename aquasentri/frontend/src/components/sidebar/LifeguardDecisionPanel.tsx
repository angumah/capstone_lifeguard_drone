import { useState, useEffect } from "react";
import type { Rescue } from "../../types/rescue";

type Props = {
  rescue: Rescue;
  onDispatchDrone: (rescueId: string) => void;
  onCancel: (rescueId: string, reason: string) => void;
  onConfirmSuccess: (rescueId: string) => void;
};

export function LifeguardDecisionPanel({
  rescue,
  onDispatchDrone,
  onCancel,
  onConfirmSuccess,
}: Props) {
  const [showCancelDialog, setShowCancelDialog] = useState(false);
  const [cancelReason, setCancelReason] = useState("");
  const [countdown, setCountdown] = useState<number | null>(null);

  // Calculate countdown when status is pending
  useEffect(() => {
    if (rescue.status !== "pending" || !rescue.autoDispatchAt) {
      setCountdown(null);
      return;
    }

    const calculateRemaining = () => {
      const now = new Date().getTime();
      const dispatchTime = new Date(rescue.autoDispatchAt!).getTime();
      const remaining = Math.max(0, Math.ceil((dispatchTime - now) / 1000));
      return remaining;
    };

    // Initial calculation
    const remaining = calculateRemaining();
    setCountdown(remaining);

    // If already expired, trigger auto-dispatch
    if (remaining === 0) {
      onDispatchDrone(rescue.id);
      return;
    }

    // Update every second
    const interval = setInterval(() => {
      const newRemaining = calculateRemaining();
      setCountdown(newRemaining);

      // Auto-dispatch when countdown hits 0
      if (newRemaining === 0) {
        clearInterval(interval);
        onDispatchDrone(rescue.id);
      }
    }, 1000);

    return () => clearInterval(interval);
  }, [rescue.status, rescue.autoDispatchAt, rescue.id, onDispatchDrone]);

  // Pending status - show countdown and cancel button
  if (rescue.status === "pending") {
    const isUrgent = countdown !== null && countdown <= 5;

    return (
      <div
        className={`space-y-3 rounded-lg border p-4 transition-all`}
      >
        {/* Countdown display */}
        <div className="flex items-center justify-center gap-3">
          <svg
            className={`h-6 w-6 ${isUrgent ? "text-red-400" : "text-amber-400"}`}
            fill="currentColor"
            viewBox="0 0 20 20"
          >
            <path
              fillRule="evenodd"
              d="M10 18a8 8 0 100-16 8 8 0 000 16zm1-12a1 1 0 10-2 0v4a1 1 0 00.293.707l2.828 2.829a1 1 0 101.415-1.415L11 9.586V6z"
              clipRule="evenodd"
            />
          </svg>
          <div className="text-center">
            <div
              className={`text-3xl font-bold tabular-nums ${
                isUrgent ? "text-red-300" : "text-amber-300"
              }`}
            >
              {countdown !== null ? countdown : "..."}
            </div>
            <div className="text-xs text-slate-400">
              {isUrgent ? "DISPATCHING SOON!" : "seconds until auto-dispatch"}
            </div>
          </div>
        </div>

        {/* Info message */}
        <div
          className={`rounded border px-3 py-2 text-sm ${
            isUrgent
              ? "border-red-400/30 bg-red-900/20 text-red-200"
              : "border-amber-400/20 bg-amber-900/10 text-amber-200"
          }`}
        >
          🚁 Drone will dispatch automatically unless cancelled
        </div>

        {/* Cancel button */}
        <button
          onClick={() => setShowCancelDialog(true)}
          className="w-full rounded border border-slate-600 bg-slate-800 px-4 py-2.5 text-sm font-medium text-slate-300 transition hover:border-rose-500 hover:bg-slate-700 hover:text-rose-300"
        >
          ⊘ Cancel Dispatch (False Alarm)
        </button>

        {/* Cancel dialog */}
        {showCancelDialog && (
          <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60">
            <div className="w-96 rounded-lg border border-slate-700 bg-slate-900 p-6 shadow-xl">
              <h3 className="mb-3 text-lg font-semibold text-slate-100">
                Cancel Auto-Dispatch?
              </h3>
              <p className="mb-4 text-sm text-slate-400">
                This will stop the drone from dispatching. Please provide a reason:
              </p>
              <textarea
                placeholder="Reason for cancellation..."
                value={cancelReason}
                onChange={(e) => setCancelReason(e.target.value)}
                className="mb-4 w-full rounded border border-slate-600 bg-slate-800 px-3 py-2 text-sm text-slate-200 placeholder-slate-500 focus:border-sky-500 focus:outline-none"
                rows={3}
                autoFocus
              />
              <div className="flex gap-2">
                <button
                  onClick={() => {
                    onCancel(rescue.id, cancelReason || "No reason provided");
                    setShowCancelDialog(false);
                    setCancelReason("");
                  }}
                  className="flex-1 rounded bg-rose-600 px-4 py-2 text-sm font-medium text-white hover:bg-rose-500"
                >
                  Confirm Cancel
                </button>
                <button
                  onClick={() => {
                    setShowCancelDialog(false);
                    setCancelReason("");
                  }}
                  className="flex-1 rounded border border-slate-600 px-4 py-2 text-sm text-slate-300 hover:bg-slate-800"
                >
                  Keep Active
                </button>
              </div>
            </div>
          </div>
        )}
      </div>
    );
  }

  // Drone arrived - awaiting lifeguard confirmation
  if (rescue.status === "arrived") {
    return (
      <div className="space-y-3 rounded-lg border border-cyan-400/30 bg-cyan-900/10 p-4">
        <div className="flex items-center gap-2 text-cyan-300">
          <svg className="h-5 w-5" fill="currentColor" viewBox="0 0 20 20">
            <path
              fillRule="evenodd"
              d="M5.05 4.05a7 7 0 119.9 9.9L10 18.9l-4.95-4.95a7 7 0 010-9.9zM10 11a2 2 0 100-4 2 2 0 000 4z"
              clipRule="evenodd"
            />
          </svg>
          <span className="font-semibold">Drone Arrived at Location</span>
        </div>

        <p className="text-sm text-slate-300">
          Drone deployed flotation device. Confirm when lifeguard retrieves person:
        </p>

        <button
          onClick={() => onConfirmSuccess(rescue.id)}
          className="w-full rounded bg-emerald-600 px-4 py-2 text-sm font-medium text-white transition hover:bg-emerald-500"
        >
          ✓ Confirm Person Rescued
        </button>
      </div>
    );
  }

  // Other statuses - just show info
  return (
    <div className="rounded-lg border border-slate-700 bg-slate-900/50 p-4">
      <p className="text-sm text-slate-400">
        {rescue.dispatchMethod && (
          <span className="block mb-2">
            Method:{" "}
            <strong className="text-slate-200 capitalize">
              {rescue.dispatchMethod}
            </strong>
          </span>
        )}
        {rescue.notes && (
          <span className="block text-slate-300">
            Notes: <em>{rescue.notes}</em>
          </span>
        )}
      </p>
    </div>
  );
}