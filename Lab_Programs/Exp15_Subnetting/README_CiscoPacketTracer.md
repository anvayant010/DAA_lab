# Experiment 15: Subnetting and IP addressing - Cisco Packet Tracer
No C++ code and no Wireshark in this experiment.

**Goal:** divide one network into subnets of different sizes (VLSM), build it in Packet Tracer, and test that the addressing scheme works.

## Theory
- An IPv4 address has a **network part** and a **host part**. The subnet mask (or /prefix) shows where the boundary is.
- **Subnetting** borrows host bits to make more, smaller networks.
- **Number of subnets** = 2^(borrowed bits). **Usable hosts** = 2^(host bits) - 2 (the all-zeros address is the network address, all-ones is the broadcast).
- **Block size** = 256 - (value of the interesting mask octet). For mask .192 the block size is 64.
- **FLSM:** all subnets the same size. **VLSM:** subnets sized to need, largest first.

| Prefix | Mask | Block size | Usable hosts |
|---|---|---|---|
| /24 | 255.255.255.0 | 256 | 254 |
| /25 | 255.255.255.128 | 128 | 126 |
| /26 | 255.255.255.192 | 64 | 62 |
| /27 | 255.255.255.224 | 32 | 30 |
| /28 | 255.255.255.240 | 16 | 14 |
| /30 | 255.255.255.252 | 4 | 2 |

## Part 1: Paper work (do this first and write it in your report)

**Example 1: FLSM.** Split 192.168.10.0/24 into 4 equal subnets. Borrow 2 bits (2^2 = 4), prefix /26, mask 255.255.255.192, block size 64, 62 hosts each.

| Subnet | Network | First host | Last host | Broadcast |
|---|---|---|---|---|
| 1 | 192.168.10.0 | 192.168.10.1 | 192.168.10.62 | 192.168.10.63 |
| 2 | 192.168.10.64 | 192.168.10.65 | 192.168.10.126 | 192.168.10.127 |
| 3 | 192.168.10.128 | 192.168.10.129 | 192.168.10.190 | 192.168.10.191 |
| 4 | 192.168.10.192 | 192.168.10.193 | 192.168.10.254 | 192.168.10.255 |

**Example 2: VLSM (the one we build).** From 192.168.10.0/24 we need LAN A with 100 hosts, LAN B with 50, LAN C with 25, and one WAN link with 2.

Steps: sort largest first. 100 hosts needs 7 host bits (2^7 - 2 = 126), so /25. 50 hosts needs 6 bits (62), so /26. 25 hosts needs 5 bits (30), so /27. The link needs 2 bits (2 usable), so /30. Allocate one after another without overlap:

| Segment | Needs | Prefix / mask | Network | Usable range | Broadcast |
|---|---|---|---|---|---|
| LAN A | 100 | /25, 255.255.255.128 | 192.168.10.0 | .1 to .126 | .127 |
| LAN B | 50 | /26, 255.255.255.192 | 192.168.10.128 | .129 to .190 | .191 |
| LAN C | 25 | /27, 255.255.255.224 | 192.168.10.192 | .193 to .222 | .223 |
| WAN R1-R2 | 2 | /30, 255.255.255.252 | 192.168.10.224 | .225 to .226 | .227 |

The addresses from .228 to .255 are still free for future use.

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
  PC-A -- R1 Gig0/0
  PC-B -- R1 Gig0/1
           R1 Gig0/2 ==== 192.168.10.224/30 ==== R2 Gig0/1
                                                 R2 Gig0/0 -- PC-C
```

| Device | Port | Connects to | IP address | Mask | Gateway |
|---|---|---|---|---|---|
| PC-A | FastEthernet0 | R1 Gig0/0 | 192.168.10.10 | 255.255.255.128 | 192.168.10.1 |
| PC-B | FastEthernet0 | R1 Gig0/1 | 192.168.10.140 | 255.255.255.192 | 192.168.10.129 |
| PC-C | FastEthernet0 | R2 Gig0/0 | 192.168.10.200 | 255.255.255.224 | 192.168.10.193 |
| R1 | Gig0/0 | PC-A | 192.168.10.1 | 255.255.255.128 | |
| R1 | Gig0/1 | PC-B | 192.168.10.129 | 255.255.255.192 | |
| R1 | Gig0/2 | R2 Gig0/1 | 192.168.10.225 | 255.255.255.252 | |
| R2 | Gig0/1 | R1 Gig0/2 | 192.168.10.226 | 255.255.255.252 | |
| R2 | Gig0/0 | PC-C | 192.168.10.193 | 255.255.255.224 | |

Each address is a valid usable host address inside its own subnet (for example 192.168.10.140 lies in 192.168.10.128/26, whose range is .129 to .190).

## 2. Place the devices
1. Click **Network Devices** > **Routers** > drag **2911** twice (R1 left, R2 right).
2. Click **End Devices** > drag **PC** three times: two beside R1, one beside R2. You can rename them: click the PC > **Config** tab > *Display Name* `PC-A`, etc.

## 3. Connect the cables (all Copper Cross-Over)
1. Click **Connections** > **Copper Cross-Over**.
2. **PC-A FastEthernet0** to **R1 GigabitEthernet0/0**.
3. **PC-B FastEthernet0** to **R1 GigabitEthernet0/1**.
4. **R1 GigabitEthernet0/2** to **R2 GigabitEthernet0/1**.
5. **R2 GigabitEthernet0/0** to **PC-C FastEthernet0**.
6. Press **Esc**. Lights are red until the routers are configured.

## 4. Set the PC addresses
For each PC: click it > **Desktop** > **IP Configuration** > **Static**. **Change the subnet mask** from the default that appears, because ours are not /24.
- **PC-A:** IP `192.168.10.10`, Mask `255.255.255.128`, Gateway `192.168.10.1`.
- **PC-B:** IP `192.168.10.140`, Mask `255.255.255.192`, Gateway `192.168.10.129`.
- **PC-C:** IP `192.168.10.200`, Mask `255.255.255.224`, Gateway `192.168.10.193`.

## 5. Configure the routers
Click each router > **CLI** tab > answer `no` > press Enter > paste its block.

**R1**
```cisco
enable
configure terminal
hostname R1

interface gigabitEthernet 0/0
 ip address 192.168.10.1 255.255.255.128
 no shutdown
exit

interface gigabitEthernet 0/1
 ip address 192.168.10.129 255.255.255.192
 no shutdown
exit

interface gigabitEthernet 0/2
 ip address 192.168.10.225 255.255.255.252
 no shutdown
exit

! route to LAN C, which is behind R2
ip route 192.168.10.192 255.255.255.224 192.168.10.226

end
copy running-config startup-config
```
**R2**
```cisco
enable
configure terminal
hostname R2

interface gigabitEthernet 0/0
 ip address 192.168.10.193 255.255.255.224
 no shutdown
exit

interface gigabitEthernet 0/1
 ip address 192.168.10.226 255.255.255.252
 no shutdown
exit

! routes back to LAN A and LAN B, which are behind R1
ip route 192.168.10.0 255.255.255.128 192.168.10.225
ip route 192.168.10.128 255.255.255.192 192.168.10.225

end
copy running-config startup-config
```

Why static routes are needed: R1 only knows its own three networks and R2 only knows its own two. `ip route <network> <mask> <next hop>` tells each router where to send traffic for the networks behind the other router. (Format: destination network, its mask, then the neighbour's address on the shared /30.)

## 6. Verify the configuration
All link lights should now be green.

| Command | What you should see |
|---|---|
| `show ip interface brief` (both routers) | Every used interface **up / up** with the addresses above |
| `show ip route` on R1 | **C** lines for 192.168.10.0/25, 192.168.10.128/26, 192.168.10.224/30 and **S** 192.168.10.192/27 via 192.168.10.226 |
| `show ip route` on R2 | **C** for .192/27 and .224/30, **S** for .0/25 and .128/26 via 192.168.10.225 |

## 7. Test the addressing scheme
On each PC: **Desktop** > **Command Prompt**. The first ping may time out while ARP runs; repeat.

| From | Command | Expected |
|---|---|---|
| PC-A | `ping 192.168.10.1` | Reply (own gateway) |
| PC-A | `ping 192.168.10.140` | Reply (PC-B, different subnet, through R1) |
| PC-A | `ping 192.168.10.200` | Reply (PC-C, through R1 and R2) |
| PC-A | `tracert 192.168.10.200` | Hops 192.168.10.1, 192.168.10.226, 192.168.10.200 |
| PC-C | `ping 192.168.10.10` | Reply (return path works) |
| PC-C | `ping 192.168.10.140` | Reply |

## 8. Negative tests (they prove the subnets matter)
1. **Wrong gateway:** on PC-A set the gateway to `192.168.10.5`. Now `ping 192.168.10.140` fails because the PC has no valid way out of its own subnet. Put the correct gateway back.
2. **Wrong mask:** on PC-B change the mask to `255.255.255.0`. Pings may behave unexpectedly, because PC-B now thinks 192.168.10.1 to .254 are all on its own LAN. Restore `255.255.255.192`.
3. **Missing route:** on R2 type `configure terminal`, `no ip route 192.168.10.0 255.255.255.128 192.168.10.225`, `end`. `ping 192.168.10.10` from PC-C now fails (replies cannot return). Re-add the route.

## 9. Common problems
| Problem | Fix |
|---|---|
| Interface says "invalid address" or overlap | The address is already used on another interface, or is a network or broadcast address |
| Pings between LANs fail | Check the PC gateways, and that both static routes exist with the correct next-hop |
| `Request timed out` only on the first ping | Normal (ARP); ping again |
| Mask has the wrong value on a PC | Packet Tracer fills a default; overwrite it |

## 10. Finish
Save as `Exp15_Subnetting.pkt`. In your report include the paper calculations (both examples), the topology screenshot with addresses, `show ip route` from both routers, the ping and tracert results, and one negative test.
