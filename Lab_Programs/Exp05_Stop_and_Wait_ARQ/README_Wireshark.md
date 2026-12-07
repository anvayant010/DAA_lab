# Experiment 5: One-bit (Stop-and-Wait) ARQ - Wireshark steps
Program: `exp05_stop_and_wait.cpp`. Uses **UDP**, so every frame and ACK is a visible packet.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp05_stop_and_wait.cpp -o saw.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run
**Window 1 - receiver (start first):**
```bat
saw recv 6000
```
**Window 2 - sender** (args: number of frames, frame to lose):
```bat
saw send 127.0.0.1 6000 4 2
```
The last number is a frame to "lose" once, so you can watch recovery. Leave it out for no loss.

## Expected output
Sender:
```
Send FRAME 0 data0
  Received ACK 1
Send FRAME 1 data1
  Received ACK 0
Send FRAME 0 data2  (lost in channel)
  Timeout! retransmit
Send FRAME 0 data2
  Received ACK 1
Send FRAME 1 data3
  Received ACK 0
```
Receiver:
```
Receiver ready
Got FRAME 0 data0 -> accepted
Got FRAME 1 data1 -> accepted
Got FRAME 0 data2 -> accepted
Got FRAME 1 data3 -> accepted
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN6000" dir=in action=allow protocol=UDP localport=6000`
3. Type the **display filter** `udp.port == 6000` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `saw_capture.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > UDP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **UDP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  42730 > 6000 Len=13
  2   20 > 10  6000 > 42730 Len=5
  3   10 > 20  42730 > 6000 Len=13
  4   20 > 10  6000 > 42730 Len=5
  5   10 > 20  42730 > 6000 Len=13
  6   20 > 10  6000 > 42730 Len=5
  7   10 > 20  42730 > 6000 Len=13
  8   20 > 10  6000 > 42730 Len=5
  9   10 > 20  42730 > 6000 Len=3
```

Frames and ACKs alternate one at a time. Look at the **Time** column: a gap of about **1 second** appears before the lost frame is sent again. That is the retransmission timer.
UDP has no handshake, so there is no SYN/FIN. Right-click > Follow > UDP Stream shows the `FRAME ...` and `ACK ...` text.
