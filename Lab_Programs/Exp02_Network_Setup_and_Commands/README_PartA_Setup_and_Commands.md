# Experiment 2(a): Small networks and networking commands
No C++ code, Wireshark or Packet Tracer here. Part B (Cisco Packet Tracer) is in `README_CiscoPacketTracer.md`.

# Part A - Wired and wireless network of 2 to 4 computers

**Requirements:** 2-4 PCs with LAN cards, a switch (or hub), a wireless access point, Cat5e/Cat6 cable, RJ-45 connectors, crimping tool, cable tester.

| Device | Layer | Role |
|---|---|---|
| Hub | 1 | Repeats bits to every port (one collision domain) |
| Switch | 2 | Learns MAC addresses, forwards only to the right port |
| Access point | 2 | Joins Wi-Fi clients to the wired LAN |
| Router | 3 | Moves packets between different IP networks |

## A1. Install the LAN card
1. Shut down, unplug the PC, touch the metal case to discharge static.
2. Insert the NIC into a free PCI/PCIe slot and screw it in (skip if the NIC is on the motherboard).
3. Boot, install the driver, then check **Device Manager > Network adapters**.

## A2. Prepare the cable
1. Strip about 3 cm of the outer jacket.
2. Untwist the 4 pairs and arrange them in order, left to right, clip side away from you.

| Pin | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **T568A** | W/Green | Green | W/Orange | Blue | W/Blue | Orange | W/Brown | Brown |
| **T568B** | W/Orange | Orange | W/Green | Blue | W/Blue | Green | W/Brown | Brown |

3. Trim flat (about 1.3 cm exposed), push fully into the RJ-45 plug, crimp.
4. Repeat on the other end and test with a cable tester (LEDs 1 to 8 light in order).

| Cable | Ends | Use |
|---|---|---|
| Straight-through | B to B | PC to switch |
| Crossover | A to B | PC to PC (older devices) |

## A3. Wired network
1. Connect every PC to the switch with straight-through cables.
2. On each PC: **Settings > Network & Internet > Ethernet > IP assignment > Edit > Manual > IPv4**.

| PC | IP address | Subnet mask |
|---|---|---|
| PC1 | 192.168.1.1 | 255.255.255.0 |
| PC2 | 192.168.1.2 | 255.255.255.0 |
| PC3 | 192.168.1.3 | 255.255.255.0 |
| PC4 | 192.168.1.4 | 255.255.255.0 |

3. Test: `ping 192.168.1.2` from PC1. If it times out, allow **File and Printer Sharing (Echo Request - ICMPv4-In)** in Windows Defender Firewall.

## A4. Wireless network (access point)
1. Connect a PC to the AP by cable and open its admin page (address is printed on the device, e.g. `192.168.1.1`).
2. Set the **SSID** and a **WPA2/WPA3 password**, pick channel 1, 6 or 11.
3. Enable DHCP, or note the static range.
4. Connect the AP's LAN port to the switch.
5. Join the Wi-Fi from each laptop, run `ipconfig`, and ping the other devices.
If wireless clients cannot ping each other, turn off **AP isolation**.

## A5. Networking commands (Windows)
| Command | Example | Purpose |
|---|---|---|
| ping | `ping 192.168.1.2`, `ping -n 10 google.com` | Reachability and round-trip time |
| pathping | `pathping google.com` | Route plus packet loss per hop |
| ipconfig | `ipconfig /all`, `ipconfig /release`, `ipconfig /renew` | Interface settings |
| arp | `arp -a` | IP to MAC cache |
| netstat | `netstat -ano`, `netstat -r` | Connections, listening ports, routes |
| nbtstat | `nbtstat -n`, `nbtstat -A 192.168.1.2` | NetBIOS names |
| nslookup | `nslookup google.com` | Ask DNS |
| route | `route print` | Routing table |
| tracert | `tracert google.com` | Hops to a destination (uses TTL) |
| nmap | `nmap -sn 192.168.1.0/24`, `nmap 192.168.1.2` | Find hosts and open ports (install from nmap.org) |

Linux equivalents: `ifconfig` / `ip a`, `traceroute`, `mtr`, `ip neigh`, `ss -tulnp`, `ip route`.
Take a screenshot of each command's output. `ping`, `tracert`, `nslookup` to websites need internet.
