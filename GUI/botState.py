import math
import mapView
import trailView

#Handles all of the bots movement and position
#Braden Kubichek

x, y, angle = 0.0, 0.0, 90.0

#How far in meters the bot moves back after hitting sometihng
BACKUP_M = 0.03
pending = None

MOVES = {
    "W" : (0.2, 0), "w" : (0.1, 0),
    "S" : (-0.2, 0), "s" : (-0.1, 0),
    "A" : (0, 30), "a" : (0, 15),
    "D" : (0, -30), "d" : (0, -15),
}

#Moves bot and redraws the map while updating the trail
def update(distance = 0.0, turn = 0.0):
    global x, y, angle
    if not trailView.points:
        trailView.addPoint(x, y)
    angle = (angle + turn) % 360
    x += distance * math.cos(math.radians(angle))
    y += distance * math.sin(math.radians(angle))
    if distance != 0:
        trailView.addPoint(x, y)
    mapView.drawBot(x, y, angle)

#Handles translating key to movement
def keyMove(key):
    global pending
    if key not in MOVES:
        return
    distance, turn = MOVES[key]
    if distance > 0:
        pending = distance
    else:
        update(distance, turn)

#Upon getting a k, the move is approved
def moveSucceeded():
    global pending
    if pending is None:
        return
    distance = pending
    pending = None
    update(distance)

#If the bot runs into something, moves forward and back
#2 seperate calls for updating the trail
def moveBlocked(distanceMoved):
    global pending
    pending = None
    update(distanceMoved)
    update(-BACKUP_M)

#returns the position of the bot when it would ahve run into the object
def contactPose(distanceMoved):
    h = math.radians(angle)
    return x + distanceMoved * math.cos(h), y + distanceMoved * math.sin(h), angle
