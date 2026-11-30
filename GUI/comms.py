import queue
import socket
import threading
import console
import struct

#Handles communication with the bot, with 2 threads and and queue

#Server host and port "127.0.0.1" & 65432
HOST = "127.0.0.1"
PORT = 65432

#Sensor order in packet order
SENSOR_NAMES = ["RightBump", "LeftBump", "BRCliff", "FRCliff", "FLCliff", "BLCliff"]

sock = None
rx = queue.Queue()
handler = None
objectHandler = None
moveHandler = None

#Handlers are created to skip circular imports
#Binds functions from other files
def setReceiveHandler(func):
    global handler
    handler = func

def setObjectHandler(func):
    global objectHandler
    objectHandler = func

def setMoveHandler(func):
    global moveHandler
    moveHandler = func

#Creates a connection with the server or bot
#Starts the poll on success
def commsInit(root):
    global sock
    try:
        sock = socket.create_connection((HOST, PORT), timeout = 3)
        sock.settimeout(None)
    except OSError as exc:
        console.logInfo(f"Could not connect: {exc}")
        return
    threading.Thread(target = reader, daemon = True).start()
    poll(root)

#Reads n bytes, if less than that is read connection closed
def readExact(f, n):
    data = f.read(n)
    if len(data) < n:
        raise EOFError
    return data

#Runs on a thread and decodes what is recieved
def reader():
    f = sock.makefile("rb")
    try:
        while True:
            first = readExact(f, 1)
            if first in (b"\n", b"\r"):
                continue
            if first == b"O":
                count = readExact(f, 1)[0]
                readExact(f, 1)
                objects = []
                for i in range(count):
                    dist, angle, width = struct.unpack("<fBf", readExact(f, 9))
                    readExact(f, 1)
                    objects.append((dist, angle, width))
                rx.put(("objects", objects))
            elif first == b"k":
                rx.put(("move", (True, 0.0, 0)))
            elif first == b"l":
                distance, flags = struct.unpack("<fH", readExact(f,6))
                rx.put(("move", (False, distance, flags)))
            else:
                rest = f.readline()
                rx.put(("line", (first + rest).decode(errors = "ignore").strip()))
    except (EOFError, OSError):
        rx.put(("line", "Connection lost"))


#Runs on a thread every 50 ms, rescheduling itself
#and starting whatever functio needs to be called
#Kind "Objects, move, or line"
#payload objects: distance m, angles deg, and width m list
#payload move: ok, distance, flags
def poll(root):
    while not rx.empty():
        kind, data = rx.get()
        try:
            if kind == "objects":
                console.logRecieved(f"O: {len(data)} object(s)")
                for dist, angle, width in data:
                    console.logRecieved(f" {dist:.2f} m at {angle} deg, {100 * width:.2f} cm wide")
                if objectHandler is not None:
                    objectHandler(data)
            elif kind == "move":
                ok, distance, flags = data
                if ok:
                    console.logRecieved("k: move OK")
                else:
                    hit = [n for i, n in enumerate(SENSOR_NAMES) if flags >> i & 1]
                    console.logRecieved(f"l: blocked after {distance:.2f} m ({', '.join(hit) or 'no sensor'})")
                if moveHandler is not None:
                    moveHandler(ok, distance, flags)
            else:
                console.logRecieved(data)
                if handler is not None:
                    handler(data)
        except Exception as exc:
            console.logInfo(f"Handler error: {exc}")
    root.after(50, poll, root)

#Sends a char to the bot and logs it
#Called from buttons
def sendChar(char):
    if sock is None:
        return
    sock.sendall(char.encode())
    console.logSent(f"{char}")