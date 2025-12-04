export type RescueStatus =
  | "pending"           // Alert received, awaiting lifeguard decision
  | "manual_dispatch"   // Lifeguard going manually
  | "drone_dispatched"  // Drone approved for dispatch
  | "in_progress"       // Drone traveling
  | "arrived"           // Drone at location
  | "success"           // Person rescued
  | "fail"              // Rescue failed
  | "cancelled";        // False alarm

export type Rescue = {
  id: string;
  
  // Person location
  personLat: number;
  personLon: number;
  personAccuracyM: number;
  
  // Drone location
  droneLat: number;
  droneLon: number;
  droneEtaSec?: number;
  
  // Status
  status: RescueStatus;
  
  // Timestamps
  detectedAt: string;       // When wearable detected submersion
  updatedAt: string;        // Last update
  dispatchedAt?: string;    // When lifeguard made decision
  arrivedAt?: string;       // When drone arrived
  completedAt?: string;     // When finished
  
  // Metadata
  lifeguardId?: string;     // Who's handling this
  dispatchMethod?: string;  // "drone" or "manual"
  notes?: string;           // Operator notes
};