export function StatusBadge({ status }: { status: string }) {
  const variants: Record<
    string,
    { bg: string; text: string; border: string; label: string }
  > = {
    pending: {
      bg: "bg-amber-500/15",
      text: "text-amber-300",
      border: "border-amber-400/30",
      label: "Pending",
    },
    in_progress: {
      bg: "bg-sky-500/15",
      text: "text-sky-300",
      border: "border-sky-400/30",
      label: "In Progress",
    },
    success: {
      bg: "bg-emerald-500/15",
      text: "text-emerald-300",
      border: "border-emerald-400/30",
      label: "Success",
    },
    fail: {
      bg: "bg-rose-500/15",
      text: "text-rose-300",
      border: "border-rose-400/30",
      label: "Fail",
    },
  };

  const v = variants[status] ?? variants["pending"];

  return (
    <span
      className={`px-2 py-[2px] rounded-md text-xs font-medium border ${v.bg} ${v.text} ${v.border}`}
    >
      {v.label}
    </span>
  );
}
