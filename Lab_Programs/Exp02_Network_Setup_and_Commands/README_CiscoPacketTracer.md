# Experiment 2(b): Switch and router configuration, switch port assignment - Cisco Packet Tracer
No C++ code and no Wireshark here. (Part A of Experiment 2, the physical network setup and commands, is in `README_PartA_Setup_and_Commands.md`.)

**Goal:** build a network with one switch and one router, put switch ports into two VLANs (port assignment), configure the router so the VLANs can talk, and test it.

**Idea:** a VLAN splits one switch into separate virtual switches. PCs in VLAN 10 cannot reach PCs in VLAN 20 until a router joins them. We connect the switch to the router with one cable (a *trunk*) that carries both VLANs ("router on a stick").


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
                 R1 (2911)
                 Gig0/0
                    |
                 Gig0/1 (trunk)
                 SW1 (2960)
   Fa0/1   Fa0/2        Fa0/11   Fa0/12
    |        |             |        |
   PC0      PC1           PC2      PC3
     VLAN 10 (STUDENTS)    VLAN 20 (STAFF)
```

| Device | Port | Connects to | VLAN | IP address | Mask | Gateway |
|---|---|---|---|---|---|---|
| PC0 | FastEthernet0 | SW1 Fa0/1 | 10 | 10.10.10.11 | 255.255.255.0 | 10.10.10.1 |
| PC1 | FastEthernet0 | SW1 Fa0/2 | 10 | 10.10.10.12 | 255.255.255.0 | 10.10.10.1 |
| PC2 | FastEthernet0 | SW1 Fa0/11 | 20 | 10.10.20.11 | 255.255.255.0 | 10.10.20.1 |
| PC3 | FastEthernet0 | SW1 Fa0/12 | 20 | 10.10.20.12 | 255.255.255.0 | 10.10.20.1 |
| SW1 | Gig0/1 | R1 Gig0/0 | trunk | - | - | - |
| R1 | Gig0/0.10 | (sub-interface) | 10 | 10.10.10.1 | 255.255.255.0 | - |
| R1 | Gig0/0.20 | (sub-interface) | 20 | 10.10.20.1 | 255.255.255.0 | - |

## 2. Place the devices
1. Open Packet Tracer and use the blank workspace.
2. Click **Network Devices** > **Routers** > drag **2911** into the upper middle of the workspace.
3. Click **Network Devices** > **Switches** > drag **2960** below the router.
4. Click **End Devices** > drag **PC** into the workspace four times, placing them in a row under the switch. They are named PC0, PC1, PC2, PC3.

## 3. Connect the cables (all Copper Straight-Through)
1. Click **Connections** > **Copper Straight-Through**.
2. Router to switch: click **Router0** > choose **GigabitEthernet0/0**; click **Switch0** > choose **GigabitEthernet0/1**.
3. PC0 to switch: click **PC0** > **FastEthernet0**; click **Switch0** > **FastEthernet0/1**.
4. PC1 to switch: **PC1 FastEthernet0** to **Switch0 FastEthernet0/2**.
5. PC2 to switch: **PC2 FastEthernet0** to **Switch0 FastEthernet0/11**.
6. PC3 to switch: **PC3 FastEthernet0** to **Switch0 FastEthernet0/12**.
7. Press **Esc**. The switch ports show amber for about 30 seconds, then green. The router link stays red until step 6 below.

## 4. Set the PC addresses
For each PC: click it > **Desktop** > **IP Configuration** > **Static**, then enter the values from the table in section 1. For example PC0: IP `10.10.10.11`, Mask `255.255.255.0`, Gateway `10.10.10.1`.

## 5. Configure the switch
Click **Switch0** > **CLI** tab. Answer `no` if asked about the initial dialog, press Enter, then type:

```cisco
enable
configure terminal
hostname SW1

vlan 10
 name STUDENTS
vlan 20
 name STAFF
exit

interface range fastEthernet 0/1 - 10
 switchport mode access
 switchport access vlan 10
exit

interface range fastEthernet 0/11 - 20
 switchport mode access
 switchport access vlan 20
exit

interface gigabitEthernet 0/1
 switchport mode trunk
exit

end
copy running-config startup-config
```

What each part does:
- `vlan 10` / `name STUDENTS`: creates the VLAN and names it.
- `interface range ... switchport mode access`, `switchport access vlan 10`: **this is the switch port assignment**: Fa0/1 to Fa0/10 belong to VLAN 10, Fa0/11 to Fa0/20 to VLAN 20.
- `switchport mode trunk` on Gig0/1: lets that one cable carry both VLANs to the router. (The 2960 only supports 802.1Q tagging, so no encapsulation command is needed.)

**Optional: port security** (restricts which device may use a port). Continue in the same CLI:

```cisco
enable
configure terminal
interface fastEthernet 0/1
 switchport mode access
 switchport port-security
 switchport port-security maximum 1
 switchport port-security mac-address sticky
 switchport port-security violation shutdown
end
copy running-config startup-config
```

## 6. Configure the router
Click **Router0** > **CLI** tab. Answer `no`, press Enter, then type:

```cisco
enable
configure terminal
hostname R1
enable secret class123

line console 0
 password cisco
 login
exit

interface gigabitEthernet 0/0
 no shutdown
exit

interface gigabitEthernet 0/0.10
 encapsulation dot1Q 10
 ip address 10.10.10.1 255.255.255.0
exit

interface gigabitEthernet 0/0.20
 encapsulation dot1Q 20
 ip address 10.10.20.1 255.255.255.0
exit

end
copy running-config startup-config
```

What each part does:
- `no shutdown` on Gig0/0: turns the physical port on. The cable light between router and switch turns green.
- `Gig0/0.10` and `Gig0/0.20` are **sub-interfaces**, one per VLAN. `encapsulation dot1Q 10` says "handle frames tagged VLAN 10 here", and the IP address becomes the **default gateway** for that VLAN.
- `enable secret` and the console password are basic security settings.

## 7. Verify (take a screenshot of each)
**On SW1** (CLI):

| Command | What you should see |
|---|---|
| `show vlan brief` | VLAN 10 STUDENTS with Fa0/1-Fa0/10, VLAN 20 STAFF with Fa0/11-Fa0/20 (Gig0/1 does not appear because it is a trunk) |
| `show interfaces trunk` | Gig0/1 in mode *on*, encapsulation 802.1q, VLANs 1-1005 allowed |
| `show running-config` | The whole configuration |
| `show port-security interface fa0/1` | Port Security: Enabled, Maximum MAC addresses: 1 |

**On R1** (CLI): `show ip interface brief` should list `GigabitEthernet0/0.10` 10.10.10.1 and `GigabitEthernet0/0.20` 10.10.20.1 as **up / up**.

**Ping tests** (PC > Desktop > Command Prompt):

| From | Command | Result |
|---|---|---|
| PC0 | `ping 10.10.10.12` | Replies (same VLAN, goes through the switch only) |
| PC0 | `ping 10.10.10.1` | Replies (its gateway) |
| PC0 | `ping 10.10.20.11` | Replies (different VLAN, goes through the router) |
| PC2 | `ping 10.10.20.12` | Replies |

The first ping may show **Request timed out** once or twice while ARP finds the MAC address. Run it again; the next ones should succeed.

## 8. Show that the VLANs really separate traffic
1. On SW1 move PC1 to VLAN 20 by typing: `configure terminal`, `interface fastEthernet 0/2`, `switchport access vlan 20`, `end`.
2. On PC1 `ping 10.10.10.11` now fails or behaves differently, because PC1 is in another VLAN with a wrong address for that VLAN.
3. Put it back with `switchport access vlan 10`.

## 9. Common problems
| Problem | Fix |
|---|---|
| Router cable stays red | Run `no shutdown` on `gigabitEthernet 0/0` |
| Pings across VLANs fail | Check `show interfaces trunk`, the sub-interface `encapsulation dot1Q` numbers and each PC's gateway |
| `show vlan brief` shows ports in VLAN 1 | The `interface range` commands were not applied; retype them |
| Typed a command wrongly | Retype it with the correct spelling; to undo a command put `no` in front |

## 10. Finish
Save with *File > Save As* (`Exp2b_VLAN.pkt`). Screenshots to include: the topology with green lights, SW1 `show vlan brief`, `show interfaces trunk`, R1 `show ip interface brief`, and the ping results.
