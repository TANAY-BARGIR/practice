# Cisco Packet Tracer: Three-Router Triangle Topology with Single-Area OSPFv2

## Blueprint Overview

This blueprint standardizes two things:

1. Install the HWIC-2T card in Slot 3 on every router so Serial ports are consistently `s0/3/0` and `s0/3/1`.
2. Pair each PC, Switch, and Router by matching number (0, 1, 2). Connect the lower-numbered neighbor to `s0/3/0` and the higher-numbered neighbor to `s0/3/1`.

---

# 1. Master Reference Table (IPs, Ports & Cables)

| Device | Interface / Connection | Cable Type | IPv4 Address | Subnet Mask | Default Gateway |
|---|---|---|---|---|---|
| Router0 | G0/0 → Switch0 Fa0/1 | Straight-Through | 192.168.10.1 | 255.255.255.0 | N/A |
| Router0 | S0/3/0 → Router1 S0/3/0 | Serial DCE | 10.0.1.1 | 255.255.255.252 | N/A |
| Router0 | S0/3/1 → Router2 S0/3/0 | Serial DCE | 10.0.2.1 | 255.255.255.252 | N/A |
| Router1 | G0/0 → Switch1 Fa0/1 | Straight-Through | 192.168.20.1 | 255.255.255.0 | N/A |
| Router1 | S0/3/0 → Router0 S0/3/0 | Serial | 10.0.1.2 | 255.255.255.252 | N/A |
| Router1 | S0/3/1 → Router2 S0/3/1 | Serial DCE | 10.0.3.1 | 255.255.255.252 | N/A |
| Router2 | G0/0 → Switch2 Fa0/1 | Straight-Through | 192.168.30.1 | 255.255.255.0 | N/A |
| Router2 | S0/3/0 → Router0 S0/3/1 | Serial | 10.0.2.2 | 255.255.255.252 | N/A |
| Router2 | S0/3/1 → Router1 S0/3/1 | Serial | 10.0.3.2 | 255.255.255.252 | N/A |
| PC0 | Fa0 → Switch0 Fa0/2 | Straight-Through | 192.168.10.10 | 255.255.255.0 | 192.168.10.1 |
| PC1 | Fa0 → Switch1 Fa0/2 | Straight-Through | 192.168.20.10 | 255.255.255.0 | 192.168.20.1 |
| PC2 | Fa0 → Switch2 Fa0/2 | Straight-Through | 192.168.30.10 | 255.255.255.0 | 192.168.30.1 |

> Switches require no CLI configuration. They forward traffic on VLAN 1 by default.

---

# 2. Build Topology, Install Serial Modules & Configure PCs

## 2.1 Enable Port Labels and Place All 9 Devices

1. Go to `Options → Preferences`.
2. Check **Always Show Port Labels in Logical Workspace**.
3. Place three 2911 routers in a triangle:
   - Router0: Bottom-left
   - Router1: Bottom-right
   - Router2: Top
4. Place three 2960-24TT switches near their matching routers.
5. Place three PC-PT hosts near their matching switches.

**Verification:** All nine devices are arranged in a triangle with matching numbers (0, 1, 2).

## 2.2 Install HWIC-2T Serial Cards

Repeat on Router0, Router1, and Router2:

1. Open the router's **Physical** tab.
2. Turn the power OFF.
3. Select `HWIC-2T` from the Modules list.
4. Drag it into the leftmost empty HWIC slot (Slot 3).
5. Turn the router ON.

**Verification:** Confirm `Serial0/3/0` and `Serial0/3/1` appear in the Config tab.

## 2.3 Connect the LAN Branches

Use six Copper Straight-Through cables:

| From | To |
|---|---|
| PC0 Fa0 | Switch0 Fa0/2 |
| Switch0 Fa0/1 | Router0 G0/0 |
| PC1 Fa0 | Switch1 Fa0/2 |
| Switch1 Fa0/1 | Router1 G0/0 |
| PC2 Fa0 | Switch2 Fa0/2 |
| Switch2 Fa0/1 | Router2 G0/0 |

Do not use Auto-Cable.

## 2.4 Connect the Routers in a Triangle

Use three Serial DCE cables:

| From | To |
|---|---|
| Router0 S0/3/0 | Router1 S0/3/0 |
| Router0 S0/3/1 | Router2 S0/3/0 |
| Router1 S0/3/1 | Router2 S0/3/1 |

## 2.5 Configure Static IPv4 Addresses on PCs

Navigate to `Desktop → IP Configuration` and select **Static**.

| PC | IPv4 Address | Subnet Mask | Default Gateway |
|---|---|---|---|
| PC0 | 192.168.10.10 | 255.255.255.0 | 192.168.10.1 |
| PC1 | 192.168.20.10 | 255.255.255.0 | 192.168.20.1 |
| PC2 | 192.168.30.10 | 255.255.255.0 | 192.168.30.1 |

Verify using:

```dos
ipconfig
```

---

# 3. Configure Interfaces & Single-Area OSPFv2

## 3.1 Router0 Configuration

```cisco
enable
configure terminal
hostname Router0
no ip domain-lookup

interface g0/0
 description LAN for PC0 via Switch0
 ip address 192.168.10.1 255.255.255.0
 no shutdown
 exit

interface s0/3/0
 description WAN Link to Router1
 ip address 10.0.1.1 255.255.255.252
 no shutdown
 exit

interface s0/3/1
 description WAN Link to Router2
 ip address 10.0.2.1 255.255.255.252
 no shutdown
 exit

router ospf 1
 router-id 1.1.1.1
 passive-interface g0/0
 network 192.168.10.0 0.0.0.255 area 0
 network 10.0.1.0 0.0.0.3 area 0
 network 10.0.2.0 0.0.0.3 area 0
 exit

end
copy running-config startup-config
```

Verify:

```cisco
show ip interface brief
```

## 3.2 Router1 Configuration

```cisco
enable
configure terminal
hostname Router1
no ip domain-lookup

interface g0/0
 description LAN for PC1 via Switch1
 ip address 192.168.20.1 255.255.255.0
 no shutdown
 exit

interface s0/3/0
 description WAN Link to Router0
 ip address 10.0.1.2 255.255.255.252
 no shutdown
 exit

interface s0/3/1
 description WAN Link to Router2
 ip address 10.0.3.1 255.255.255.252
 no shutdown
 exit

router ospf 1
 router-id 2.2.2.2
 passive-interface g0/0
 network 192.168.20.0 0.0.0.255 area 0
 network 10.0.1.0 0.0.0.3 area 0
 network 10.0.3.0 0.0.0.3 area 0
 exit

end
copy running-config startup-config
```

## 3.3 Router2 Configuration

```cisco
enable
configure terminal
hostname Router2
no ip domain-lookup

interface g0/0
 description LAN for PC2 via Switch2
 ip address 192.168.30.1 255.255.255.0
 no shutdown
 exit

interface s0/3/0
 description WAN Link to Router0
 ip address 10.0.2.2 255.255.255.252
 no shutdown
 exit

interface s0/3/1
 description WAN Link to Router1
 ip address 10.0.3.2 255.255.255.252
 no shutdown
 exit

router ospf 1
 router-id 3.3.3.3
 passive-interface g0/0
 network 192.168.30.0 0.0.0.255 area 0
 network 10.0.2.0 0.0.0.3 area 0
 network 10.0.3.0 0.0.0.3 area 0
 exit

end
copy running-config startup-config
```

---

# 4. Final Verification & Dynamic Failover

## 4.1 Check OSPF Neighbors and Routes

On Router0:

```cisco
show ip ospf neighbor
show ip route ospf
```

Expected neighbors:

| Neighbor Router ID | Interface | State |
|---|---|---|
| 2.2.2.2 | Serial0/3/0 | FULL |
| 3.3.3.3 | Serial0/3/1 | FULL |

Expected OSPF routes:

- `192.168.20.0/24`
- `192.168.30.0/24`
- `10.0.3.0/30`

## 4.2 Test End-to-End Connectivity

On PC0, open `Desktop → Command Prompt`:

```dos
ping 192.168.20.10
ping 192.168.30.10
tracert 192.168.20.10
```

Expected route:

```text
192.168.10.1
10.0.1.2
192.168.20.10
```

## 4.3 Optional: Demonstrate OSPF Failover

On Router0, shut down the direct link to Router1:

```cisco
configure terminal
interface s0/3/0
 shutdown
end
```

Click **Fast Forward Time**, then run on PC0:

```dos
tracert 192.168.20.10
```

Expected alternate route:

```text
192.168.10.1
10.0.2.2
10.0.3.1
192.168.20.10
```

Restore the direct link:

```cisco
configure terminal
interface s0/3/0
 no shutdown
end
```

Click **Fast Forward Time** again.

---

# 5. Final Build Checklist

- [ ] All 9 devices are placed correctly.
- [ ] HWIC-2T cards are installed in Slot 3.
- [ ] Serial0/3/0 and Serial0/3/1 appear on all routers.
- [ ] All six LAN connections use Copper Straight-Through cables.
- [ ] All three WAN connections use Serial DCE cables.
- [ ] All PC IP addresses and gateways are correct.
- [ ] All router interfaces have correct IP addresses.
- [ ] OSPF process 1 is configured on all routers.
- [ ] All OSPF neighbors reach FULL state.
- [ ] All three LAN networks are learned through OSPF.
- [ ] PC0 can ping PC1 and PC2.
- [ ] Traceroute follows the expected path.
- [ ] Optional failover test works.
- [ ] Direct link is restored.
- [ ] All links are green.
- [ ] Configurations are saved.

**End Result:** A fully connected three-router triangular topology with three LAN branches, single-area OSPFv2 dynamic routing, end-to-end connectivity, and automatic failover capability.