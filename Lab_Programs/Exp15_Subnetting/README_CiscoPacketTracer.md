# Experiment 15: Subnetting and IP addressing - Cisco Packet Tracer steps
No C++ code and no Wireshark in this experiment.

## Theory
An IPv4 address = network part + host part; the mask marks the boundary. Borrowing host bits makes subnets.
- Subnets = 2^(borrowed bits). Usable hosts = 2^(host bits) - 2. Block size = 256 - interesting mask octet.

## Example 1 - FLSM: 192.168.10.0/24 into 4 subnets (borrow 2 bits, /26, mask 255.255.255.192)
| Subnet | Network | First host | Last host | Broadcast |
|---|---|---|---|---|
| 1 | 192.168.10.0 | .1 | .62 | .63 |
| 2 | 192.168.10.64 | .65 | .126 | .127 |
| 3 | 192.168.10.128 | .129 | .190 | .191 |
| 4 | 192.168.10.192 | .193 | .254 | .255 |

## Example 2 - VLSM (this is the one we build): needs 100, 50, 25 and 2 hosts
| Segment | Needs | Prefix / mask | Network | Usable range | Broadcast |
|---|---|---|---|---|---|
| LAN A | 100 | /25, 255.255.255.128 | 192.168.10.0 | .1 - .126 | .127 |
| LAN B | 50 | /26, 255.255.255.192 | 192.168.10.128 | .129 - .190 | .191 |
| LAN C | 25 | /27, 255.255.255.224 | 192.168.10.192 | .193 - .222 | .223 |
| WAN (R1-R2) | 2 | /30, 255.255.255.252 | 192.168.10.224 | .225 - .226 | .227 |

## Topology
```
 PC-A ---- R1 (G0/0)
 PC-B ---- R1 (G0/1)
           R1 (G0/2) ---- 192.168.10.224/30 ---- R2 (G0/1)
                                                 R2 (G0/0) ---- PC-C
```
| Device | Interface | IP / mask | Gateway |
|---|---|---|---|
| PC-A | NIC | 192.168.10.10 / 255.255.255.128 | 192.168.10.1 |
| PC-B | NIC | 192.168.10.140 / 255.255.255.192 | 192.168.10.129 |
| PC-C | NIC | 192.168.10.200 / 255.255.255.224 | 192.168.10.193 |
| R1 | G0/0 | 192.168.10.1 / 255.255.255.128 | |
| R1 | G0/1 | 192.168.10.129 / 255.255.255.192 | |
| R1 | G0/2 | 192.168.10.225 / 255.255.255.252 | |
| R2 | G0/1 | 192.168.10.226 / 255.255.255.252 | |
| R2 | G0/0 | 192.168.10.193 / 255.255.255.224 | |

## Build
1. Place two **2911** routers and three PCs. Use **Copper Cross-Over** cables (PC to router, router to router).
2. R1: G0/0 to PC-A, G0/1 to PC-B, G0/2 to R2 G0/1. R2: G0/0 to PC-C.
3. Set the PC addresses from the table (Desktop > IP Configuration).

## Router configuration
**R1**
```cisco
enable
configure terminal
hostname R1
interface g0/0
 ip address 192.168.10.1 255.255.255.128
 no shutdown
interface g0/1
 ip address 192.168.10.129 255.255.255.192
 no shutdown
interface g0/2
 ip address 192.168.10.225 255.255.255.252
 no shutdown
exit
ip route 192.168.10.192 255.255.255.224 192.168.10.226
end
copy running-config startup-config
```
**R2**
```cisco
enable
configure terminal
hostname R2
interface g0/0
 ip address 192.168.10.193 255.255.255.224
 no shutdown
interface g0/1
 ip address 192.168.10.226 255.255.255.252
 no shutdown
exit
ip route 192.168.10.0 255.255.255.128 192.168.10.225
ip route 192.168.10.128 255.255.255.192 192.168.10.225
end
copy running-config startup-config
```

## Test the addressing scheme
| From | To | Expected |
|---|---|---|
| PC-A | 192.168.10.1 (own gateway) | Success |
| PC-A | PC-B (192.168.10.140) | Success |
| PC-A | PC-C (192.168.10.200) | Success; `tracert` shows R1, R2, PC-C |
| PC-C | PC-A | Success |
| PC-A with gateway removed | PC-B | Fails: no way out of its own subnet |

Also run `show ip route` on both routers (C = connected, S = static) and `show ip interface brief`.
Screenshot: topology, configs, route tables, ping and tracert results.
