export type Rescue = {
  id: string;
  personLat: number;
  personLon: number;
  personAccuracyM: number;
  droneLat: number;
  droneLon: number;
  droneEtaSec?: number;
  status: "pending" | "in_progress" | "success" | "fail";
  updatedAt: string; // or Date if you parse
};
