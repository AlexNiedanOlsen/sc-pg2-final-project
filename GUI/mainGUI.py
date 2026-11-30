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

root = tk.Tk()
root.title("CyBot")

#let graph resize with window
root.columnconfigure(0, weight = 0)
root.columnconfigure(1, weight = 1)
root.columnconfigure(2, weight = 0)
root.rowconfigure(0, weight = 1)
root.rowconfigure(1, weight = 1)

#Buttons
control_frame = tk.Frame(root)
control_frame.grid(row = 1, column = 0, sticky = "n", padx = 10, pady = 10)
buttons.buttonInit(control_frame).grid(row = 1, column = 0)

#Keys
buttons.keyInit(root)

#Map
map_frame = tk.Frame(root)
map_frame.grid(row = 0, column = 1, rowspan = 2, sticky = "nsew")
mapView.mapInit(map_frame).pack(fill = "both", expand = True)

#Graph
graph_frame = tk.Frame(root)
graph_frame.grid(row=0, column=2, sticky="nsew")
scanPlotter.scanGraphInit(graph_frame).grid(row=0, column=0, sticky="nsew")

#Console
console_frame = tk.Frame(root)
console_frame.grid(row = 0, column = 0, sticky = "nsew")
console_frame.columnconfigure(0, weight = 1)
console_frame.columnconfigure(0, weight = 1)
console.consoleInit(console_frame).grid(row = 0, column = 0, sticky = "nsew")

#Sensor Display
sensorDisplay.sensorInit(root).grid(row = 1, column = 2, padx = 10, pady = 10)

scanning = False

#Handles scan info from bot, X Starts and Z ends
def handleLine(line):
    global scanning
    if line == "X":
        scanning = True
        scanPlotter.start_scan()
    elif line == "Z":
        scanning = False
    elif scanning:
        scanPlotter.add_point(float(line) / 100)

#Turns each sensor on if they were triggered
def showSensors(flags):
    for i, name in enumerate(comms.SENSOR_NAMES):
        sensorDisplay.setSensor(name, bool(flags >> i & 1))

#Handles a forward move, upon success calls show sensors with each off
def handleMove(ok, distance, flags):
    if ok:
        botState.moveSucceeded()
    else:
        cx, cy, heading = botState.contactPose(distance)
        objectView.addBump(cx, cy, heading, flags & 1, flags & 2)
        for i, name in enumerate(comms.SENSOR_NAMES):
            if i >= 2 and flags >> i & 1:
                cliffView.addCliff(cx, cy, heading, name)
        botState.moveBlocked(distance)
    showSensors(flags)

# Comms
comms.setMoveHandler(handleMove)
comms.setReceiveHandler(handleLine)
comms.setObjectHandler(objectView.addDetected)
comms.commsInit(root)

mapView.drawBot(0, 0, 90)

root.mainloop()


#W .1 meters
#w .05 meters
#L 30 degrees
#l 15 degrees
# add standardized move bytes


#Add only one button at a time logic
#Block inputs when confirming or denying objects