# Experiment 3: Hamming code - Wireshark steps
Program: `exp03_hamming.cpp` (error detection and correction for 7/8-bit ASCII).

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp03_hamming.cpp -o hamming.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run (two Command Prompt windows)
**Window 1 - receiver (start first):**
```bat
hamming recv 5003
```
**Window 2 - sender** (last number = bit position to damage, leave it out for no error):
```bat
hamming send 127.0.0.1 5003 Hi 7 5
```
Other runs: no error `hamming send 127.0.0.1 5003 Hi 7`, 8-bit `hamming send 127.0.0.1 5003 H 8 5`. Restart the receiver before every run.

## Expected output
Sender:
```
'H' encoded: 00110010000  sent with bit 5 flipped: 00111010000
'i' encoded: 01101011001  sent with bit 5 flipped: 01100011001
```
Receiver:
```
Waiting for sender...
Received 00111010000  -> error at bit 5, corrected to 00110010000  -> 'H'
Received 01100011001  -> error at bit 5, corrected to 01101011001  -> 'i'
Final message: Hi
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN5003" dir=in action=allow protocol=TCP localport=5003`
3. Type the **display filter** `tcp.port == 5003` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp3_hamming.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > TCP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **TCP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
3   10 > 20  35446 > 5003 [SYN] Seq=0 Win=64240 Len=0
  4   20 > 10  5003 > 35446 [SYN, ACK] Seq=0 Ack=1 Win=65160 Len=0
  5   10 > 20  35446 > 5003 [ACK] Seq=1 Ack=1 Win=64512 Len=0
  6   10 > 20  35446 > 5003 [PSH, ACK] Seq=1 Ack=1 Win=64512 Len=12
  7   20 > 10  5003 > 35446 [ACK] Seq=1 Ack=13 Win=65536 Len=0
  8   10 > 20  35446 > 5003 [PSH, ACK] Seq=13 Ack=1 Win=64512 Len=12
  9   20 > 10  5003 > 35446 [ACK] Seq=1 Ack=25 Win=65536 Len=0
 10   10 > 20  35446 > 5003 [FIN, ACK] Seq=25 Ack=1 Win=64512 Len=0
 11   20 > 10  5003 > 35446 [FIN, ACK] Seq=1 Ack=26 Win=65536 Len=0
 12   10 > 20  35446 > 5003 [ACK] Seq=26 Ack=2 Win=64512 Len=0
```
| What you see | Meaning |
|---|---|
| SYN, SYN-ACK, ACK | TCP three-way handshake (`connect()` / `accept()`) |
| PSH, ACK with Len > 0 | Data sent by `send()` |
| ACK with Len = 0 | Receiver acknowledging data |
| FIN, ACK ... ACK | Connection closed (`close()`) |

Each data packet has **Len=12**: an 11-bit codeword written as text plus a newline. **Follow TCP Stream** shows the *damaged* codewords `00111010000` and `01100011001`, proving the error crossed the network and the receiver program fixed it.
