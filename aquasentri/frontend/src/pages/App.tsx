import { useRef, useState } from "react";
import { LoadScript } from "@react-google-maps/api";
import { useRescues } from "../hooks/useRescues";
import { RescueMap, type RescueMapHandle } from "../components/map/RescueMap";
import { RescueSidebar } from "../components/sidebar/RescueSidebar";
import type { Rescue } from "../types";

export default function App() {
  const { rescues, staleRescues } = useRescues();
  const mapRef = useRef<RescueMapHandle | null>(null);
  const [isSidebarOpen, setIsSidebarOpen] = useState(false);

  const handleFocusRescue = (rescue: Rescue) => {
    mapRef.current?.focusRescue(rescue);
  };

  return (
    <div className="flex h-screen w-screen flex-col bg-slate-950 text-slate-50">
      {/* Top bar */}
      <header className="flex items-center justify-between border-b border-slate-800 bg-slate-950/95 px-4 py-3">
        <div className="flex items-center gap-2">
          <span className="h-2 w-2 rounded-full bg-emerald-400 animate-pulse" />
          <span className="text-sm font-semibold uppercase tracking-widest text-slate-200">
            AquaSentri • Live
          </span>
        </div>

        {/* Mobile menu button */}
        <button
          type="button"
          className="inline-flex items-center justify-center rounded-md border border-slate-700 bg-slate-900 px-2 py-1 text-xs font-medium text-slate-200 shadow-sm hover:border-sky-400/70 hover:bg-slate-800 md:hidden"
          onClick={() => setIsSidebarOpen(true)}
        >
          Menu
        </button>
      </header>

      {/* Map + sidebar layout */}
      <LoadScript googleMapsApiKey={import.meta.env.VITE_GOOGLE_MAPS_API_KEY}>
        <div className="flex flex-1 overflow-hidden">
          {/* Map column */}
          <main className="flex-1 overflow-hidden">
            <RescueMap rescues={rescues} staleRescues={staleRescues} ref={mapRef} />
          </main>

          {/* Desktop sidebar */}
          <aside className="hidden h-full w-80 border-l border-slate-800 bg-slate-950 md:block">
            <RescueSidebar rescues={rescues} staleRescues={staleRescues} onFocus={handleFocusRescue} />
          </aside>

          {/* Mobile sidebar drawer */}
          {isSidebarOpen && (
            <div className="fixed inset-0 z-40 flex md:hidden">
              {/* Backdrop */}
              <button
                type="button"
                className="flex-1 bg-black/40"
                aria-label="Close sidebar"
                onClick={() => setIsSidebarOpen(false)}
              />

              {/* Drawer panel */}
              <div className="w-72 max-w-full border-l border-slate-800 bg-slate-950 shadow-xl animate-slide-in-right">
                <div className="flex items-center justify-between border-b border-slate-800 px-4 py-3">
                  <h2 className="text-sm font-semibold text-slate-100">
                    Active Rescues
                  </h2>
                  <button
                    type="button"
                    className="text-xs text-slate-400 hover:text-slate-100"
                    onClick={() => setIsSidebarOpen(false)}
                  >
                    Close
                  </button>
                </div>
                <RescueSidebar
                  rescues={rescues}
                  staleRescues={staleRescues}
                  onFocus={(r) => {
                    handleFocusRescue(r);
                    setIsSidebarOpen(false);
                  }}
                  hideHeader
                />
              </div>
            </div>
          )}
        </div>
      </LoadScript>
    </div>
  );
}