# Author: Phillip Jones (phjones@iastate.edu)
# Date: 07/12/2023
# Description: Simple "Echo" server, or "Chat" server example
# Edited by Braden Kubichek

# General Python tutorials (W3schools):  https://www.w3schools.com/python/

# Time library (e.g. sleep(), https://realpython.com/python-time-module/)
import time    

# Socket library:  https://realpython.com/python-sockets/  
# See: Background, Socket API Overview, and TCP Sockets  
import socket
import random
import struct 
import math

# TCP Socket BEGIN
HOST = "127.0.0.1"  # Standard loopback interface IP address (localhost)
PORT = 65432  # Port to listen on (non-privileged ports are > 1023)

#Makes a face scan from the pool of predetermined samples 
# turning them into 90 data points
def makeScan(default, *overrides):
	scan = [default] * 90
	objects = []
	for start, end, meters in overrides:
		for i in range(start, end):
			scan[i] = meters
		if meters < default:
			dist = meters
			angle = round((start + end - 1) / 2 * 2)
			width = 2 * dist * math.sin(math.radians(end - start))
			objects.append((dist, angle, width))
	return scan, objects

scans = [
	makeScan(2),
	makeScan(2, (10, 15, 1), (60, 80, 1)),
	makeScan(2, (35, 55, 0.5)),
	makeScan(2, (4, 15, 0.7), (45, 70, 1.4)),
	makeScan(2, (70, 85, 1))
]

#Socket setup
print("Creating Socket object ")
cybot_server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)  # Create a socket object

print("Binding socket object to Host: " + HOST + " and Port: " + str(PORT) )
cybot_server_socket.bind((HOST, PORT))  # Bind server to a host and port

print("Listening for a client to connect")
cybot_server_socket.listen()            # Listen for a client to connect to this server

conn, addr = cybot_server_socket.accept()  # Accept a client request to connect to this server, and create a connection
print("Socket Connection from: " + str(addr))  # Display address of client that just connected
# TCP Socket END

#Sends objects based on the modifications 
# made in the predetermined list of scans
def sendObjects(objects):
	packet = b"O" + struct.pack("B", len(objects)) + b"\n"
	for dist, angle, width in objects:
		packet += struct.pack("<fBf", dist, angle, width) + b"\n"
	conn.sendall(packet)
	print(f"Sent {len(objects)} object(s)")

#Formats the scan to be sent to the GUI
def sendScan():
	index = random.randrange(len(scans))
	scanData, objects = scans[index]
	print(f"Sending scan {index}")
	conn.sendall(b"X\n")
	for meters in scanData:
		conn.sendall(f"{round(meters * 100)}\n".encode())
		time.sleep(0.01)
	conn.sendall(b"Z\n")
	sendObjects(objects)

#Simulates the 2 behaviors the bot can do whenb moving forward, succeeding 
# or running into something with a flag
def sendMove(commanded):
	if random.random() < 0.25:
		moved = random.uniform(0.02, commanded * 0.9)
		flags = 1 << random.randrange(6)
		conn.sendall(b"l" + struct.pack("<fH", moved, flags))
		print(f"Sent l: {moved:.2f} m, flags {flags:06b}")
	else:
		conn.sendall(b"k")
		print("Sent k")

while True:  # Loop recieving/sending data from/to client until client disconnects, or error causes data to be 0 (i.e., no data)

	try: # Receive data from client.
		data = conn.recv(1024)  # Recieve byte array, will not accept a data packet greater than 1024 bytes		

	except socket.error as msg:  # Client has disconnected, or there has been some type of error while recv waits for data
		print("Connection closed: " + str(msg) + "\n")
		break

	text = data.decode()
	print("Recieved from client: " + text) # Convert message from bytes to String (i.e., decode), then print
	
	# Echo Server: option for echoing data back to client, or 
	#data_to_client = input('Enter data to sent to the cliet -> ') + '\n'  # Chat Server: option for interactively choosing what data to send to the client
	if text == "E":
		sendScan()

	elif text in ("W", "w"):
		sendMove(0.2 if text == "W" else 0.1)

	else:
		conn.sendall((text + "\n").encode())  # Convert String to bytes (i.e., encode), and send data to the client
		print("Sent to client:" + text)

print("Server exiting\n")
time.sleep(3) # Sleep for 3 seconds
conn.close()  # close the Socket connection
