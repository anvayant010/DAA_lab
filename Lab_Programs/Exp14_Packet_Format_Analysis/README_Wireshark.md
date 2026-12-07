# Experiment 14: Analyse Ethernet, IP, TCP and UDP packet formats - Wireshark steps
No C++ code in this experiment. Do it for **wired** and **wireless** networks in **peer-to-peer** mode.

## Step 1 - generate traffic
Use the programs from other experiments between two PCs (or one PC on loopback):
- **TCP traffic:** Experiment 10 (`hello server 7000` / `hello client <ip> 7000`).
- **UDP traffic:** Experiment 19 (`uchat`) or Experiment 13.
- Also `ping <ip>` for ICMP.

## Step 2 - capture
1. Wired: connect two PCs by cable or via a switch, give static IPs (e.g. 192.168.1.1 and 192.168.1.2, mask 255.255.255.0), double-click the **Ethernet** interface in Wireshark.
2. Wireless: join both PCs to the same Wi-Fi (or a phone hotspot) and double-click **Wi-Fi**.
3. Filters to try: `tcp`, `udp`, `icmp`, `arp`, `ip.addr == 192.168.1.2`.
4. Stop and save as `exp14_wired.pcapng` / `exp14_wireless.pcapng`.

## Step 3 - read each layer (click a packet, expand layers in the middle pane)
**Ethernet II frame**
| Field | Size | Meaning |
|---|---|---|
| Destination MAC | 6 B | Next device's hardware address |
| Source MAC | 6 B | Sender's hardware address |
| Type | 2 B | 0x0800 = IPv4, 0x0806 = ARP, 0x86DD = IPv6 |
| Payload | 46-1500 B | The IP packet |
| FCS | 4 B | CRC-32 (normally not shown by Wireshark) |

**IPv4 header (20 bytes without options):** Version (4 bits) | IHL (4) | DSCP/ECN (8) | Total length (16) | Identification (16) | Flags (3) | Fragment offset (13) | TTL (8) | Protocol (8; 1 ICMP, 6 TCP, 17 UDP) | Header checksum (16) | Source IP (32) | Destination IP (32).

**TCP header (20 bytes without options):** Source port (16) | Destination port (16) | Sequence number (32) | Acknowledgment number (32) | Data offset (4) | Reserved | Flags (URG ACK PSH RST SYN FIN) | Window (16) | Checksum (16) | Urgent pointer (16).

**UDP header (8 bytes):** Source port (16) | Destination port (16) | Length (16) | Checksum (16).

## Step 4 - decode one packet byte by byte
Select a TCP data packet and read the **bottom hex pane**. Example frame (Experiment 10, "Hello from Client!", 84 bytes):
```

```
| Bytes (hex) | Field | Value |
|---|---|---|
| first 6 | Destination MAC | |
| next 6 | Source MAC | |
| `08 00` | EtherType | IPv4 |
| `45` | Version / IHL | 4 / 5 words = 20 bytes |
| `00 46` | Total length | 70 |
| `40 00` | Flags / offset | Don't Fragment |
| `40` | TTL | 64 |
| `06` | Protocol | TCP |
| `c0 a8 01 0a` | Source IP | 192.168.1.10 |
| `c0 a8 01 14` | Destination IP | 192.168.1.20 |
| next 2 | Source port | e.g. 33088 |
| `1b 58` | Destination port | 7000 |
| `80` | TCP data offset | 8 words = 32 bytes |
| `18` | TCP flags | PSH + ACK |
| last 18 | Data | "Hello from Client!" |

Check: 14 (Ethernet) + 20 (IP) + 32 (TCP) + 18 (data) = **84 bytes**, the frame length Wireshark reports.
Note: checksums in a capture taken on the sending PC can look wrong because of **checksum offloading**; this is normal.

## Step 5 - wired vs wireless
| | Wired (802.3) | Wireless (802.11) |
|---|---|---|
| MAC addresses | 2 | 3 (sometimes 4) |
| Medium access | CSMA/CD (full duplex avoids collisions) | CSMA/CA with ACK frames |
| Extra fields | none | Frame control, duration, sequence control |
| Extra frames | ARP, STP | Beacon, probe, authentication |
| Encryption | usually none | WPA2/WPA3 |
| IP / TCP / UDP headers | same | same |

In normal mode Wireshark shows Wi-Fi traffic as ordinary Ethernet frames. To see real 802.11 headers you need **monitor mode**, supported only by some adapters (easiest on Linux). Capture only on networks you are allowed to test. **Fiddler** is an HTTP/HTTPS proxy and will not show these raw packets; use Wireshark.

## What to screenshot
One packet each of Ethernet, IPv4, TCP and UDP with all layers expanded, for both wired and wireless.
