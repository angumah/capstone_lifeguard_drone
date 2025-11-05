import comm_link
import time
from machine import Pin, UART

class wearable_comms(comm_link):
    def __init__(self, serial_id):
        super(serial_id)
        self.FIX, self.TX, self.RX, self.PPS = []

    
    def get_gps_coords(self):
        """
        Retrieves last recorded GPS location
        Returns: [Longitude, Latitude, Time, HDOP]
        """
        return
    

    def create_packet(self, data):
        """
        """
        
    def send_packet(self, packet, dest):
        """
        """