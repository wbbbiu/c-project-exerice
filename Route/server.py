import socket
import threading

HOST = "10.0.0.100"
PORT = 8080

def handle_client(conn, addr):
    print(f"connected: {addr}", flush=True)
    try:
        with conn:
            while True:
                data = conn.recv(4096)
                if not data:
                    break
                print(f"received from {addr}: {data!r}", flush=True)
                conn.sendall(data)
    finally:
        print(f"disconnected: {addr}", flush=True)

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind((HOST, PORT))
server.listen(16)

print(f"listening on {HOST}:{PORT}", flush=True)

while True:
    conn, addr = server.accept()
    threading.Thread(
        target=handle_client,
        args=(conn, addr),
        daemon=True
    ).start()