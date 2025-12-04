import type { RescueStatus } from "../../types/rescue";

export function StatusBadge({ status }: { status: RescueStatus }) {
  const variants: Record<
    RescueStatus,
    { bg: string; text: string; border: string; label: string }
  > = {
    pending: {
      bg: "bg-amber-500/15",
      text: "text-amber-300",
      border: "border-amber-400/30",
      label: "⏳ Awaiting Decision",
    },
    manual_dispatch: {
      bg: "bg-purple-500/15",
      text: "text-purple-300",
      border: "border-purple-400/30",
      label: "🏊 Manual Dispatch",
    },
    drone_dispatched: {
      bg: "bg-blue-500/15",
      text: "text-blue-300",
      border: "border-blue-400/30",
      label: "🚁 Drone Dispatched",
    },
    in_progress: {
      bg: "bg-sky-500/15",
      text: "text-sky-300",
      border: "border-sky-400/30",
      label: "✈️ En Route",
    },
    arrived: {
      bg: "bg-cyan-500/15",
      text: "text-cyan-300",
      border: "border-cyan-400/30",
      label: "📍 Arrived",
    },
    success: {
      bg: "bg-emerald-500/15",
      text: "text-emerald-300",
      border: "border-emerald-400/30",
      label: "✓ Success",
    },
    fail: {
      bg: "bg-rose-500/15",
      text: "text-rose-300",
      border: "border-rose-400/30",
      label: "✗ Fail",
    },
    cancelled: {
      bg: "bg-slate-500/15",
      text: "text-slate-400",
      border: "border-slate-500/30",
      label: "⊘ Cancelled",
    },
  };

  const v = variants[status] ?? variants["pending"];

  return (
    <span
      className={`inline-flex items-center gap-1 px-2 py-[2px] rounded-md text-xs font-medium border ${v.bg} ${v.text} ${v.border}`}
    >
      {v.label}
    </span>
  );
}