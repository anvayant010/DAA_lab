# Experiment 9: Dynamic routing with RIP - Cisco Packet Tracer
No C++ code and no Wireshark in this experiment.

**Goal:** three routers learn each other's networks automatically using RIP version 2, so every PC can ping every other PC.

## Theory in brief
- **RIP** (Routing Information Protocol) is a **distance-vector** protocol based on the Bellman-Ford algorithm. Each router periodically tells its neighbours its routing table, and chooses the route with the fewest **hops**.
- **Metric = hop count.** Maximum 15 hops; **16 means unreachable**.
- Update timer 30 s (invalid 180 s, flush 240 s). RIPv2 sends updates to multicast **224.0.0.9** over UDP port 520. Administrative distance 120.
- **Loop prevention:** split horizon, route poisoning, hold-down timers.
- **RIPv2** carries subnet masks (classless, supports /30). RIPv1 does not.
- `no auto-summary` stops RIP summarising networks to their classful boundary, which would break our /30 links and 192.168 networks.

| | RIP | OSPF |
|---|---|---|
| Type | Distance vector | Link state |
| Metric | Hops | Cost |
| Convergence | Slow | Fast |
| Best for | Small networks | Larger networks |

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

## 6. If you reuse the OSPF project
OSPF has a lower administrative distance (110) than RIP (120), so it would win. Either start a **new** project and rebuild sections 2 to 5, or on each router run `configure terminal`, `no router ospf 1`, `end`.

## 7. Configure RIP
Open each router's CLI and paste its block.

**R1**
```cisco
enable
configure terminal
router rip
 version 2
 no auto-summary
 network 192.168.1.0
 network 10.0.0.0
 passive-interface gigabitEthernet 0/0
end
copy running-config startup-config
```
**R2**
```cisco
enable
configure terminal
router rip
 version 2
 no auto-summary
 network 192.168.2.0
 network 10.0.0.0
 passive-interface gigabitEthernet 0/0
end
copy running-config startup-config
```
**R3**
```cisco
enable
configure terminal
router rip
 version 2
 no auto-summary
 network 192.168.3.0
 network 10.0.0.0
 passive-interface gigabitEthernet 0/0
end
copy running-config startup-config
```

What the commands mean:
- `router rip` / `version 2`: start RIP and use version 2.
- `no auto-summary`: keep the exact subnets.
- `network 192.168.1.0`: RIP runs on every interface in that network and advertises it. `network 10.0.0.0` covers both /30 links (RIP uses the classful network address 10.0.0.0).
- `passive-interface gigabitEthernet 0/0`: do not send RIP updates toward the PC LAN.

## 8. Wait for convergence
RIP sends updates every 30 seconds. Click **Fast Forward Time** a few times, or wait about a minute.

## 9. Verify (take a screenshot of each)

| Command | What you should see |
|---|---|
| `show ip route` | Codes with **R** for RIP-learned networks, **C** for connected |
| `show ip protocols` | Routing Protocol is "rip", version 2, auto-summary off, networks listed, update timers |
| `show ip rip database` | RIP routes and hop counts (if available in your Packet Tracer version) |
| `debug ip rip` | A live view of RIP updates being sent and received; stop it with `undebug all` |

Expected on R1 (`show ip route`, RIP lines only):

```
R    192.168.2.0/24 [120/1] via 10.0.12.2, 00:00:12, GigabitEthernet0/1
R    192.168.3.0/24 [120/1] via 10.0.13.2, 00:00:15, GigabitEthernet0/2
R    10.0.23.0/30 [120/1] via 10.0.12.2, 00:00:12, GigabitEthernet0/1
                  [120/1] via 10.0.13.2, 00:00:15, GigabitEthernet0/2
```
`[120/1]` = administrative distance 120, **1 hop**. (The timer values will differ.)

## 10. Test connectivity
On PC1 > **Desktop** > **Command Prompt**:

| Command | Expect |
|---|---|
| `ping 192.168.2.10` | Replies from PC2 (first try may time out; repeat) |
| `ping 192.168.3.10` | Replies from PC3 |
| `tracert 192.168.3.10` | Hops: 192.168.1.1 (R1), 10.0.13.2 (R3), 192.168.3.10 |

## 11. Failover test
1. On R1 CLI: `enable`, `configure terminal`, `interface gigabitEthernet 0/2`, `shutdown`, `end`.
2. Wait up to 30 seconds (or Fast Forward), then `show ip route`. The route to 192.168.3.0/24 is now `[120/2] via 10.0.12.2`: two hops (R2 then R3).
3. `ping 192.168.3.10` from PC1 still works.
4. Restore: `configure terminal`, `interface gigabitEthernet 0/2`, `no shutdown`, `end`.

## 12. Common problems
| Problem | Fix |
|---|---|
| No R routes | Wait 30 to 60 s; check `network` statements and that `version 2` is set on all three routers |
| Routes show for some networks only | A router is missing a `network` line, or a link light is red |
| OSPF routes still present | Remove OSPF (section 6) |
| Ping fails but routes exist | Check PC gateways and masks |

## 13. Finish
Save as `Exp9_RIP.pkt`. Screenshots: topology with green lights, `show ip route` and `show ip protocols` on each router, ping and tracert results, and the failover result.
