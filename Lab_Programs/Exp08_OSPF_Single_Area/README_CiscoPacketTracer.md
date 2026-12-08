# Experiment 8: Dynamic routing with single-area OSPFv2 - Cisco Packet Tracer
No C++ code and no Wireshark in this experiment.

**Goal:** three routers learn each other's networks automatically using OSPF, so every PC can ping every other PC.

## Theory in brief
- **OSPF** (Open Shortest Path First) is a **link-state** routing protocol. Every router tells all the others about its links (LSAs). All routers then hold the same map (the link-state database) and each runs **Dijkstra's shortest-path algorithm** on it.
- **Metric = cost** = 100 Mbps / interface bandwidth, minimum 1. Gigabit links have cost 1.
- **Single area** means every link is in **area 0**, the backbone.
- Packets: Hello (every 10 s, finds neighbours; dead time 40 s), DBD, LSR, LSU, LSAck. Multicast address 224.0.0.5. Administrative distance 110.
- Neighbour states: Down, Init, 2-Way, ExStart, Exchange, Loading, **Full**.
- **Wildcard mask** is the inverse of the subnet mask: /24 (255.255.255.0) becomes `0.0.0.255`; /30 (255.255.255.252) becomes `0.0.0.3`.

## 0. Packet Tracer basics (read once, applies to every experiment)

**Get it:** Cisco Packet Tracer is free. Go to netacad.com, create a free Cisco Networking Academy account, open *Resources > Download Packet Tracer*, install it, start it and sign in. (Your lab PC may already have it.)

**Screen layout**
- **Workspace:** the big white area in the middle where you build the network.
- **Device-type bar:** bottom-left row of icons (Network Devices, End Devices, Components, Connections, ...).
- **Device list:** the panel just to its right. It changes with the icon you click.
- **Realtime / Simulation toggle:** bottom-right corner. Stay in *Realtime* unless told otherwise.
- **Fast Forward Time:** a small button in the bottom bar next to the clock. It speeds up timers (useful for routing protocols).

**Placing a device:** click the category icon, click the sub-category, then **drag** the model into the workspace.
- Router: *Network Devices > Routers >* **2911**.
- Switch: *Network Devices > Switches >* **2960**.
- PC: *End Devices >* **PC**.

**Connecting a cable**
1. Click the **Connections** icon (the orange lightning bolt / cable symbol).
2. Click the cable type shown in the instructions (do **not** use the lightning bolt "Automatically Choose" cable, it can pick the wrong one):
   - **Copper Straight-Through** (solid black line).
   - **Copper Cross-Over** (dashed black line).
3. Click the **first device**, choose the port from the pop-up list.
4. Click the **second device**, choose the port from its pop-up list.
5. Press **Esc** to stop placing cables.

**Link lights** (the small dots at each end of a cable)
- **Red** = link down. On a router this usually means the interface is still `shutdown`; fix with `no shutdown`.
- **Amber** on a switch port = the switch is starting up; wait about 30 seconds.
- **Green** = link up.

**Setting a PC's address:** click the PC > **Desktop** tab > **IP Configuration** > select **Static** > type *IP Address*, *Subnet Mask*, *Default Gateway* > close the window (it saves automatically). Packet Tracer fills in a default mask; change it if the instructions give a different one.

**Typing commands on a router or switch**
1. Click the device > **CLI** tab.
2. If you see `Would you like to enter the initial configuration dialog? [yes/no]:` type `no` and press Enter.
3. Press Enter once more. You get a prompt like `Router>`.
4. Type the commands exactly as written, one line at a time. You can paste a whole block.
5. `enable` moves to privileged mode (`Router#`). `configure terminal` moves to configuration mode (`Router(config)#`). `end` or `exit` steps back out.
6. When you run `copy running-config startup-config` and it asks `Destination filename [startup-config]?`, press Enter.

**Testing from a PC:** click the PC > **Desktop** > **Command Prompt**. Use `ping <ip>` and `tracert <ip>`.

**Save your work:** *File > Save As* and save a `.pkt` file. Take screenshots with the *Snipping Tool* (Windows key + Shift + S).

## 1. What we are building

```
  PC1 ---- R1 ====== 10.0.12.0/30 ====== R2 ---- PC2
            \                           /
         10.0.13.0/30              10.0.23.0/30
              \                       /
                        R3 ---- PC3
```

| Device | Port | Connects to | IP address | Mask |
|---|---|---|---|---|
| PC1 | FastEthernet0 | R1 Gig0/0 | 192.168.1.10 | 255.255.255.0 (gateway 192.168.1.1) |
| PC2 | FastEthernet0 | R2 Gig0/0 | 192.168.2.10 | 255.255.255.0 (gateway 192.168.2.1) |
| PC3 | FastEthernet0 | R3 Gig0/0 | 192.168.3.10 | 255.255.255.0 (gateway 192.168.3.1) |
| R1 | Gig0/0 | PC1 | 192.168.1.1 | 255.255.255.0 |
| R1 | Gig0/1 | R2 Gig0/1 | 10.0.12.1 | 255.255.255.252 |
| R1 | Gig0/2 | R3 Gig0/1 | 10.0.13.1 | 255.255.255.252 |
| R2 | Gig0/0 | PC2 | 192.168.2.1 | 255.255.255.0 |
| R2 | Gig0/1 | R1 Gig0/1 | 10.0.12.2 | 255.255.255.252 |
| R2 | Gig0/2 | R3 Gig0/2 | 10.0.23.1 | 255.255.255.252 |
| R3 | Gig0/0 | PC3 | 192.168.3.1 | 255.255.255.0 |
| R3 | Gig0/1 | R1 Gig0/2 | 10.0.13.2 | 255.255.255.252 |
| R3 | Gig0/2 | R2 Gig0/2 | 10.0.23.2 | 255.255.255.252 |

The three links between routers are small **/30** networks (2 usable addresses, one for each end).

## 2. Place the devices
1. Click **Network Devices** > **Routers** > drag **2911** into the workspace three times, in a triangle. They are named Router0, Router1, Router2; we call them R1, R2, R3.
2. Click **End Devices** > drag **PC** three times, one beside each router.

## 3. Connect the cables (all Copper Cross-Over)
Routers and PCs are the same kind of device for cabling purposes, so every link here needs a **cross-over** cable (dashed line).
1. Click **Connections** > **Copper Cross-Over**.
2. PC1 to R1: **PC1 FastEthernet0** to **R1 GigabitEthernet0/0**.
3. PC2 to R2: **PC2 FastEthernet0** to **R2 GigabitEthernet0/0**.
4. PC3 to R3: **PC3 FastEthernet0** to **R3 GigabitEthernet0/0**.
5. R1 to R2: **R1 GigabitEthernet0/1** to **R2 GigabitEthernet0/1**.
6. R1 to R3: **R1 GigabitEthernet0/2** to **R3 GigabitEthernet0/1**.
7. R2 to R3: **R2 GigabitEthernet0/2** to **R3 GigabitEthernet0/2**.
8. Press **Esc**. All the link lights are red for now; they turn green after the interface commands.

## 4. Set the PC addresses
For each PC: click it > **Desktop** > **IP Configuration** > **Static**:
- **PC1:** IP `192.168.1.10`, Mask `255.255.255.0`, Gateway `192.168.1.1`.
- **PC2:** IP `192.168.2.10`, Mask `255.255.255.0`, Gateway `192.168.2.1`.
- **PC3:** IP `192.168.3.10`, Mask `255.255.255.0`, Gateway `192.168.3.1`.

## 5. Configure the interfaces
For each router: click it > **CLI** tab > answer `no` to the initial dialog > press Enter > paste its block.

**R1**
```cisco
enable
configure terminal
hostname R1

interface gigabitEthernet 0/0
 ip address 192.168.1.1 255.255.255.0
 no shutdown
exit

interface gigabitEthernet 0/1
 ip address 10.0.12.1 255.255.255.252
 no shutdown
exit

interface gigabitEthernet 0/2
 ip address 10.0.13.1 255.255.255.252
 no shutdown
exit

end
```
**R2**
```cisco
enable
configure terminal
hostname R2

interface gigabitEthernet 0/0
 ip address 192.168.2.1 255.255.255.0
 no shutdown
exit

interface gigabitEthernet 0/1
 ip address 10.0.12.2 255.255.255.252
 no shutdown
exit

interface gigabitEthernet 0/2
 ip address 10.0.23.1 255.255.255.252
 no shutdown
exit

end
```
**R3**
```cisco
enable
configure terminal
hostname R3

interface gigabitEthernet 0/0
 ip address 192.168.3.1 255.255.255.0
 no shutdown
exit

interface gigabitEthernet 0/1
 ip address 10.0.13.2 255.255.255.252
 no shutdown
exit

interface gigabitEthernet 0/2
 ip address 10.0.23.2 255.255.255.252
 no shutdown
exit

end
```

Check the basics before going on:
1. After all three blocks all link lights should be **green** (wait a few seconds).
2. On each router run `show ip interface brief`. Every used interface must say **up / up**.
3. On R1 run `ping 10.0.12.2` (R2) and `ping 10.0.13.2` (R3). Both must reply (the first reply may time out).
At this point R1 can only reach its **directly connected** networks. Pinging PC2 from PC1 still fails. That is what the routing protocol will fix.

## 6. Configure OSPF
Now add the routing protocol. Open each router's CLI and paste its block.

**R1**
```cisco
enable
configure terminal
router ospf 1
 router-id 1.1.1.1
 network 192.168.1.0 0.0.0.255 area 0
 network 10.0.12.0 0.0.0.3 area 0
 network 10.0.13.0 0.0.0.3 area 0
 passive-interface gigabitEthernet 0/0
end
copy running-config startup-config
```
**R2**
```cisco
enable
configure terminal
router ospf 1
 router-id 2.2.2.2
 network 192.168.2.0 0.0.0.255 area 0
 network 10.0.12.0 0.0.0.3 area 0
 network 10.0.23.0 0.0.0.3 area 0
 passive-interface gigabitEthernet 0/0
end
copy running-config startup-config
```
**R3**
```cisco
enable
configure terminal
router ospf 1
 router-id 3.3.3.3
 network 192.168.3.0 0.0.0.255 area 0
 network 10.0.13.0 0.0.0.3 area 0
 network 10.0.23.0 0.0.0.3 area 0
 passive-interface gigabitEthernet 0/0
end
copy running-config startup-config
```

What the commands mean:
- `router ospf 1`: start OSPF process number 1 (the number only matters inside this router).
- `router-id 1.1.1.1`: a unique name for the router, in IP-address form.
- `network <address> <wildcard> area 0`: "run OSPF on every interface whose address falls in this range and put it in area 0". Each router lists its own LAN plus its two links.
- `passive-interface gigabitEthernet 0/0`: do not send OSPF Hellos toward the PC LAN (nobody there speaks OSPF).

## 7. Wait for OSPF to converge
Adjacencies take up to about 40 seconds. Click the **Fast Forward Time** button a few times, or just wait. You may see messages on the CLI such as `%OSPF-5-ADJCHG: ... Loading to Full`. That is good news.

## 8. Verify (take a screenshot of each)
Run on each router (type `enable` first if the prompt ends with `>`):

| Command | What you should see |
|---|---|
| `show ip ospf neighbor` | Two neighbours, each with state **FULL** (state may read FULL/BDR, FULL/DR or FULL/-) |
| `show ip route` | Codes with **O** for OSPF-learned networks, **C** for connected |
| `show ip protocols` | Routing protocol "ospf 1", router ID, networks being routed |
| `show ip ospf database` | The same list of router LSAs on all three routers |
| `show ip ospf interface brief` | All interfaces in Area 0 with cost 1 |

Expected on R1 (`show ip route`, OSPF lines only; the exact format may differ slightly):

```
O    192.168.2.0/24 [110/2] via 10.0.12.2, GigabitEthernet0/1
O    192.168.3.0/24 [110/2] via 10.0.13.2, GigabitEthernet0/2
O    10.0.23.0/30 [110/2] via 10.0.12.2, GigabitEthernet0/1
                  [110/2] via 10.0.13.2, GigabitEthernet0/2
```
`[110/2]` = administrative distance 110, total cost 2 (two links to cross).

## 9. Test connectivity
On PC1 > **Desktop** > **Command Prompt**:

| Command | Expect |
|---|---|
| `ping 192.168.2.10` | Replies from PC2 (first try may time out while ARP runs; repeat) |
| `ping 192.168.3.10` | Replies from PC3 |
| `tracert 192.168.2.10` | Hops: 192.168.1.1 (R1), 10.0.12.2 (R2), 192.168.2.10 |

## 10. Failover test (shows OSPF is dynamic)
1. On R1 CLI: `enable`, `configure terminal`, `interface gigabitEthernet 0/2`, `shutdown`, `end`.
2. Wait a few seconds, then run `show ip route`. The route to 192.168.3.0/24 now goes **via 10.0.12.2** with cost **3** (R1 to R2 to R3). The network healed itself.
3. `ping 192.168.3.10` from PC1 still works.
4. Restore: `configure terminal`, `interface gigabitEthernet 0/2`, `no shutdown`, `end`. The direct route returns with cost 2.

## 11. Optional: watch OSPF packets in Simulation mode
1. Click **Simulation** (bottom-right toggle).
2. Click **Edit Filters**, click **Show None** (or untick all), then tick only **OSPF**.
3. Click **Play** or **Capture / Forward**. Hello and LS Update packets appear as envelopes. Click one to see its fields.
4. Switch back to **Realtime**.

## 12. Common problems
| Problem | Fix |
|---|---|
| No neighbours shown | Check cable lights are green, interfaces are up/up, and the `network` statements and wildcard masks are correct |
| Neighbour stuck in INIT or EXSTART | Fix mismatched mask, or re-check `no shutdown` on both ends |
| `show ip route` has no O routes | Wait or Fast Forward; verify the `network` lines include each interface's address |
| Ping to a PC fails but routers see each other | Check the PC's IP, mask and gateway |
| `%` error on a command | Check spelling and that you are in the right mode (`configure terminal` first) |

## 13. Finish
Save as `Exp8_OSPF.pkt`. Screenshots: topology with green lights, `show ip ospf neighbor`, `show ip route` on each router, successful pings and tracert, and the failover result.
