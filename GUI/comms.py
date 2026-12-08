import queue
import socket
import threading
import console
import struct

#Braden Kubichek

# TCP connection to the Wi-Fi UART bridge
HOST = "192.168.1.1"
PORT = 288

# Sensor order in the movement flags
SENSOR_NAMES = [ "RightBump", "LeftBump", "BRCliff", "FRCliff", "FLCliff", "BLCliff",]

sock = None
rx = queue.Queue()
handler = None
objectHandler = None
moveHandler = None
headingHandler = None


def setReceiveHandler(func):
    global handler
    handler = func


def setObjectHandler(func):
    global objectHandler
    objectHandler = func


def setMoveHandler(func):
    global moveHandler
    moveHandler = func


def setHeadingHandler(func):
    global headingHandler
    headingHandler = func


def commsInit(root):
    global sock

    try:
        sock = socket.create_connection((HOST, PORT), timeout=3)
        sock.settimeout(None)
    except OSError as exc:
        console.logInfo(f"Could not connect: {exc}")
        return

    threading.Thread(target=reader, daemon=True).start()
    poll(root)


def readExact(file_obj, count):
    data = file_obj.read(count)
    if len(data) < count:
        raise EOFError
    return data


def reader():
    file_obj = sock.makefile("rb")

    try:
        while True:
            first = readExact(file_obj, 1)

            if first in (b"\n", b"\r"):
                continue

            # Firmware sends 'H' followed by exactly four binary float bytes.
            if first == b"H":
                heading, = struct.unpack("<f", readExact(file_obj, 4))
                rx.put(("heading", heading))

            elif first == b"O":
                count = readExact(file_obj, 1)[0]
                readExact(file_obj, 1)  # separator

                objects = []
                for _ in range(count):
                    distance, angle, width = struct.unpack(
                        "<fBf", readExact(file_obj, 9)
                    )
                    readExact(file_obj, 1)  # separator
                    objects.append((distance, angle, width))

                rx.put(("objects", objects))

            elif first == b"k":
                rx.put(("move", (True, 0.0, 0)))

            elif first == b"l":
                # 'l' plus 4-byte distance and 2-byte sensor flags
                distance, flags = struct.unpack("<fH", readExact(file_obj, 6))
                rx.put(("move", (False, distance, flags)))

            else:
                rest = file_obj.readline()
                line = (first + rest).decode(errors="ignore").strip()
                rx.put(("line", line))

    except (EOFError, OSError):
        rx.put(("line", "Connection lost"))


def poll(root):
    while not rx.empty():
        kind, data = rx.get()

        try:
            if kind == "heading":
                console.logRecieved(f"Heading: {data:.1f}°")
                if headingHandler is not None:
                    headingHandler(data)

            elif kind == "objects":
                console.logRecieved(f"O: {len(data)} object(s)")
                for distance, angle, width in data:
                    console.logRecieved(
                        f" {distance:.2f} m at {angle} deg, "
                        f"{100 * width:.2f} cm wide"
                    )
                if objectHandler is not None:
                    objectHandler(data)

            elif kind == "move":
                ok, distance, flags = data

                if ok:
                    console.logRecieved("k: move OK")
                else:
                    hit = [
                        name
                        for i, name in enumerate(SENSOR_NAMES)
                        if (flags >> i) & 1
                    ]
                    console.logRecieved(
                        f"l: blocked after {distance:.2f} m "
                        f"({', '.join(hit) or 'no sensor'})"
                    )

                if moveHandler is not None:
                    moveHandler(ok, distance, flags)

            else:
                console.logRecieved(data)
                if handler is not None:
                    handler(data)

        except Exception as exc:
            console.logInfo(f"Handler error: {exc}")

    root.after(50, poll, root)


def sendChar(char):
    if sock is None:
        return

    sock.sendall(char.encode())
    console.logSent(char)
