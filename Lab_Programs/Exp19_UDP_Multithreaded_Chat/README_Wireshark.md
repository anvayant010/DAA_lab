# Experiment 19: Multithreaded chat over UDP - Wireshark steps
Program: `exp19_udp_chat.cpp`. Both peers run the same program. Each binds its own port; one thread receives while the main thread sends.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp19_udp_chat.cpp -o uchat.exe -lws2_32 -pthread
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

If `thread` is not recognised, use a MinGW with the **posix** thread model (e.g. from MSYS2).

## Run (two Command Prompt windows)
Usage: `uchat <my port> <peer IP> <peer port> <name>`
```bat
Window 1:  uchat 9100 127.0.0.1 9101 Alice
Window 2:  uchat 9101 127.0.0.1 9100 Bob
```
Two PCs: on PC1 `uchat 9100 <PC2 IP> 9101 Alice`, on PC2 `uchat 9101 <PC1 IP> 9100 Bob`.
Type and press Enter. `/quit` exits.

Bob's window after Alice types "Hello over UDP":
```
Alice: Hello over UDP
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN9100" dir=in action=allow protocol=UDP localport=9100`
3. Type the **display filter** `udp.port == 9100 || udp.port == 9101` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp19_udp_chat.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > UDP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **UDP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  9100 > 9101 Len=21
  2   20 > 10  9101 > 9100 Len=35
```

Two messages produce exactly two packets: no handshake, no ACKs, no FIN (compare with Experiment 18). The price: a lost message is gone for good.
