import socket
import struct
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import time

# ================= USER CONFIG =================

UDP_IP = "127.0.0.1"
UDP_PORT = 9000

M = 2
N = 4
NUM_CHANNELS = M * N

ADC_MIN = 50
ADC_MAX = 2048

UI_HZ = 30                    # rendering rate
UI_INTERVAL_MS = int(1000 / UI_HZ)

# ================= UDP SOCKET =================

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))
sock.setblocking(False)

# Increase kernel buffer to handle 1kHz bursts
sock.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 1024 * 1024)

# ================= DATA STORAGE =================

latest_data = np.zeros((M, N), dtype=np.float32)
last_update_time = time.time()

# ================= MATPLOTLIB =================

fig, ax = plt.subplots()
im = ax.imshow(
    latest_data,
    cmap="viridis",
    vmin=ADC_MIN,
    vmax=ADC_MAX,
    interpolation="nearest",
)

plt.colorbar(im, ax=ax)
ax.set_title("ADC Heatmap (Low Latency)")
ax.set_xlabel("Column")
ax.set_ylabel("Row")

# ================= UPDATE FUNCTION =================

def update(frame):
    global latest_data, last_update_time

    newest_packet = None

    # Drain socket buffer (drop old packets)
    while True:
        try:
            packet, _ = sock.recvfrom(2048)
            newest_packet = packet
        except BlockingIOError:
            break

    if newest_packet is not None:
        if len(newest_packet) == NUM_CHANNELS * 2:
            values = struct.unpack("<" + "H" * NUM_CHANNELS, newest_packet)
            latest_data = np.array(values, dtype=np.float32).reshape(M, N)

            im.set_data(latest_data)
            last_update_time = time.time()

    return im,

# ================= ANIMATION =================

ani = animation.FuncAnimation(
    fig,
    update,
    interval=UI_INTERVAL_MS,
    blit=True,
)

plt.show()




# import socket
# import struct
# import numpy as np
# import matplotlib.pyplot as plt
# import matplotlib.animation as animation

# # ================= USER CONFIG =================

# UDP_IP = "127.0.0.1"
# UDP_PORT = 9000

# M = 2   # rows
# N = 4   # cols
# NUM_CHANNELS = M * N

# ADC_MIN = 0
# ADC_MAX = 4095   # change if your ADC is different

# # ================= UDP SOCKET =================

# sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
# sock.bind((UDP_IP, UDP_PORT))
# sock.setblocking(False)

# # ================= MATPLOTLIB =================

# data = np.zeros((M, N), dtype=np.float32)

# fig, ax = plt.subplots()
# im = ax.imshow(
#     data,
#     cmap="viridis",
#     vmin=ADC_MIN,
#     vmax=ADC_MAX,
#     interpolation="nearest",
# )

# plt.colorbar(im, ax=ax)
# ax.set_title("ADC Heatmap")
# ax.set_xlabel("Column")
# ax.set_ylabel("Row")

# # ================= UPDATE FUNCTION =================

# def update(frame):
#     global data

#     try:
#         packet, _ = sock.recvfrom(2048)
#         if len(packet) != NUM_CHANNELS * 2:
#             return im,

#         values = struct.unpack("<" + "H" * NUM_CHANNELS, packet)
#         data = np.array(values, dtype=np.float32).reshape(M, N)

#         im.set_data(data)
#     except BlockingIOError:
#         pass

#     return im,

# # ================= ANIMATION =================

# ani = animation.FuncAnimation(
#     fig,
#     update,
#     interval=30,   # ms (≈33 FPS)
#     blit=True,
# )

# plt.show()
