import { useState } from "react";
import type { Rescue } from "../../types/rescue";

type Props = {
  rescue: Rescue;
  onDispatchDrone: (rescueId: string, lifeguardId: string) => void;
  onManualDispatch: (rescueId: string, lifeguardId: string) => void;
  onCancel: (rescueId: string, reason: string) => void;
  onConfirmArrival: (rescueId: string) => void;
  onConfirmSuccess: (rescueId: string) => void;
};

export function LifeguardDecisionPanel({
  rescue,
  onDispatchDrone,
  onManualDispatch,
  onCancel,
  onConfirmArrival,
  onConfirmSuccess,
}: Props) {
  const [lifeguardId, setLifeguardId] = useState("");
  const [showCancelDialog, setShowCancelDialog] = useState(false);
  const [cancelReason, setCancelReason] = useState("");

  // Pending status - lifeguard needs to decide
  if (rescue.status === "pending") {
    return (
      <div className="space-y-3 rounded-lg border border-amber-400/30 bg-amber-900/10 p-4">
        <div className="flex items-center gap-2 text-amber-300">
          <svg className="h-5 w-5 animate-pulse" fill="currentColor" viewBox="0 0 20 20">
            <path
              fillRule="evenodd"
              d="M10 18a8 8 0 100-16 8 8 0 000 16zm1-12a1 1 0 10-2 0v4a1 1 0 00.293.707l2.828 2.829a1 1 0 101.415-1.415L11 9.586V6z"
              clipRule="evenodd"
            />
          </svg>
          <span className="font-semibold">Decision Required</span>
        </div>

        <p className="text-sm text-slate-300">
          Alert received from wearable. Choose dispatch method:
        </p>

        {/* Lifeguard ID input */}
        <input
          type="text"
          placeholder="Your Lifeguard ID"
          value={lifeguardId}
          onChange={(e) => setLifeguardId(e.target.value)}
          className="w-full rounded border border-slate-600 bg-slate-800 px-3 py-2 text-sm text-slate-200 placeholder-slate-500 focus:border-sky-500 focus:outline-none"
        />

        {/* Dispatch buttons */}
        <div className="grid grid-cols-2 gap-2">
          <button
            onClick={() => {
              if (!lifeguardId.trim()) {
                alert("Please enter your Lifeguard ID");
                return;
              }
              onDispatchDrone(rescue.id, lifeguardId);
            }}
            className="flex items-center justify-center gap-2 rounded bg-sky-600 px-4 py-2 text-sm font-medium text-white transition hover:bg-sky-500"
          >
            <svg className="h-4 w-4" fill="currentColor" viewBox="0 0 20 20">
              <path d="M10 2a6 6 0 00-6 6v3.586l-.707.707A1 1 0 004 14h12a1 1 0 00.707-1.707L16 11.586V8a6 6 0 00-6-6z" />
            </svg>
            Dispatch Drone
          </button>

          <button
            onClick={() => {
              if (!lifeguardId.trim()) {
                alert("Please enter your Lifeguard ID");
                return;
              }
              onManualDispatch(rescue.id, lifeguardId);
            }}
            className="flex items-center justify-center gap-2 rounded bg-purple-600 px-4 py-2 text-sm font-medium text-white transition hover:bg-purple-500"
          >
            <svg className="h-4 w-4" fill="currentColor" viewBox="0 0 20 20">
              <path d="M9 6a3 3 0 11-6 0 3 3 0 016 0zM17 6a3 3 0 11-6 0 3 3 0 016 0zM12.93 17c.046-.327.07-.66.07-1a6.97 6.97 0 00-1.5-4.33A5 5 0 0119 16v1h-6.07zM6 11a5 5 0 015 5v1H1v-1a5 5 0 015-5z" />
            </svg>
            Go Manually
          </button>
        </div>

        {/* Cancel button */}
        <button
          onClick={() => setShowCancelDialog(true)}
          className="w-full rounded border border-slate-600 bg-slate-800 px-4 py-2 text-sm text-slate-300 transition hover:border-rose-500 hover:bg-slate-700"
        >
          Cancel (False Alarm)
        </button>

        {/* Cancel dialog */}
        {showCancelDialog && (
          <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60">
            <div className="w-96 rounded-lg border border-slate-700 bg-slate-900 p-6 shadow-xl">
              <h3 className="mb-3 text-lg font-semibold text-slate-100">
                Cancel Rescue?
              </h3>
              <textarea
                placeholder="Reason for cancellation..."
                value={cancelReason}
                onChange={(e) => setCancelReason(e.target.value)}
                className="mb-4 w-full rounded border border-slate-600 bg-slate-800 px-3 py-2 text-sm text-slate-200 placeholder-slate-500"
                rows={3}
              />
              <div className="flex gap-2">
                <button
                  onClick={() => {
                    onCancel(rescue.id, cancelReason);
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
          <span className="font-semibold">Drone Arrived</span>
        </div>

        <p className="text-sm text-slate-300">
          Drone at location. Confirm when lifeguard has retrieved person:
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

  // Manual dispatch - awaiting confirmation
  if (rescue.status === "manual_dispatch") {
    return (
      <div className="space-y-3 rounded-lg border border-purple-400/30 bg-purple-900/10 p-4">
        <div className="flex items-center gap-2 text-purple-300">
          <svg className="h-5 w-5" fill="currentColor" viewBox="0 0 20 20">
            <path d="M9 6a3 3 0 11-6 0 3 3 0 016 0zM17 6a3 3 0 11-6 0 3 3 0 016 0zM12.93 17c.046-.327.07-.66.07-1a6.97 6.97 0 00-1.5-4.33A5 5 0 0119 16v1h-6.07zM6 11a5 5 0 015 5v1H1v-1a5 5 0 015-5z" />
          </svg>
          <span className="font-semibold">Lifeguard Dispatched</span>
        </div>

        <p className="text-sm text-slate-300">
          Lifeguard {rescue.lifeguardId} en route manually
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
        {rescue.lifeguardId && (
          <span className="block mb-2">
            Handled by: <strong className="text-slate-200">{rescue.lifeguardId}</strong>
          </span>
        )}
        {rescue.dispatchMethod && (
          <span className="block">
            Method: <strong className="text-slate-200 capitalize">{rescue.dispatchMethod}</strong>
          </span>
        )}
      </p>
    </div>
  );
}