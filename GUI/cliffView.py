import math
import mapView

#Creates and stores cliff dots to be drawn
#Braden Kubichek

CLIFF_ANGLES = {
    "BRCliff": 22.5,
    "FRCliff": 67.5,
    "FLCliff": 112.5,
    "BLCliff": 157.5,
}
DOT_RADIUS_PX = 4

dots = []

#Records the dot based on bot position and which sensor
def addCliff(x, y, heading, name):
    a = math.radians(heading + CLIFF_ANGLES[name] - 90)
    dots.append((x + mapView.BOT_RADIUS * math.cos(a),
                 y + mapView.BOT_RADIUS * math.sin(a)))
    drawAll()

#Redraws only the cliff dots, and is connected to mapView's redraw
def drawAll():
    mapView.canvas.delete("cliff")
    for x, y in dots:
        cx, cy, _ = mapView.toPixels(x, y)
        r = DOT_RADIUS_PX
        mapView.canvas.create_oval(cx - r, cy - r, cx + r, cy + r,
                                   fill = "red", outline = "black", tags = "cliff")

mapView.redrawCallbacks.append(drawAll)
