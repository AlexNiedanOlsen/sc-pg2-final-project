import mapView

#Draws the trail behind the bot
#Braden Kubichek

points = []

#adds the point to the list and redraws
def addPoint(x, y):
    points.append((x, y))
    drawAll()

#draws each point, and if 2 or more exist 
#draws a line between them in ascending order
def drawAll():
    mapView.canvas.delete("trail")
    if len(points) < 2:
        return
    flat = []
    for x, y in points:
        cx, cy, _ = mapView.toPixels(x, y)
        flat += [cx, cy]
    mapView.canvas.create_line(*flat, fill = "#2e9e5b", width = 2, tags = "trail")
    mapView.canvas.tag_lower("trail")

mapView.redrawCallbacks.append(drawAll)
