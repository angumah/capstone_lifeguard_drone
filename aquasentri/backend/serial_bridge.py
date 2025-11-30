import serial
import serial.tools.list_ports
import json
import requests
import time
import sys

API_URL = "http://localhost:5050/api/rescues/update"
BAUD_RATE = 115200


def find_serial_port():
    """Scan for a USB serial port that looks like a Nucleo/Arduino/RP2040."""

    ports = serial.tools.list_ports.comports()

    if not ports:
        print("⚠️  No serial ports detected.")
        return None

    # Try matching known microcontroller USB strings
    for p in ports:
        desc = (p.description or "").lower()
        mfg = (p.manufacturer or "").lower()
        hwid = (p.hwid or "").lower()

        if any(keyword in desc for keyword in ["nucleo", "stlink", "stm", "usb serial", "cdc", "rp2040"]):
            print(f"🔌 Auto-detected microcontroller at: {p.device}")
            return p.device

        if any(keyword in mfg for keyword in ["stmicroelectronics", "arduino", "raspberry"]):
            print(f"🔌 Auto-detected microcontroller at: {p.device}")
            return p.device

        if "pid" in hwid and ("0483" in hwid or "2341" in hwid):  # STM32 or Arduino VID
            print(f"🔌 Auto-detected by VID/PID at: {p.device}")
            return p.device

    # If we get here, we found ports but none matched recognizably
    print("\n⚠️  Multiple serial ports found, but none matched a known MCU.")
    print("Please choose from the list:")
    for idx, p in enumerate(ports):
        print(f"  {idx}: {p.device}  ({p.description})")

    try:
        selection = int(input("\nSelect a port number: "))
        return ports[selection].device
    except:
        print("❌ Invalid selection.")
        return None


def main():
    print("🔎 Searching for microcontroller...")
    port = find_serial_port()

    if port is None:
        print("❌ No usable serial port found. Exiting.")
        sys.exit(1)

    print(f"🔗 Connecting to {port} ...")

    ser = serial.Serial(port, BAUD_RATE, timeout=1)
    print("✅ Connected. Listening...\n")

    while True:
        try:
            line = ser.readline().decode(errors="ignore").strip()

            if not line:
                continue

            print("📨 RAW:", line)

            try:
                payload = json.loads(line)
            except json.JSONDecodeError:
                print("⚠️  Invalid JSON line skipped.")
                continue

            r = requests.post(API_URL, json=payload)
            print(f"🌐 POST → {r.status_code}")

        except serial.SerialException:
            print("⚠️ Serial port disconnected. Searching again...")
            time.sleep(1.5)
            return main()

        except Exception as e:
            print("❌ Error:", e)
            time.sleep(1)


if __name__ == "__main__":
    main()
