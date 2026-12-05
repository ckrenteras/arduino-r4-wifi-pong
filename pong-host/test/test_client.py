import ctypes
import socket
import struct
import time

HOST_IP = "192.168.4.1"
HOST_PORT = 2390

CLIENT_FMT = "<HBB"
HOST_FMT = "<HBBBBBBhhB"
HOST_SIZE = struct.calcsize(HOST_FMT)

STATE_NAMES = {
    0: "INIT", 1: "MODE_SELECT", 2: "WAIT_CONNECT", 3: "MENU",
    4: "SERVE", 5: "PLAYING", 6: "SCORE", 7: "GAME_OVER",
    8: "PAUSED", 9: "RECONNECTING"
}

# Windows virtual key codes
VK_W, VK_S, VK_P = 0x57, 0x53, 0x50
VK_UP, VK_DOWN = 0x26, 0x28

user32 = ctypes.windll.user32
def is_down(vk: int) -> bool:
    return bool(user32.GetAsyncKeyState(vk) & 0x8000)

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setblocking(False)

seq = 0
paddle_y = 54
PADDLE_SPEED = 4  # pixels per tick

print(f"Sending to {HOST_IP}:{HOST_PORT} — W/S or Up/Down to move, P to pause, Ctrl+C to quit.")

try:
    while True:
        if is_down(VK_W) or is_down(VK_UP):
            paddle_y = max(0, paddle_y - PADDLE_SPEED)
        if is_down(VK_S) or is_down(VK_DOWN):
            paddle_y = min(108, paddle_y + PADDLE_SPEED)

        pause_btn = 1 if is_down(VK_P) else 0

        seq = (seq + 1) & 0xFFFF
        pkt = struct.pack(CLIENT_FMT, seq, paddle_y, pause_btn)
        sock.sendto(pkt, (HOST_IP, HOST_PORT))

        latest = None
        while True:
            try:
                data, _ = sock.recvfrom(64)
                if len(data) == HOST_SIZE:
                    latest = struct.unpack(HOST_FMT, data)
            except BlockingIOError:
                break

        if latest:
            h_seq, state, spd, s1, s2, p1y, p2y, bx, by, snd = latest
            s_name = STATE_NAMES.get(state, str(state))
            print(
                f"\rseq={h_seq:5d} state={s_name:12s} score={s1}-{s2} "
                f"p1Y={p1y:3d} p2Y={p2y:3d} ball=({bx:3d},{by:3d}) btn={pause_btn}   ",
                end="",
                flush=True,
            )

        time.sleep(1 / 20)  # 20 Hz keeps Arduino poll time low
except KeyboardInterrupt:
    print("\nStopped.")
finally:
    sock.close()