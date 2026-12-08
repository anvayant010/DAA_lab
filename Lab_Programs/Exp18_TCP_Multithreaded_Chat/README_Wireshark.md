# Experiment 18: Multithreaded chat over TCP - Wireshark steps
Program: `exp18_tcp_chat.cpp`. The server creates one thread per client and relays messages; each client has one thread to receive while the main thread types.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp18_tcp_chat.cpp -o exp18_tcp_chat.exe -lws2_32 -pthread
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

If the compiler complains about `thread` or `mutex`, install the **posix** thread-model MinGW (MSYS2 `mingw-w64-x86_64-gcc` is fine; plain "win32" MinGW is not).

## Run (three Command Prompt windows)
```bat
Window 1 (server):  exp18_tcp_chat.exe server 9000
Window 2 (client):  exp18_tcp_chat.exe client 127.0.0.1 9000 Alice
Window 3 (client):  exp18_tcp_chat.exe client 127.0.0.1 9000 Bob
```
Type in a client window and press Enter; the other client sees it. `/quit` leaves the chat. Stop the server with Ctrl+C.
For two PCs: run the server on PC2 and the clients with PC2's IP.

Server window after Alice says "Hi Bob!" and Bob replies:
```
Chat server running
Alice: Hi Bob!
Bob: Hey Alice, got your message.
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN9000" dir=in action=allow protocol=TCP localport=9000`
3. Type the **display filter** `tcp.port == 9000` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp18_tcp_chat.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > TCP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **TCP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  60770 > 9000 [SYN] Seq=0 Win=64240 Len=0
  2   20 > 10  9000 > 60770 [SYN, ACK] Seq=0 Ack=1 Win=65160 Len=0
  3   10 > 20  60770 > 9000 [ACK] Seq=1 Ack=1 Win=64512 Len=0
  4   10 > 20  60770 > 9000 [PSH, ACK] Seq=1 Ack=1 Win=64512 Len=15
  5   20 > 10  9000 > 60770 [ACK] Seq=1 Ack=16 Win=65536 Len=0
  6   20 > 10  9000 > 60770 [PSH, ACK] Seq=1 Ack=16 Win=65536 Len=34
  7   10 > 20  60770 > 9000 [ACK] Seq=16 Ack=35 Win=64512 Len=0
  8   10 > 20  60770 > 9000 [FIN, ACK] Seq=16 Ack=35 Win=64512 Len=0
  9   20 > 10  9000 > 60770 [FIN, ACK] Seq=35 Ack=17 Win=65536 Len=0
 10   10 > 20  60770 > 9000 [ACK] Seq=17 Ack=36 Win=64512 Len=0
```

Each client has its own TCP connection to port 9000 (different source ports). Each message is a PSH, ACK followed by an ACK. When a client sends, the server relays it on the *other* client's connection.
