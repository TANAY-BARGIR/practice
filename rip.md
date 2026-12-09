# RIPv2 Network Topology Blueprint – Cisco Packet Tracer

This blueprint matches the exact working RIPv2 topology you just verified—with Router2 at the top, Router0 bottom-left, Router1 bottom-right, HWIC-2T cards in Slot 3 (s0/3/0, s0/3/1), and the exact Serial port mapping that prevents subnet mismatches.

**Topology Reference Image:** `image_4f9eaa.png`

---

## 1. Master Reference Table (IPs, Ports & Cables)

| Device (Model) | Interface / Connection | Cable Type | IPv4 Address | Subnet Mask | Default Gateway |
|---|---|---|---|---|---|
| Router0 (2911) | G0/0 → Switch0 Fa0/1 | Straight-Through | 192.168.10.1 | 255.255.255.0 | N/A |
| Router0 (2911) | S0/3/0 → Router2 S0/3/0 | Serial DCE (Red) | 10.0.2.1 | 255.255.255.252 | N/A |
| Router0 (2911) | S0/3/1 → Router1 S0/3/1 | Serial DCE (Red) | 10.0.1.1 | 255.255.255.252 | N/A |
| Router1 (2911) | G0/0 → Switch1 Fa0/1 | Straight-Through | 192.168.20.1 | 255.255.255.0 | N/A |
| Router1 (2911) | S0/3/0 → Router2 S0/3/1 | Serial DCE (Red) | 10.0.3.1 | 255.255.255.252 | N/A |
| Router1 (2911) | S0/3/1 → Router0 S0/3/1 | Serial (to Router0) | 10.0.1.2 | 255.255.255.252 | N/A |
| Router2 (2911) | G0/0 → Switch2 Fa0/1 | Straight-Through | 192.168.30.1 | 255.255.255.0 | N/A |
| Router2 (2911) | S0/3/0 → Router0 S0/3/0 | Serial (to Router0) | 10.0.2.2 | 255.255.255.252 | N/A |
| Router2 (2911) | S0/3/1 → Router1 S0/3/0 | Serial (to Router1) | 10.0.3.2 | 255.255.255.252 | N/A |
| PC0 (PC-PT) | Fa0 → Switch0 Fa0/2 | Straight-Through | 192.168.10.10 | 255.255.255.0 | 192.168.10.1 |
| PC1 (PC-PT) | Fa0 → Switch1 Fa0/2 | Straight-Through | 192.168.20.10 | 255.255.255.0 | 192.168.20.1 |
| PC2 (PC-PT) | Fa0 → Switch2 Fa0/2 | Straight-Through | 192.168.30.10 | 255.255.255.0 | 192.168.30.1 |

**Switch Configuration:** No CLI configuration is needed on Switch0, Switch1, or Switch2. They forward all LAN traffic on VLAN 1 by default.

---

## 2. Build Topology, Hardware & PC Setup

### Step 1: Enable Port Labels & Place Devices

Go to:

`Options → Preferences`

Check:

`Always Show Port Labels in Logical Workspace`

Place the following devices:

- Three 2911 routers:
  - Router2 (top)
  - Router0 (bottom-left)
  - Router1 (bottom-right)
- Three 2960-24TT switches:
  - Switch0 by Router0
  - Switch1 by Router1
  - Switch2 by Router2
- Three PC-PT hosts:
  - PC0 by Switch0
  - PC1 by Switch1
  - PC2 by Switch2

### Step 2: Install Serial Cards (Slot 3 on All Routers)

For each router:

1. Open the router's **Physical** tab.
2. Turn the power switch OFF.
3. Select **HWIC-2T**.
4. Drag it into the leftmost empty HWIC slot (Slot 3).
5. Turn the power back ON.
6. Wait 5 seconds.
7. Open the **Config** tab and confirm that these interfaces appear:
   - Serial0/3/0
   - Serial0/3/1

### Step 3: Cable the 3 LANs

**Cable Type:** Copper Straight-Through (solid black).

| Connection | Port Mapping |
|---|---|
| PC0 ↔ Switch0 | PC0 Fa0 ↔ Switch0 Fa0/2 |
| Switch0 ↔ Router0 | Switch0 Fa0/1 ↔ Router0 G0/0 |
| PC1 ↔ Switch1 | PC1 Fa0 ↔ Switch1 Fa0/2 |
| Switch1 ↔ Router1 | Switch1 Fa0/1 ↔ Router1 G0/0 |
| PC2 ↔ Switch2 | PC2 Fa0 ↔ Switch2 Fa0/2 |
| Switch2 ↔ Router2 | Switch2 Fa0/1 ↔ Router2 G0/0 |

### Step 4: Cable the WAN Triangle

**Cable Type:** Serial DCE (red zigzag).

Connect in this exact order:

| Router Connection | Serial Ports |
|---|---|
| Router0 ↔ Router2 | Router0 S0/3/0 ↔ Router2 S0/3/0 |
| Router1 ↔ Router2 | Router1 S0/3/0 ↔ Router2 S0/3/1 |
| Router0 ↔ Router1 | Router0 S0/3/1 ↔ Router1 S0/3/1 |

**Important:** Check the on-screen port labels against Section 1 before opening any CLI.

### Step 5: Assign Static IPs on PCs

On each PC:

1. Open the PC.
2. Select **Desktop → IP Configuration**.
3. Keep **Static** selected.
4. Enter the IPv4 address, subnet mask, and default gateway.

| PC | IPv4 Address | Subnet Mask | Default Gateway |
|---|---|---|---|
| PC0 | 192.168.10.10 | 255.255.255.0 | 192.168.10.1 |
| PC1 | 192.168.20.10 | 255.255.255.0 | 192.168.20.1 |
| PC2 | 192.168.30.10 | 255.255.255.0 | 192.168.30.1 |

---

## 3. Configure Interfaces & RIPv2 on All Three Routers

Open each router's **CLI** tab.

If prompted:

`Continue with configuration dialog? [yes/no]:`

Type:

```text
no


Press Enter.

## Important RIPv2 Settings

- `version 2` enables RIPv2.
- `no auto-summary` preserves the /30 WAN subnets instead of summarizing them to 10.0.0.0/8.
- `passive-interface g0/0` prevents RIP updates from being sent to LAN hosts.

## Router0 Configuration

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
 description WAN Link to Router2
 ip address 10.0.2.1 255.255.255.252
 no shutdown
 exit

interface s0/3/1
 description WAN Link to Router1
 ip address 10.0.1.1 255.255.255.252
 no shutdown
 exit

router rip
 version 2
 no auto-summary
 passive-interface g0/0
 network 192.168.10.0
 network 10.0.0.0
 exit

end
copy running-config startup-config
```

## Router1 Configuration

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
 description WAN Link to Router2
 ip address 10.0.3.1 255.255.255.252
 no shutdown
 exit

interface s0/3/1
 description WAN Link to Router0
 ip address 10.0.1.2 255.255.255.252
 no shutdown
 exit

router rip
 version 2
 no auto-summary
 passive-interface g0/0
 network 192.168.20.0
 network 10.0.0.0
 exit

end
copy running-config startup-config
```

## Router2 Configuration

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

router rip
 version 2
 no auto-summary
 passive-interface g0/0
 network 192.168.30.0
 network 10.0.0.0
 exit

end
copy running-config startup-config
```

## Step 4: Save and Allow RIP to Converge

On each router:

1. Press Enter to confirm `[startup-config]`.
2. Click **Fast Forward Time** at the bottom-left corner 3 times.
3. Wait for all links to turn green.
4. Allow RIP to complete its 30-second update cycle.

# 4. Verification & Dynamic Failover Check

## Step 1: Verify RIPv2 on Router0

Open Router0 CLI and execute:

```cisco
show ip protocols
show ip route rip
```

### Expected Results

`show ip protocols` should list the following routing information sources:

- 10.0.1.2
- 10.0.2.2

`show ip route rip` should list three R routes with metric `[120/1]`:

| Destination Network | Next Hop | Metric |
|---|---|---|
| 192.168.20.0/24 | 10.0.1.2 | [120/1] |
| 192.168.30.0/24 | 10.0.2.2 | [120/1] |
| 10.0.3.0/30 | 10.0.1.2 and 10.0.2.2 | [120/1] |

### Troubleshooting

If `show ip route rip` is blank:

```cisco
ping 10.0.1.2
ping 10.0.2.2
show cdp neighbors
```

Check for swapped Serial cables and incorrect port mappings.

## Step 2: Verify End-to-End Connectivity on PC0

Open:

**PC0 → Desktop → Command Prompt**

Execute:

```dos
ping 192.168.20.10
ping 192.168.30.10
tracert 192.168.20.10
```

### Expected Results

- Both pings should return replies.
- One initial timeout on the first packet is normal due to ARP resolution.
- `tracert 192.168.20.10` should complete in 3 hops:

```text
192.168.10.1
10.0.1.2
192.168.20.10
```

## Step 3: Optional — Test Live RIPv2 Failover

This test verifies that traffic automatically reroutes through Router2 when the direct connection between Router0 and Router1 fails.

### On Router0, shut down the direct link to Router1:

```cisco
configure terminal
interface s0/3/1
 shutdown
 end
```

Click **Fast Forward Time** 3 times.

On PC0, execute:

```dos
tracert 192.168.20.10
```

### Expected Results

Traffic should automatically reroute through Router2 in 4 hops:

```text
192.168.10.1
10.0.2.2
10.0.3.1
192.168.20.10
```

### Verify the Updated Routing Table on Router0

```cisco
show ip route rip
```

Expected updated route:

```text
192.168.20.0/24 via 10.0.2.2
Metric: [120/2]
```

## Step 4: Restore the Link

On Router0, execute:

```cisco
configure terminal
interface s0/3/1
 no shutdown
 end
```

Click **Fast Forward Time** to allow RIP to reconverge and restore the original routing path.

Confirm that all links return to green.

# 5. Final Success Checklist

- [ ] Three 2911 routers placed correctly.
- [ ] Three 2960-24TT switches connected.
- [ ] Three PC-PT hosts connected.
- [ ] HWIC-2T cards installed in Slot 3 on all routers.
- [ ] Serial0/3/0 and Serial0/3/1 interfaces available.
- [ ] All WAN cables connected using the exact port mapping.
- [ ] All LAN and WAN IP addresses assigned correctly.
- [ ] All PC static IP addresses and gateways configured.
- [ ] Router interfaces enabled using `no shutdown`.
- [ ] RIPv2 configured using `version 2`.
- [ ] `no auto-summary` configured on all routers.
- [ ] LAN interfaces configured as passive interfaces.
- [ ] RIP routes visible in Router0 routing table.
- [ ] PC0 successfully pings PC1 and PC2.
- [ ] Traceroute confirms the expected 3-hop route.
- [ ] Optional failover test confirms automatic rerouting through Router2.
- [ ] All configurations saved using `copy running-config startup-config`.

## Final Outcome

A fully connected three-router triangular WAN topology with three independent LANs, RIPv2 dynamic routing, and automatic failover through Router2 when the direct Router0–Router1 serial link goes down.
