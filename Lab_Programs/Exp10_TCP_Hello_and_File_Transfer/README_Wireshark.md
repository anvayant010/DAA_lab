# Experiment 10: TCP Hello and file transfer - Wireshark steps
Programs: `exp10a_hello.cpp` (a: say Hello to each other), `exp10b_file_transfer.cpp` (b: file transfer).

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp10a_hello.cpp -o hello.exe -lws2_32
g++ -std=c++17 exp10b_file_transfer.cpp -o ftp.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Part (a) - Hello
**Window 1 - server:** `hello server 7000`
**Window 2 - client:** `hello client 127.0.0.1 7000`

Server prints:
```
Server waiting...
Client connected
Peer says: Hello from Client!
```
Client prints:
```
Peer says: Hello from Server!
```
Use Wireshark filter `tcp.port == 7000`. Capture:
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  39350 > 7000 [SYN] Seq=0 Win=64240 Len=0
  2   20 > 10  7000 > 39350 [SYN, ACK] Seq=0 Ack=1 Win=65160 Len=0
  3   10 > 20  39350 > 7000 [ACK] Seq=1 Ack=1 Win=64512 Len=0
  4   10 > 20  39350 > 7000 [PSH, ACK] Seq=1 Ack=1 Win=64512 Len=18
  5   20 > 10  7000 > 39350 [ACK] Seq=1 Ack=19 Win=65536 Len=0
  6   20 > 10  7000 > 39350 [PSH, ACK] Seq=1 Ack=19 Win=65536 Len=18
  7   10 > 20  39350 > 7000 [ACK] Seq=19 Ack=19 Win=64512 Len=0
  8   20 > 10  7000 > 39350 [FIN, ACK] Seq=19 Ack=19 Win=65536 Len=0
  9   10 > 20  39350 > 7000 [FIN, ACK] Seq=19 Ack=20 Win=64512 Len=0
 10   20 > 10  7000 > 39350 [ACK] Seq=20 Ack=20 Win=65536 Len=0
```
| What you see | Meaning |
|---|---|
| SYN, SYN-ACK, ACK | TCP three-way handshake (`connect()` / `accept()`) |
| PSH, ACK with Len > 0 | Data sent by `send()` |
| ACK with Len = 0 | Receiver acknowledging data |
| FIN, ACK ... ACK | Connection closed (`close()`) |

## Part (b) - File transfer
Create any file, e.g. `notes.txt`, in the same folder.
**Window 1 - receiver:** `ftp server 7001 copy.txt`
**Window 2 - sender:** `ftp client 127.0.0.1 7001 notes.txt`

Receiver prints `Saved <n> bytes to copy.txt`, sender prints `Sent <n> bytes`. Check the copy is identical:
```bat
fc /b notes.txt copy.txt
```
Use filter `tcp.port == 7001`. For a small file all data goes in one segment; the server's ACK number equals the file size + 1 (e.g. Ack=1321 for 1320 bytes). Follow TCP Stream shows the file text in clear (no encryption). Try a bigger file (a few MB) to see many segments and window updates.

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN7000" dir=in action=allow protocol=TCP localport=7000`
3. Type the **display filter** `tcp.port == 7000 || tcp.port == 7001` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp10.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > TCP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **TCP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.
