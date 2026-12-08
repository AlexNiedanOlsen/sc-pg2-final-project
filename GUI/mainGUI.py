import tkinter as tk

import scanPlotter
import buttons
import mapView
import console
import sensorDisplay
import comms
import botState
import objectView
import cliffView

#Braden Kubichek


root = tk.Tk()
root.title("CyBot")

# Let the graph and map resize with the window.
root.columnconfigure(0, weight=0)
root.columnconfigure(1, weight=1)
root.columnconfigure(2, weight=0)
root.rowconfigure(0, weight=1)
root.rowconfigure(1, weight=1)

# Buttons
control_frame = tk.Frame(root)
control_frame.grid(row=1, column=0, sticky="n", padx=10, pady=10)
buttons.buttonInit(control_frame).grid(row=1, column=0)

# Keyboard bindings
buttons.keyInit(root)

# Map
map_frame = tk.Frame(root)
map_frame.grid(row=0, column=1, rowspan=2, sticky="nsew")
mapView.mapInit(map_frame).pack(fill="both", expand=True)

# Scan graph
graph_frame = tk.Frame(root)
graph_frame.grid(row=0, column=2, sticky="nsew")
scanPlotter.scanGraphInit(graph_frame).grid(row=0, column=0, sticky="nsew")

# Console
console_frame = tk.Frame(root)
console_frame.grid(row=0, column=0, sticky="nsew")
console_frame.columnconfigure(0, weight=1)
console.consoleInit(console_frame).grid(row=0, column=0, sticky="nsew")

# Sensor display
sensorDisplay.sensorInit(root).grid(
    row=1, column=2, padx=10, pady=10
)

scanning = False


def handleLine(line):
    global scanning

    if line == "X":
        scanning = True
        scanPlotter.start_scan()

    elif line == "Z":
        scanning = False

    elif scanning:
        try:
            scanPlotter.add_point(float(line) / 100.0)
        except ValueError:
            console.logInfo(f"Unexpected scan value: {line}")


def handleHeading(imu_heading):
    # Assumes IMU heading 0° is north and increases clockwise.
    # The GUI uses 90° for north and increases counterclockwise.
    botState.angle = (90.0 - imu_heading) % 360.0
    mapView.drawBot(botState.x, botState.y, botState.angle)


def showSensors(flags):
    for i, name in enumerate(comms.SENSOR_NAMES):
        sensorDisplay.setSensor(name, bool((flags >> i) & 1))


def handleMove(ok, distance, flags):
    if ok:
        botState.moveSucceeded()
    else:
        cx, cy, heading = botState.contactPose(distance)

        objectView.addBump(
            cx,
            cy,
            heading,
            bool(flags & 1),
            bool(flags & 2),
        )

        for i, name in enumerate(comms.SENSOR_NAMES):
            if i >= 2 and ((flags >> i) & 1):
                cliffView.addCliff(cx, cy, heading, name)

        botState.moveBlocked(distance)

    showSensors(flags)


# Connect message handlers
comms.setMoveHandler(handleMove)
comms.setReceiveHandler(handleLine)
comms.setObjectHandler(objectView.addDetected)
comms.setHeadingHandler(handleHeading)
comms.commsInit(root)

mapView.drawBot(0, 0, 90)

root.mainloop()
