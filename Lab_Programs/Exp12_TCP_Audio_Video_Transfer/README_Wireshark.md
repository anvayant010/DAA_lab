# Experiment 12: TCP audio and video file transfer - Wireshark steps
Program: `exp12_media_transfer.cpp` sends a header (name, size, checksum) then the raw bytes, and the receiver verifies the checksum.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp12_media_transfer.cpp -o media.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run
Keep a small audio file (`song.mp3`) and a small video (`clip.mp4`) in the folder.

**(a) Audio** - Window 1: `media server 7003`, Window 2: `media client 127.0.0.1 7003 song.mp3`
**(b) Video** - restart the server, then `media client 127.0.0.1 7003 clip.mp4`

The receiver saves `received_song.mp3` / `received_clip.mp4`. Play them to confirm.

Sample output (a 32 KB audio file):
```
Sent 25%
Sent 50%
Sent 75%
Sent 100%
Done: 32044 bytes
---
Waiting for media file...
Received 32044/32044 bytes -> received_tone.wav
Integrity check PASSED
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN7003" dir=in action=allow protocol=TCP localport=7003`
3. Type the **display filter** `tcp.port == 7003` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp12_media.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > TCP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **TCP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  44796 > 7003 [SYN] Seq=0 Win=64240 Len=0
  2   20 > 10  7003 > 44796 [SYN, ACK] Seq=0 Ack=1 Win=65160 Len=0
  3   10 > 20  44796 > 7003 [ACK] Seq=1 Ack=1 Win=64512 Len=0
  4   10 > 20  44796 > 7003 [PSH, ACK] Seq=1 Ack=1 Win=64512 Len=26
  5   20 > 10  7003 > 44796 [ACK] Seq=1 Ack=27 Win=65536 Len=0
  6   10 > 20  44796 > 7003 [PSH, ACK] Seq=27 Ack=1 Win=64512 Len=7240
  7   20 > 10  7003 > 44796 [ACK] Seq=1 Ack=7267 Win=80896 Len=0
  8   10 > 20  44796 > 7003 [PSH, ACK] Seq=7267 Ack=1 Win=64512 Len=952
  9   20 > 10  7003 > 44796 [ACK] Seq=1 Ack=8219 Win=82944 Len=0
 10   10 > 20  44796 > 7003 [PSH, ACK] Seq=8219 Ack=1 Win=64512 Len=8192
 11   20 > 10  7003 > 44796 [ACK] Seq=1 Ack=16411 Win=99328 Len=0
 12   10 > 20  44796 > 7003 [PSH, ACK] Seq=16411 Ack=1 Win=64512 Len=8192
 13   20 > 10  7003 > 44796 [ACK] Seq=1 Ack=24603 Win=95232 Len=0
 14   10 > 20  44796 > 7003 [PSH, ACK] Seq=24603 Ack=1 Win=64512 Len=7468
 15   20 > 10  7003 > 44796 [ACK] Seq=1 Ack=32071 Win=88064 Len=0
 16   10 > 20  44796 > 7003 [FIN, ACK] Seq=32071 Ack=1 Win=64512 Len=0
 17   20 > 10  7003 > 44796 [FIN, ACK] Seq=1 Ack=32072 Win=99328 Len=0
 18   10 > 20  44796 > 7003 [ACK] Seq=32072 Ack=2 Win=64512 Len=0
```

Wireshark may show segments larger than 1500 bytes (e.g. 8258). That is **segmentation offload**: the capture happens before the network card splits them. For big files also try **Statistics > TCP Stream Graphs > Time Sequence (Stevens)**.
