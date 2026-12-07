# Experiment 7: Selective Repeat ARQ - Wireshark steps
Program: `exp07_selective_repeat.cpp`. Uses **UDP**, so every frame and ACK is a visible packet.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp07_selective_repeat.cpp -o sr.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run
**Window 1 - receiver (start first):**
```bat
sr recv 6002 4
```
**Window 2 - sender** (args: frames, window, frame to lose):
```bat
sr send 127.0.0.1 6002 6 4 2
```
The last number is a frame to "lose" once, so you can watch recovery. Leave it out for no loss.

## Expected output
Sender:
```
Send frame 0
Send frame 1
Send frame 2  (lost)
Send frame 3
  ACK 0
Send frame 4
  ACK 1
Send frame 5
  ACK 3
  ACK 4
  ACK 5
Timeout for frame 2 only
Send frame 2
  ACK 2
```
Receiver:
```
Receiver ready
Got frame 0 -> accepted
   deliver 0 to upper layer
Got frame 1 -> accepted
   deliver 1 to upper layer
Got frame 3 -> buffered
Got frame 4 -> buffered
Got frame 5 -> buffered
Got frame 2 -> accepted
   deliver 2 to upper layer
   deliver 3 to upper layer
   deliver 4 to upper layer
   deliver 5 to upper layer
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN6002" dir=in action=allow protocol=UDP localport=6002`
3. Type the **display filter** `udp.port == 6002` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `sr_capture.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > UDP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **UDP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  45548 > 6002 Len=7
  2   10 > 20  45548 > 6002 Len=7
  3   10 > 20  45548 > 6002 Len=7
  4   20 > 10  6002 > 45548 Len=5
  5   20 > 10  6002 > 45548 Len=5
  6   20 > 10  6002 > 45548 Len=5
  7   10 > 20  45548 > 6002 Len=7
  8   10 > 20  45548 > 6002 Len=7
  9   20 > 10  6002 > 45548 Len=5
 10   20 > 10  6002 > 45548 Len=5
 11   10 > 20  45548 > 6002 Len=7
 12   20 > 10  6002 > 45548 Len=5
 13   10 > 20  45548 > 6002 Len=3
```

After the 1 second timeout only **one** frame (the lost one) is resent. The receiver had buffered the later frames and ACKed them individually. Compare with Experiment 6.
UDP has no handshake, so there is no SYN/FIN. Right-click > Follow > UDP Stream shows the `FRAME ...` and `ACK ...` text.
