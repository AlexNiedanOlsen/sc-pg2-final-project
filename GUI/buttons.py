import tkinter as tk
import comms
import botState
import objectView
import mapCenter

#Creates and defines what each key does
#Documentation

BTN_SIZE = 60
COOLDOWN_MS = 500

locked = set()

KEYS = "WASDQEwasdqe"
GUISIDE = "Qqe"

#Defines what a key does, if its GUI keep it
def fireOnce(widget, key):
    if key in locked:
        return
    locked.add(key)
    widget.after(COOLDOWN_MS, lambda: locked.discard(key))
    if objectView.handleKey(key):
        return
    if key == "Q":
        mapCenter.recenter()
        return
    if key in GUISIDE:
        return
    comms.sendChar(key)
    botState.keyMove(key)

#Creates and binds button presses to fireOnce
def buttonInit(parent):
    pad = tk.Frame(parent)
    pad.pixel = tk.PhotoImage(width = 1, height = 1)

    def makeButton(text, row, column, key = None):
        btn = tk.Button(pad, text = text, image = pad.pixel, compound = "center",
                        width = BTN_SIZE, height = BTN_SIZE)
        btn.grid(row = row, column = column, padx = 3, pady = 3)
        btn.bind("<ButtonPress-1>", lambda e: fireOnce(btn, key))
        return btn

    makeButton("Recenter", 0, 0, "Q")
    makeButton("W", 0, 1, "W")
    makeButton("A", 1, 0, "A")
    makeButton("S", 1, 1, "S")
    makeButton("D", 1, 2, "D")
    makeButton("Scan", 0, 2, "E")

    makeButton("Deny", 2, 0, "q")
    makeButton("w", 2, 1, "w")
    makeButton("a", 3, 0, "a")
    makeButton("s", 3, 1, "s")
    makeButton("d", 3, 2, "d")
    makeButton("Confirm", 2, 2, "e")

    return pad

#Bind keys to their own fireOnce functions
#And cycle keys to pending
def keyInit(root):
    for k in KEYS:
        root.bind(f"<KeyPress-{k}>", lambda e, k=k: fireOnce(root, k))
    root.bind("<Up>", lambda e: objectView.cycle(1))
    root.bind("<Down>", lambda e: objectView.cycle(-1))
