import tkinter as tk
import math

#Handles the drawig to the map
#Braden Kubichek

MAP_START = 600
MAP_METERS = 4
BOT_RADIUS = 0.17
SCANNER_RADIUS = 0.04
SCANNER_OFFSET = 0.11
viewX, viewY = 0.0, 0.0


canvas = None
botPose = None

redrawCallbacks = []

#Creates a map object and keeps it square when resizing window
def mapInit(parent):
    global canvas
    container = tk.Frame(parent, width = MAP_START, height = MAP_START)
    canvas = tk.Canvas(container, width = MAP_START, height = MAP_START, bg = "white",
                       highlightthickness = 1, highlightbackground = "gray")
    canvas.place(relx = 0.5, rely = 0.5, anchor = "center",
                 width = MAP_START, height = MAP_START)

    def keepMapSquare(event):
        side = min(event.width, event.height)
        canvas.place_configure(width = side, height = side)
        canvas.update_idletasks()
        redrawAll()

    container.bind("<Configure>", keepMapSquare)
    return container

#Constant to pixel conversion from meters
def toPixels(x, y):
    side = canvas.winfo_width()
    if side <= 1:
        side = MAP_START
    scale = side / MAP_METERS
    return side / 2 + (x - viewX) * scale, side / 2 - (y - viewY) * scale, scale

#Draws the bot and saves the position to botPose
def drawBot(x, y, angleDeg):
    global botPose
    botPose = (x, y, angleDeg)
    canvas.delete("bot")
    cx, cy, scale = toPixels(x, y)
    r = BOT_RADIUS * scale
    canvas.create_oval(cx - r, cy - r, cx + r, cy + r,
                       fill = "#dddddd", outline = "black", width = 2, tags = "bot")
    a = math.radians(angleDeg)
    dx = cx + SCANNER_OFFSET * scale * math.cos(a)
    dy = cy - SCANNER_OFFSET * scale * math.sin(a)
    dr = SCANNER_RADIUS * scale
    canvas.create_oval(dx - dr, dy - dr, dx + dr, dy + dr,
                       fill = "red", outline = "", tags = "bot")

#Redraws the bot, then calls every redraw function 
#linked in other files
def redrawAll():
    if botPose is not None:
        drawBot(*botPose)
    for callback in redrawCallbacks:
        callback()

#called by recenter, sets x and y then redraws
def setView(x, y):
    global viewX, viewY
    viewX, viewY = x, y
    redrawAll()



#Short object radius 6.5
#cliff dots trace line between closest ones
