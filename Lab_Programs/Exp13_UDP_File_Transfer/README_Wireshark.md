# Experiment 13: UDP file transfer (script, text, audio, video) - Wireshark steps
Program: `exp13_udp_file.cpp`. UDP is unreliable, so the program adds a 4-byte sequence number, an ACK and a timeout per packet (stop-and-wait). An empty packet marks end of file.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp13_udp_file.cpp -o udpfile.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run - once per file (four files: script, text, audio, video)
Prepare `script.bat` (or .py), `notes.txt`, `song.mp3`, `clip.mp4`.

For each file, start the receiver first, then the sender:
```bat
udpfile recv 8000 udp_script.bat
udpfile send 127.0.0.1 8000 script.bat

udpfile recv 8000 udp_notes.txt
udpfile send 127.0.0.1 8000 notes.txt

udpfile recv 8000 udp_song.mp3
udpfile send 127.0.0.1 8000 song.mp3

udpfile recv 8000 udp_clip.mp4
udpfile send 127.0.0.1 8000 clip.mp4
```
Verify each copy is identical:
```bat
fc /b notes.txt udp_notes.txt
```
(For video/audio use `certutil -hashfile file SHA256` on both files and compare.)

Sample output for a 1320-byte text file:
```
Sent 1320 bytes in 2 packets
Waiting for file...
Saved 1320 bytes to udp_notes.txt
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN8000" dir=in action=allow protocol=UDP localport=8000`
3. Type the **display filter** `udp.port == 8000` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp13_udp.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > UDP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **UDP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  55712 > 8000 Len=1028
  2   20 > 10  8000 > 55712 Len=4
  3   10 > 20  55712 > 8000 Len=300
  4   20 > 10  8000 > 55712 Len=4
  5   10 > 20  55712 > 8000 Len=4
  6   20 > 10  8000 > 55712 Len=4
```

No SYN or FIN: UDP is connectionless. A UDP payload of 1028 = 4-byte sequence number + 1024 data bytes. The final 4-byte packet is the end-of-file marker. Follow UDP Stream on the text file shows its contents.
