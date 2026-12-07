# Experiment 4: CRC - Wireshark steps
Program: `exp04_crc.cpp` (CRC-8, generator x^8 + x^2 + x + 1 = `100000111`).

## Build (Windows, MinGW)
```bat
g++ -std=c++17 exp04_crc.cpp -o crc.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Run
**Window 1 - receiver:** `crc recv 5004`
**Window 2 - sender** (last number = how many bits to damage: 0, 1 or 2):
```bat
crc send 127.0.0.1 5004 OK 2
```
Run it with 0, 1 and 2; restart the receiver each time.
- **1 error:** receiver finds the bad bit by trial and corrects it.
- **2 errors:** receiver cannot locate them, sends `NAK`, sender retransmits the clean codeword.

## Expected output (2 errors)
Sender:
```
'O' codeword 0100111111101010 sent 0110101111101010 <- NAK
'O' codeword 0100111111101010 sent 0100111111101010 <- ACK
'K' codeword 0100101111110110 sent 0110111111110110 <- NAK
'K' codeword 0100101111110110 sent 0100101111110110 <- ACK
```
Receiver:
```
Waiting for sender...
Received 0110101111101010 remainder 11111100 -> multiple errors, NAK
Received 0100111111101010 remainder 00000000 -> OK -> 'O'
Received 0110111111110110 remainder 11111100 -> multiple errors, NAK
Received 0100101111110110 remainder 00000000 -> OK -> 'K'
Final message: OK
```
One error, receiver:
```
Waiting for sender...
Received 0110111111101010 remainder 11100000 -> bit 3 wrong, corrected -> 'O'
Received 0110101111110110 remainder 11100000 -> bit 3 wrong, corrected -> 'K'
Final message: OK
```

## Wireshark: how to capture

1. **Install** Wireshark from wireshark.org. Keep **Npcap** ticked in the installer.
2. **Choose where to run:**
   - **One PC (easiest):** use IP `127.0.0.1` everywhere. In Wireshark double-click **Adapter for loopback traffic capture**. If it is missing, re-run the Wireshark installer and tick Npcap's loopback option.
   - **Two PCs (peer to peer):** connect both to the same Wi-Fi/LAN. On the receiver run `ipconfig` and note the **IPv4 address**. Use that address instead of `127.0.0.1`. Double-click the **Wi-Fi** or **Ethernet** interface in Wireshark. Allow the port through the receiver's firewall (Command Prompt as administrator): `netsh advfirewall firewall add rule name="CN5004" dir=in action=allow protocol=TCP localport=5004`
3. Type the **display filter** `tcp.port == 5004` in the bar at the top and press Enter.
4. Start capture *before* running the programs (blue shark-fin button, or double-click the interface).
5. Run the programs (see "Run" above).
6. Press the red **Stop** square, then **File > Save As** and save as `exp4_crc.pcapng`.

## Wireshark: how to analyse (and what to screenshot)

- **Packet list:** one row per packet. Note the *Source*, *Destination*, *Protocol* and *Info* columns.
- **Follow the data:** right-click a data packet > **Follow > TCP Stream**. Shows exactly what was exchanged.
- **Headers:** click a packet and expand **Frame**, **Ethernet II** (on loopback: *Null/Loopback*), **Internet Protocol Version 4**, **TCP** in the middle pane. The bottom pane highlights the matching bytes.
- **Timeline:** **Statistics > Flow Graph** draws the conversation as arrows (good for the report).
- Take screenshots of: both Command Prompt windows, the filtered packet list, the Follow Stream window, one expanded packet.

## What the capture shows
*(Sample output from a real run. Ports, ISNs and timings on your PC will differ.)*
```
1   10 > 20  38360 > 5004 [SYN] Seq=0 Win=64240 Len=0
  2   20 > 10  5004 > 38360 [SYN, ACK] Seq=0 Ack=1 Win=65160 Len=0
  3   10 > 20  38360 > 5004 [ACK] Seq=1 Ack=1 Win=64512 Len=0
  4   10 > 20  38360 > 5004 [PSH, ACK] Seq=1 Ack=1 Win=64512 Len=17
  5   20 > 10  5004 > 38360 [ACK] Seq=1 Ack=18 Win=65536 Len=0
  6   20 > 10  5004 > 38360 [PSH, ACK] Seq=1 Ack=18 Win=65536 Len=4
  7   10 > 20  38360 > 5004 [ACK] Seq=18 Ack=5 Win=64512 Len=0
  8   10 > 20  38360 > 5004 [PSH, ACK] Seq=18 Ack=5 Win=64512 Len=17
  9   20 > 10  5004 > 38360 [PSH, ACK] Seq=5 Ack=35 Win=65536 Len=4
 10   10 > 20  38360 > 5004 [PSH, ACK] Seq=35 Ack=9 Win=64512 Len=17
 11   20 > 10  5004 > 38360 [PSH, ACK] Seq=9 Ack=52 Win=65536 Len=4
 12   10 > 20  38360 > 5004 [PSH, ACK] Seq=52 Ack=13 Win=64512 Len=17
 13   20 > 10  5004 > 38360 [PSH, ACK] Seq=13 Ack=69 Win=65536 Len=4
 14   10 > 20  38360 > 5004 [FIN, ACK] Seq=69 Ack=17 Win=64512 Len=0
 15   20 > 10  5004 > 38360 [FIN, ACK] Seq=17 Ack=70 Win=65536 Len=0
 16   10 > 20  38360 > 5004 [ACK] Seq=70 Ack=18 Win=64512 Len=0
```

Packets with **Len=17** are codewords (16 bits + newline); **Len=4** packets are `ACK`/`NAK` + newline. Follow TCP Stream shows: damaged codeword, `NAK`, correct codeword, `ACK`.
