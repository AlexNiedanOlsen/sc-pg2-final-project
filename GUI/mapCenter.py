import botState
import cliffView
import mapView
import objectView
import trailView

#Handles Q press to recenter the map by listing all 
#Braden Kubichek

#x and y and going into the middle of the min and max
def recenter():
    xs, ys = [], []

    for o in objectView.objects:
        if o["state"] == "confirmed":
            xs += [o["x"] - o["r"], o["x"] + o["r"]]
            ys += [o["y"] - o["r"], o["y"] + o["r"]]

    for x, y in cliffView.dots:
        xs.append(x)
        ys.append(y)

    for x, y in trailView.points:
        xs.append(x)
        ys.append(y)

    r = mapView.BOT_RADIUS
    xs += [botState.x - r, botState.x + r]
    ys += [botState.y - r, botState.y + r]

    mapView.setView((min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2)
