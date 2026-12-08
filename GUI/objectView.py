import math
import botState
import console
import mapView

#Keeps and draws the list of objects stored
#as well as the confirm deny review
#Braden Kubichek

CONFIRM_KEY = "e"
DENY_KEY = "q"
MIN_RADIUS = 0.03

BUMP_RADIUS = 0.065
BUMP_INSET = 5

PENDING = "#ffd54f"
CURRENT = "#ff9800"
CONFIRMED = "#2a7de1"
BUMP_CONFIRMED = "#8e44ad"
BUMP_PENDING = "#c39bd3"

BOMB_MIN = 0.03
BOMB_MAX = 0.068
BOMB = "#000000"

objects = []
current = None

#Move between the selected pending objects
def cycle(step):
    global current
    pending = [o for o in objects if o["state"] == "pending"]
    if len(pending) < 2:
        return
    i = next((k for k, o in enumerate(pending) if o is current), 0)
    current = pending[(i + step) % len(pending)]
    console.logInfo(f"Object {(i + step) % len(pending) + 1} of {len(pending)}: "
                    f"({current['x']:.2f}, {current['y']:.2f}) m")
    drawAll()

#called by object handler, takes each object and saves/draws it
def addDetected(detected):
    h = math.radians(botState.angle)
    sx = botState.x + mapView.SCANNER_OFFSET * math.cos(h)
    sy = botState.y + mapView.SCANNER_OFFSET * math.sin(h)
    foundBomb = False
    for dist, angle, width in detected:
        a = math.radians(botState.angle + angle - 90)
        bomb = BOMB_MIN <= width <= BOMB_MAX
        foundBomb = foundBomb or bomb
        objects.append({"x": sx + dist * math.cos(a),
                        "y": sy + dist * math.sin(a),
                        "r": max(width / 2, MIN_RADIUS),
                        "state": "pending",
                        "bomb": bomb})
    if foundBomb:
        listBombs()
    if current is None:
        nextPending()
    drawAll()

def listBombs():
    bombs = [o for o in objects if o.get("bomb")]
    console.logInfo(f"Bombs ({len(bombs)}):")
    for i, o in enumerate(bombs, 1):
        console.logInfo(f"  {i}. ({o['x']:.2f}, {o['y']:.2f}) m, {o['state']}")

#Takes which side hit and draws the 2 estimate bump positions
def addBump(x, y, heading, rightHit, leftHit):
    if rightHit:
        angles = [90 - BUMP_INSET, BUMP_INSET]
    elif leftHit:
        angles = [90 + BUMP_INSET, 180 - BUMP_INSET]
    else: 
        return
    dist = mapView.BOT_RADIUS + BUMP_RADIUS
    for angle in angles:
        a = math.radians(heading + angle - 90)
        objects.append({"x": x + dist * math.cos(a),
                        "y": y + dist * math.sin(a),
                        "r": BUMP_RADIUS,
                        "state": "pending",
                        "bump": True})
    if current is None:
        nextPending()
    drawAll()

#pickes the next object to review
def nextPending(start = 0):
    global current
    current = None
    n = len(objects)
    for k in range(n):
        o = objects[(start + k) % n]
        if o["state"] == "pending":
            current = o
            break
    pending = [o for o in objects if o["state"] == "pending"]
    if current is not None:
        console.logInfo(f"Object at ({current['x']:.2f}, {current['y']:.2f}) m: "
                        f"{CONFIRM_KEY} = confirm, {DENY_KEY} = deny ({len(pending)} left)")
    elif objects:
        console.logInfo("All objects reviewed")

#Once a q or e is taken, removes or accepts an object
def handleKey(key):
    global current
    if current is None:
        return False
    idx = next(k for k, o in enumerate(objects) if o is current)
    if key == CONFIRM_KEY:
        current["state"] = "confirmed"
        console.logInfo("Object confirmed")
        if current.get("bomb"):
            listBombs()
        start = idx + 1
    elif key == DENY_KEY:
        objects.pop(idx)
        console.logInfo("Object denied and removed")
        start = idx
    else:
        return False
    nextPending(start)
    drawAll()
    return True

#redraws every object
def drawAll():
    mapView.canvas.delete("object")
    for obj in objects:
        cx, cy, scale = mapView.toPixels(obj["x"], obj["y"])
        r = obj["r"] * scale
        bump = obj.get("bump", False)
        if obj is current:
            fill, outline, w = CURRENT, "black", 3
        elif obj.get("bomb"):
            fill, outline, w = BOMB, "black", 1
        elif obj["state"] == "confirmed":
            fill, outline, w = (BUMP_CONFIRMED if bump else CONFIRMED), "black", 1
        else:
            fill, outline, w = (BUMP_PENDING if bump else PENDING), "black", 1
        mapView.canvas.create_oval(cx - r, cy - r, cx + r, cy + r,
                                   fill = fill, outline = outline, width = w, tags = "object")

mapView.redrawCallbacks.append(drawAll)
