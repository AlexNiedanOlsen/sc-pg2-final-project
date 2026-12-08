import tkinter as tk

#Draws the sensor hud
#Braden Kubichek

SIZE = 240
IDLE = "#cccccc"
ACTIVE = "red"

canvas = None
sensors = {}

#Setup the sensor image
def sensorInit(parent):
    global canvas
    canvas = tk.Canvas(parent, width = SIZE, height = SIZE, bg = "white",
                       highlightthickness = 1, highlightbackground = "gray")

    canvas.create_oval(40, 40, 200, 200, fill = "#eeeeee", outline = "black")

    layout = {
        "FLCliff" : (90, 55),
        "FRCliff" : (150, 55),
        "BLCliff" : (52, 90),
        "BRCliff" : (188, 90),
        "LeftBump" : (95, 100),
        "RightBump" : (145, 100)
    }
    radius = 16
    for name, (x, y) in layout.items():
        if name == "LeftBump":
            radius = 22
        sensors[name] = canvas.create_oval(x - radius, y - radius, x + radius, y + radius,
                                        fill = IDLE, outline = "black")
        canvas.create_text(x, y, text = name, font = ("Helvetica", 6), fill = "black")

    return canvas

#Sets a sensor to on or off
def setSensor(name, active):
    canvas.itemconfig(sensors[name], fill = ACTIVE if active else IDLE)

#clears every sensor
def clearSensors():
    for name in sensors:
        canvas.itemconfig(sensors[name], fill = IDLE)
