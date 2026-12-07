# Experiment 8: Single-area OSPFv2 - Cisco Packet Tracer steps
No C++ code and no Wireshark in this experiment.

**Theory in brief:** OSPF is a link-state protocol. Routers flood LSAs, build the same database, and run Dijkstra's SPF. Metric = cost (100 Mbps reference bandwidth / interface bandwidth). Administrative distance 110. Single area means every link is in **area 0**. Hello 10 s, Dead 40 s. Neighbour states: Down, Init, 2-Way, ExStart, Exchange, Loading, Full.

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

## Step 2 - OSPF
Note: OSPF uses **wildcard masks** (255.255.255.252 becomes 0.0.0.3).
**R1**
```cisco
router ospf 1
 router-id 1.1.1.1
 network 192.168.1.0 0.0.0.255 area 0
 network 10.0.12.0 0.0.0.3 area 0
 network 10.0.13.0 0.0.0.3 area 0
 passive-interface g0/0
end
copy running-config startup-config
```
**R2**
```cisco
router ospf 1
 router-id 2.2.2.2
 network 192.168.2.0 0.0.0.255 area 0
 network 10.0.12.0 0.0.0.3 area 0
 network 10.0.23.0 0.0.0.3 area 0
 passive-interface g0/0
end
copy running-config startup-config
```
**R3**
```cisco
router ospf 1
 router-id 3.3.3.3
 network 192.168.3.0 0.0.0.255 area 0
 network 10.0.13.0 0.0.0.3 area 0
 network 10.0.23.0 0.0.0.3 area 0
 passive-interface g0/0
end
copy running-config startup-config
```

## Step 3 - verify
| Command | Expect |
|---|---|
| `show ip ospf neighbor` | Two neighbours per router, state FULL |
| `show ip route` | Remote networks marked **O** |
| `show ip ospf database` | Same database on every router |
| `show ip ospf interface brief` | Area 0, cost 1 on Gigabit ports |
| PC1 `ping 192.168.2.10` and `192.168.3.10` | Replies |
| PC1 `tracert 192.168.2.10` | Path through R1 and R2 |

Expected on R1 (`show ip route ospf`, trimmed):
```
O    10.0.23.0/30 [110/2] via 10.0.12.2, GigabitEthernet0/1
                  [110/2] via 10.0.13.2, GigabitEthernet0/2
O    192.168.2.0/24 [110/2] via 10.0.12.2, GigabitEthernet0/1
O    192.168.3.0/24 [110/2] via 10.0.13.2, GigabitEthernet0/2
```
## Step 4 - failover test
On R1: `configure terminal`, `interface g0/2`, `shutdown`. The route to 192.168.3.0/24 now goes `[110/3] via 10.0.12.2`. Restore with `no shutdown`.
**Simulation mode:** switch to Simulation (bottom right), filter on OSPF, and press Play to watch Hello and LS Update packets.
Screenshot: topology, `show ip ospf neighbor`, `show ip route`, ping results.
