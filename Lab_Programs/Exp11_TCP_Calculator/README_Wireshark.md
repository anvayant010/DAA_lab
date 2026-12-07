# Experiment 11: TCP calculator (arithmetic + trigonometry) - Wireshark steps
Program: `exp11_calculator.cpp` handles both (a) arithmetic and (b) trigonometry.

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp11_calculator.cpp -o calc.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run
**Window 1 - server:** `calc server 7002`
**Window 2 - client:** `calc client 127.0.0.1 7002`, then type at the `calc>` prompt:

| Type | Result |
|---|---|
| `+ 12 30` | Result = 42 (also `-`, `*`, `/`, `^`) |
| `/ 8 0` | ERROR: divide by zero |
| `^ 2 10` | Result = 1024 |
| `sin 30` | Result = 0.5 (angles in degrees; also `cos`, `tan`) |
| `tan 90` | ERROR: tan undefined |
| `quit` | ends the session |

Server screen:
```
Calculator server ready
+ 12 30  ->  Result = 42
/ 8 0  ->  ERROR: divide by zero
^ 2 10  ->  Result = 1024
sin 30  ->  Result = 0.5
cos 60  ->  Result = 0.5
tan 90  ->  ERROR: tan undefined
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN7002" dir=in action=allow protocol=TCP localport=7002`
3. Type the **display filter** `tcp.port == 7002` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp11_calc.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > TCP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **TCP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  43520 > 7002 [SYN] Seq=0 Win=64240 Len=0
  2   20 > 10  7002 > 43520 [SYN, ACK] Seq=0 Ack=1 Win=65160 Len=0
  3   10 > 20  43520 > 7002 [ACK] Seq=1 Ack=1 Win=64512 Len=0
  4   10 > 20  43520 > 7002 [PSH, ACK] Seq=1 Ack=1 Win=64512 Len=8
  5   20 > 10  7002 > 43520 [ACK] Seq=1 Ack=9 Win=65536 Len=0
  6   20 > 10  7002 > 43520 [PSH, ACK] Seq=1 Ack=9 Win=65536 Len=12
  7   10 > 20  43520 > 7002 [ACK] Seq=9 Ack=13 Win=64512 Len=0
  8   10 > 20  43520 > 7002 [PSH, ACK] Seq=9 Ack=13 Win=64512 Len=6
  9   20 > 10  7002 > 43520 [PSH, ACK] Seq=13 Ack=15 Win=65536 Len=22
 10   10 > 20  43520 > 7002 [ACK] Seq=15 Ack=35 Win=64512 Len=0
 11   10 > 20  43520 > 7002 [PSH, ACK] Seq=15 Ack=35 Win=64512 Len=7
 12   20 > 10  7002 > 43520 [PSH, ACK] Seq=35 Ack=22 Win=65536 Len=14
```

Every request is a small PSH packet (e.g. `+ 12 30` + newline = 8 bytes) followed by the reply (`Result = 42` + newline = 12 bytes). Watch **Seq** and **Ack** grow by exactly the payload length.
