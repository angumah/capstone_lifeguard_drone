import requests
import time

for i in range(5):
    requests.post('http://localhost:5050/api/rescues/update', json={
        'id': 'test-alert-1',
        'personLat': 42.3605,
        'personLon': -71.0595,
        'personAccuracyM': 8.0,
        'droneLat': 42.3570 + (i * 0.001),  # Moving toward person
        'droneLon': -71.0630 + (i * 0.0005),
        'droneEtaSec': 30 - (i * 5),
        'status': 'in_progress'
    })
    time.sleep(2)