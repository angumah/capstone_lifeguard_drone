import {
  GoogleMap,
  MarkerF,
  CircleF,
  PolylineF,
} from "@react-google-maps/api";
import droneIcon from "../../assets/drone.png";
import {
  forwardRef,
  useEffect,
  useImperativeHandle,
  useRef,
  useState,
} from "react";
import type { Rescue } from "../../types";

export type RescueMapHandle = {
  focusRescue: (rescue: Rescue) => void;
};

type Props = {
  rescues: Rescue[];
  staleRescues: Set<string>;
};

export const RescueMap = forwardRef<RescueMapHandle, Props>(
  ({ rescues, staleRescues }, ref) => {
    const mapRef = useRef<google.maps.Map | null>(null);

    // Center of map (user location or fallback)
    const [center, setCenter] = useState<{ lat: number; lng: number } | null>(
      null
    );

    // Track drone positions and paths per rescue
    const [dronePaths, setDronePaths] = useState<
      Record<string, { lat: number; lng: number }[]>
    >({});

    // Track temporary rescue being viewed from history
    const [tempRescue, setTempRescue] = useState<Rescue | null>(null);

    /** ------------------------------
     * EFFECT 1 – Determine map center
     * ------------------------------ */
    useEffect(() => {
      if (!navigator.geolocation) {
        setCenter({ lat: 42.3601, lng: -71.0589 });
        return;
      }

      navigator.geolocation.getCurrentPosition(
        (pos) =>
          setCenter({
            lat: pos.coords.latitude,
            lng: pos.coords.longitude,
          }),
        () => {
          setCenter({ lat: 42.3601, lng: -71.0589 });
        },
        { enableHighAccuracy: true }
      );
    }, []);

    /** ------------------------------
     * EFFECT 2 – Update drone paths for active rescues
     * ------------------------------ */
    useEffect(() => {
      if (rescues.length === 0) {
        // Clear all paths when no active rescues
        setDronePaths({});
        return;
      }

      setDronePaths((prevPaths) => {
        const newPaths = { ...prevPaths };

        // Remove paths for rescues that are no longer active
        const activeIds = new Set(rescues.map((r) => r.id));
        Object.keys(newPaths).forEach((id) => {
          if (!activeIds.has(id)) {
            delete newPaths[id];
          }
        });

        // Update paths for active rescues
        rescues.forEach((r) => {
          const nextPos = { lat: r.droneLat, lng: r.droneLon };
          const currentPath = newPaths[r.id] || [];
          const lastPos = currentPath[currentPath.length - 1];

          // Only add if position changed
          if (
            !lastPos ||
            lastPos.lat !== nextPos.lat ||
            lastPos.lng !== nextPos.lng
          ) {
            newPaths[r.id] = [...currentPath, nextPos];
          }
        });

        return newPaths;
      });
    }, [rescues]);

    /** ------------------------------
     * EFFECT 3 – Clear temporary rescue after 5 seconds
     * ------------------------------ */
    useEffect(() => {
      if (!tempRescue) return;

      const timeout = setTimeout(() => {
        setTempRescue(null);
      }, 5000);

      return () => clearTimeout(timeout);
    }, [tempRescue]);

    /** ------------------------------
     * IMPERATIVE HANDLE – Focus on a rescue
     * ------------------------------ */
    useImperativeHandle(ref, () => ({
      focusRescue(rescue: Rescue) {
        if (!mapRef.current) return;

        const bounds = new google.maps.LatLngBounds();
        bounds.extend({ lat: rescue.personLat, lng: rescue.personLon });
        bounds.extend({ lat: rescue.droneLat, lng: rescue.droneLon });
        mapRef.current.fitBounds(bounds, 140);

        // If it's a completed rescue (not in active list), show temporarily
        const isActive = rescues.some((r) => r.id === rescue.id);
        if (!isActive) {
          setTempRescue(rescue);
        }
      },
    }));

    const handleLoad = (map: google.maps.Map) => {
      mapRef.current = map;
    };

    const DRONE_SIZE = 24;

    return (
      <div className="h-full w-full bg-slate-900/40">
        {!center ? (
          <div className="flex h-full w-full items-center justify-center text-slate-400">
            Getting location…
          </div>
        ) : (
          <GoogleMap
            mapContainerClassName="h-full w-full"
            center={center}
            zoom={14}
            onLoad={handleLoad}
            options={{
              disableDefaultUI: false,
              clickableIcons: false,
              streetViewControl: false,
            }}
          >
            {/* Render active rescues */}
            {rescues.map((r) => {
              const path = dronePaths[r.id] || [];
              const isStale = staleRescues.has(r.id);

              return (
                <div key={r.id}>
                  {/* Person marker - pulse if stale */}
                  <MarkerF
                    position={{ lat: r.personLat, lng: r.personLon }}
                    icon={{
                      path: google.maps.SymbolPath.CIRCLE,
                      scale: isStale ? 10 : 8,
                      fillColor: isStale ? "#ef4444" : "#f97316",
                      fillOpacity: isStale ? 0.8 : 1,
                      strokeColor: "#020617",
                      strokeWeight: 2,
                    }}
                    animation={isStale ? google.maps.Animation.BOUNCE : undefined}
                  />

                  {/* Accuracy circle - red if stale */}
                  <CircleF
                    center={{ lat: r.personLat, lng: r.personLon }}
                    radius={r.personAccuracyM}
                    options={{
                      fillColor: isStale ? "#ef4444" : "#38bdf8",
                      fillOpacity: isStale ? 0.2 : 0.15,
                      strokeColor: isStale ? "#dc2626" : "#0284c7",
                      strokeOpacity: isStale ? 0.7 : 0.5,
                      strokeWeight: isStale ? 2 : 1.3,
                    }}
                  />

                  {/* Drone path - dashed if stale */}
                  {path.length > 1 && (
                    <PolylineF
                      path={path}
                      options={{
                        strokeColor: isStale ? "#ef4444" : "#38bdf8",
                        strokeOpacity: isStale ? 0.6 : 0.85,
                        strokeWeight: 3,
                      }}
                    />
                  )}

                  {/* Drone marker - dimmed if stale */}
                  <MarkerF
                    position={{ lat: r.droneLat, lng: r.droneLon }}
                    opacity={isStale ? 0.5 : 1}
                    icon={{
                      url: droneIcon,
                      scaledSize: new google.maps.Size(DRONE_SIZE, DRONE_SIZE),
                      anchor: new google.maps.Point(
                        DRONE_SIZE / 2,
                        DRONE_SIZE / 2
                      ),
                    }}
                  />
                </div>
              );
            })}

            {/* Render temporary historical rescue */}
            {tempRescue && (
              <>
                {/* Person marker (dimmed) */}
                <MarkerF
                  position={{ lat: tempRescue.personLat, lng: tempRescue.personLon }}
                  icon={{
                    path: google.maps.SymbolPath.CIRCLE,
                    scale: 8,
                    fillColor: tempRescue.status === "success" ? "#10b981" : "#ef4444",
                    fillOpacity: 0.6,
                    strokeColor: "#020617",
                    strokeWeight: 2,
                  }}
                />

                {/* Accuracy circle (dimmed) */}
                <CircleF
                  center={{ lat: tempRescue.personLat, lng: tempRescue.personLon }}
                  radius={tempRescue.personAccuracyM}
                  options={{
                    fillColor: tempRescue.status === "success" ? "#10b981" : "#ef4444",
                    fillOpacity: 0.1,
                    strokeColor: tempRescue.status === "success" ? "#059669" : "#dc2626",
                    strokeOpacity: 0.4,
                    strokeWeight: 1.3,
                  }}
                />

                {/* Drone marker (dimmed) */}
                <MarkerF
                  position={{ lat: tempRescue.droneLat, lng: tempRescue.droneLon }}
                  opacity={0.6}
                  icon={{
                    url: droneIcon,
                    scaledSize: new google.maps.Size(DRONE_SIZE, DRONE_SIZE),
                    anchor: new google.maps.Point(
                      DRONE_SIZE / 2,
                      DRONE_SIZE / 2
                    ),
                  }}
                />
              </>
            )}
          </GoogleMap>
        )}
      </div>
    );
  }
);