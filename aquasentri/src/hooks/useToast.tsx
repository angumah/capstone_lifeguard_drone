import {
  createContext,
  useCallback,
  useContext,
  useState,
  type ReactNode,
} from "react";

export type ToastVariant = "default" | "success" | "destructive" | "info";

export interface ToastOptions {
  title?: string;
  description?: string;
  duration?: number;
  variant?: ToastVariant;
}

interface Toast {
  id: number;
  title?: string;
  description?: string;
  variant: ToastVariant;
}

interface ToastContextValue {
  toasts: Toast[];
  toast: (opts: ToastOptions) => void;
  removeToast: (id: number) => void;
}

const ToastContext = createContext<ToastContextValue | undefined>(undefined);

export function ToastProvider({ children }: { children: ReactNode }) {
  const [toasts, setToasts] = useState<Toast[]>([]);

  const removeToast = useCallback((id: number) => {
    setToasts((prev) => prev.filter((t) => t.id !== id));
  }, []);

  const toast = useCallback(
    (opts: ToastOptions) => {
      const id = Date.now();

      const newToast: Toast = {
        id,
        title: opts.title,
        description: opts.description,
        variant: opts.variant ?? "default",
      };

      setToasts((prev) => [...prev, newToast]);

      // Auto-dismiss
      setTimeout(() => removeToast(id), opts.duration ?? 3500);
    },
    [removeToast]
  );

  return (
    <ToastContext.Provider value={{ toasts, toast, removeToast }}>
      {children}
      <ToastViewport toasts={toasts} onDismiss={removeToast} />
    </ToastContext.Provider>
  );
}

export function useToast() {
  const ctx = useContext(ToastContext);
  if (!ctx) {
    throw new Error("useToast must be used inside <ToastProvider>");
  }
  return ctx;
}

/* Toast Viewport 
*/

function ToastViewport({
  toasts,
  onDismiss,
}: {
  toasts: Toast[];
  onDismiss: (id: number) => void;
}) {
  return (
    <div className="fixed right-4 top-4 z-50 space-y-3">
      {toasts.map((t) => {
        const variantStyles =
          t.variant === "success"
            ? "bg-emerald-600 text-white"
            : t.variant === "destructive"
            ? "bg-rose-600 text-white"
            : t.variant === "info"
            ? "bg-blue-600 text-white"
            : "bg-slate-800 text-slate-200";

        return (
          <div
            key={t.id}
            className={`min-w-[240px] max-w-sm rounded-lg shadow-lg px-4 py-3 flex flex-col ${variantStyles}`}
          >
            <div className="flex justify-between items-center">
              <strong className="font-medium">{t.title}</strong>

              <button
                onClick={() => onDismiss(t.id)}
                className="text-white/70 hover:text-white ml-2"
              >
                ✕
              </button>
            </div>

            {t.description && (
              <p className="text-sm mt-1 opacity-90">{t.description}</p>
            )}
          </div>
        );
      })}
    </div>
  );
}
