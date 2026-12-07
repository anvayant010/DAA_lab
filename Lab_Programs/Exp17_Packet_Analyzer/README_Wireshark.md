# Experiment 17: Program to analyse Ethernet, IP, TCP, UDP packets from a Wireshark capture
Program: `exp17_packet_analyzer.cpp` reads a `.pcap` file and decodes the Ethernet, IPv4, TCP and UDP headers by itself (no library needed).

## Step 1 - capture and save in pcap format
1. In Wireshark capture some traffic (run Experiment 10 or 19, or just `ping`).
   - Prefer the **Ethernet / Wi-Fi** interface for the full Ethernet header.
   - A loopback capture also works: the program then shows a *Null/Loopback* header (no MAC addresses).
2. Stop the capture. Choose **File > Save As**.
3. Set **Save as type** to **Wireshark/tcpdump/... - pcap** (NOT pcapng). Name it `capture.pcap`.

## Step 2 - build (Windows, MinGW)
```bat
g++ -std=c++17 exp17_packet_analyzer.cpp -o analyze.exe -lws2_32
```

Use MinGW-w64 (e.g. from MSYS2, or the one inside Code::Blocks). Choose the *posix* thread model if you are asked. Linux/macOS users: drop `.exe` and `-lws2_32`.

## Step 3 - run
```bat
analyze capture.pcap 10
```
The number is how many packets to decode (default 5).

## Sample output
```
========== Packet 1 (74 bytes) ==========
  [Ethernet II]
    Destination  32:41:60:c0:c3:c0
    Source       0a:33:b3:09:4b:f3
    EtherType    0x0800
  [IPv4]
    Version/IHL  4 / 20 bytes
    Total length 60
    Ident        0x9fbf
    Flags        DF=1 MF=0  offset=0
    TTL          64
    Protocol     6
    Checksum     0x178e
    Source       192.168.1.10
    Destination  192.168.1.20
  [TCP]
    Ports        39350 -> 7000
    Sequence     3540268474
    Ack number   0
    Header len   40 bytes
    Flags        SYN 
    Window       64240
    Checksum     0x839d

========== Packet 2 (74 bytes) ==========
  [Ethernet II]
    Destination  0a:33:b3:09:4b:f3
    Source       32:41:60:c0:c3:c0
    EtherType    0x0800
  [IPv4]
    Version/IHL  4 / 20 bytes
    Total length 60
    Ident        0x0000
    Flags        DF=1 MF=0  offset=0
    TTL          64
    Protocol     6
    Checksum     0xb74d
    Source       192.168.1.20
    Destination  192.168.1.10
  [TCP]
    Ports        7000 -> 39350
    Sequence     3773238805
    Ack number   3540268475
    Header len   40 bytes
    Flags        SYN ACK 
    Window       65160
    Checksum     0x839d
```
## Step 4 - compare with Wireshark
Open the same file in Wireshark and check that every field matches (MACs, IP addresses, TTL, ports, sequence numbers, flags). Screenshot both side by side.

## How it works
A pcap file = 24-byte global header, then for each packet a 16-byte record header followed by the raw frame. The program reads the frame at fixed offsets: Ethernet 14 bytes, then IPv4 header (length = IHL x 4), then TCP (data offset x 4) or UDP (8 bytes). Multi-byte fields are big-endian.
Limits: classic pcap only, Ethernet or loopback link types, IPv4 decoding only.
