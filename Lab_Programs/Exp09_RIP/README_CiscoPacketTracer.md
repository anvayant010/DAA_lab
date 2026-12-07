# Experiment 9: Dynamic routing with RIP - Cisco Packet Tracer steps
No C++ code and no Wireshark in this experiment.

**Theory in brief:** RIP is a distance-vector protocol (Bellman-Ford). Metric = hop count, maximum 15 (16 = unreachable). Updates every 30 s to 224.0.0.9 (RIPv2, UDP port 520). Administrative distance 120. Loop prevention: split horizon, route poisoning, hold-down timers.

## Topology and addressing
```
 PC1 ---- R1 ----10.0.12.0/30---- R2 ---- PC2
          \                      /
        10.0.13.0/30      10.0.23.0/30
            \                  /
                  R3 ---- PC3
```
| Device | Interface | Address | Connects to |
|---|---|---|---|
| R1 | G0/0 | 192.168.1.1/24 | PC1 (192.168.1.10, gw 192.168.1.1) |
| R1 | G0/1 | 10.0.12.1/30 | R2 G0/1 |
| R1 | G0/2 | 10.0.13.1/30 | R3 G0/1 |
| R2 | G0/0 | 192.168.2.1/24 | PC2 (192.168.2.10, gw 192.168.2.1) |
| R2 | G0/1 | 10.0.12.2/30 | R1 G0/1 |
| R2 | G0/2 | 10.0.23.1/30 | R3 G0/2 |
| R3 | G0/0 | 192.168.3.1/24 | PC3 (192.168.3.10, gw 192.168.3.1) |
| R3 | G0/1 | 10.0.13.2/30 | R1 G0/2 |
| R3 | G0/2 | 10.0.23.2/30 | R2 G0/2 |

## Build
1. Place three **2911** routers and three PCs.
2. Use **Copper Cross-Over** cables for router-to-router and router-to-PC links (no switch is used).
3. Set each PC's IP, mask 255.255.255.0 and gateway as in the table (Desktop > IP Configuration).
4. Configure interfaces (below), then the routing protocol, then verify.

## Step 1 - interface addressing (CLI tab of each router)
**R1**
```cisco
enable
configure terminal
hostname R1
interface g0/0
 ip address 192.168.1.1 255.255.255.0
 no shutdown
interface g0/1
 ip address 10.0.12.1 255.255.255.252
 no shutdown
interface g0/2
 ip address 10.0.13.1 255.255.255.252
 no shutdown
exit
```
**R2**
```cisco
enable
configure terminal
hostname R2
interface g0/0
 ip address 192.168.2.1 255.255.255.0
 no shutdown
interface g0/1
 ip address 10.0.12.2 255.255.255.252
 no shutdown
interface g0/2
 ip address 10.0.23.1 255.255.255.252
 no shutdown
exit
```
**R3**
```cisco
enable
configure terminal
hostname R3
interface g0/0
 ip address 192.168.3.1 255.255.255.0
 no shutdown
interface g0/1
 ip address 10.0.13.2 255.255.255.252
 no shutdown
interface g0/2
 ip address 10.0.23.2 255.255.255.252
 no shutdown
exit
```
Check with `show ip interface brief` (all up/up), then `ping` the neighbour's address.

## Step 2 - RIPv2
Use fresh routers, or remove OSPF first with `no router ospf 1` (OSPF would be preferred over RIP).
**R1**
```cisco
router rip
 version 2
 no auto-summary
 network 192.168.1.0
 network 10.0.0.0
 passive-interface g0/0
end
copy running-config startup-config
```
**R2**
```cisco
router rip
 version 2
 no auto-summary
 network 192.168.2.0
 network 10.0.0.0
 passive-interface g0/0
end
copy running-config startup-config
```
**R3**
```cisco
router rip
 version 2
 no auto-summary
 network 192.168.3.0
 network 10.0.0.0
 passive-interface g0/0
end
copy running-config startup-config
```

## Step 3 - verify
| Command | Expect |
|---|---|
| `show ip route` | Remote networks marked **R** |
| `show ip protocols` | Version 2, timers, advertised networks |
| `debug ip rip` | Updates sent/received every 30 s (stop with `undebug all`) |
| PC1 `ping 192.168.2.10` and `192.168.3.10` | Replies |

Expected on R1 (`show ip route rip`, trimmed):
```
R    10.0.23.0/30 [120/1] via 10.0.12.2, GigabitEthernet0/1
                  [120/1] via 10.0.13.2, GigabitEthernet0/2
R    192.168.2.0/24 [120/1] via 10.0.12.2, GigabitEthernet0/1
R    192.168.3.0/24 [120/1] via 10.0.13.2, GigabitEthernet0/2
```
## Step 4 - failover test
Shut down R1 `g0/2`. After convergence R1 reaches 192.168.3.0/24 with `[120/2] via 10.0.12.2`.
Screenshot: topology, `show ip route`, `show ip protocols`, ping results.
