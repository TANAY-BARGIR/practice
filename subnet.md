
# Cisco Packet Tracer Lab: VLSM Subnetting and IP Addressing Validation

You can demonstrate both VLSM subnetting and IP addressing validation in a single Cisco Packet Tracer lab by dividing one base network (`192.168.10.0/24`) into three differently sized subnets (`/26`, `/27`, and `/28`) connected to a single 2911 router.

Because a 2911 router has three GigabitEthernet ports (G0/0, G0/1, G0/2) built in, you need no extra hardware modules or serial cards.

## 1. Subnetting Design (Base Network: 192.168.10.0/24)

Allocating subnets from largest host requirement to smallest prevents address overlap and minimizes wasted IPs.

| Department (LAN) | Hosts Needed | Usable Hosts (2^h - 2) | CIDR / Subnet Mask | Network ID | First Usable IP | Last Usable IP | Broadcast ID |
|---|---:|---:|---|---|---|---|---|
| LAN 1 (Engineering) | 60 | 62 | /26 (255.255.255.192) | 192.168.10.0 | 192.168.10.1 | 192.168.10.62 | 192.168.10.63 |
| LAN 2 (HR) | 25 | 30 | /27 (255.255.255.224) | 192.168.10.64 | 192.168.10.65 | 192.168.10.94 | 192.168.10.95 |
| LAN 3 (Admin) | 10 | 14 | /28 (255.255.255.240) | 192.168.10.96 | 192.168.10.97 | 192.168.10.110 | 192.168.10.111 |

## 2. Master Device, Port & IP Addressing Table

Assigning the second usable IP and the last usable IP to the two PCs in each LAN proves both ends of every subnet boundary work cleanly.

| Device (Model) | Interface / Connection | Cable Type | IPv4 Address | Subnet Mask | Default Gateway |
|---|---|---|---|---|---|
| Router0 (2911) | G0/0 → Switch0 Fa0/1 | Straight-Through | 192.168.10.1 | 255.255.255.192 | N/A |
| Router0 (2911) | G0/1 → Switch1 Fa0/1 | Straight-Through | 192.168.10.65 | 255.255.255.224 | N/A |
| Router0 (2911) | G0/2 → Switch2 Fa0/1 | Straight-Through | 192.168.10.97 | 255.255.255.240 | N/A |
| PC0 (PC-PT) | Fa0 → Switch0 Fa0/2 | Straight-Through | 192.168.10.2 | 255.255.255.192 | 192.168.10.1 |
| PC1 (PC-PT) | Fa0 → Switch0 Fa0/3 | Straight-Through | 192.168.10.62 | 255.255.255.192 | 192.168.10.1 |
| PC2 (PC-PT) | Fa0 → Switch1 Fa0/2 | Straight-Through | 192.168.10.66 | 255.255.255.224 | 192.168.10.65 |
| PC3 (PC-PT) | Fa0 → Switch1 Fa0/3 | Straight-Through | 192.168.10.94 | 255.255.255.224 | 192.168.10.65 |
| PC4 (PC-PT) | Fa0 → Switch2 Fa0/2 | Straight-Through | 192.168.10.98 | 255.255.255.240 | 192.168.10.97 |
| PC5 (PC-PT) | Fa0 → Switch2 Fa0/3 | Straight-Through | 192.168.10.110 | 255.255.255.240 | 192.168.10.97 |

**Note:** No CLI configuration is required on Switch0, Switch1, or Switch2.

## 3. Build the Topology & Configure the PCs

### 3.1 Enable Port Labels and Place All 10 Devices

This prevents wrong-port errors.

1. Go to **Options → Preferences**.
2. Check **Always Show Port Labels in Logical Workspace**.
3. Place one 2911 router (Router0) at the center.
4. Place three 2960-24TT switches:
   - Switch0 on the left.
   - Switch1 in the middle/bottom.
   - Switch2 on the right.
5. Place two PC-PT hosts under each switch:
   - PC0 and PC1 under Switch0.
   - PC2 and PC3 under Switch1.
   - PC4 and PC5 under Switch2.

**Verification:** All ten devices sit cleanly in three distinct department groups connected around Router0.

### 3.2 Cable All Switches and PCs

**9 Copper Straight-Through cables are required.**

1. Click Connections (orange lightning bolt).
2. Select Copper Straight-Through (solid black line — skip Auto-Cable).
3. Connect Router0 G0/0 to Switch0 Fa0/1.
4. Connect Router0 G0/1 to Switch1 Fa0/1.
5. Connect Router0 G0/2 to Switch2 Fa0/1.
6. Connect each pair of PCs to Fa0/2 and Fa0/3 on their respective switch.

| Connection | Port |
|---|---|
| PC0–PC1 | Switch0 Fa0/2 and Fa0/3 |
| PC2–PC3 | Switch1 Fa0/2 and Fa0/3 |
| PC4–PC5 | Switch2 Fa0/2 and Fa0/3 |

**Verification:** Click Fast Forward Time (bottom-left double-arrow icon). All six PC-to-Switch links turn green, and the port labels match Section 2. The three links touching Router0 stay red until Section 4.

### 3.3 Assign Static Subnetted IPs to All 6 PCs

Overwrite the auto-filled `/24` mask on every PC.

On each PC (PC0 through PC5):

1. Open **Desktop → IP Configuration**.
2. Keep Static selected.
3. Enter the exact IPv4 Address, Subnet Mask, and Default Gateway from Section 2.

Packet Tracer automatically fills `255.255.255.0` when you type a `192.168.x.x` IP. Manually overwrite it to `.192`, `.224`, or `.240` on every single host.

**Verification:** Open Desktop → Command Prompt on PC0 and run:

```bash
ipconfig
```

Confirm that it displays:
- IP Address: `192.168.10.2`
- Subnet Mask: `255.255.255.192`
- Default Gateway: `192.168.10.1`

Repeat a quick check on PC2 and PC4.

## 4. Configure Router0 Interfaces (CLI)

Click Router0 → CLI tab.

If prompted:

```text
Continue with configuration dialog? [yes/no]:
```

Type `no` and press Enter, then press Enter again to reach `Router>`.

Enter the following commands to assign each subnet's gateway IP and custom subnet mask:

### Router Configuration

```bash
enable
configure terminal

hostname Router0
no ip domain-lookup

interface g0/0
 description LAN 1 - Engineering (192.168.10.0/26)
 ip address 192.168.10.1 255.255.255.192
 no shutdown
 exit

interface g0/1
 description LAN 2 - HR (192.168.10.64/27)
 ip address 192.168.10.65 255.255.255.224
 no shutdown
 exit

interface g0/2
 description LAN 3 - Admin (192.168.10.96/28)
 ip address 192.168.10.97 255.255.255.240
 no shutdown
 exit

end
copy running-config startup-config
```

Press Enter to confirm `[startup-config]`.

### Verify Router Interfaces and Routing Table

Click Fast Forward Time at the bottom left and run these two commands on Router0:

```bash
show ip interface brief
show ip route
```

**Verification:**

Every link triangle in the workspace should be green.

`show ip route` displays three distinct directly connected (C) VLSM subnets under:

```text
192.168.10.0/24 is variably subnetted
```

| Subnet | Interface |
|---|---|
| 192.168.10.0/26 | GigabitEthernet0/0 |
| 192.168.10.64/27 | GigabitEthernet0/1 |
| 192.168.10.96/28 | GigabitEthernet0/2 |

## 5. Test the IP Addressing Scheme (Positive & Negative Tests)

### A. Positive Connectivity Tests (Intra-Subnet & Inter-Subnet)

Open PC0 (`192.168.10.2/26`) → Desktop → Command Prompt.

#### 1. Same-Subnet Boundary Test (PC0 → PC1)

```bash
ping 192.168.10.62
```

**Verification:** Replies return directly through Switch0 without hitting Router0. Check with `arp -a` — PC1's own MAC address appears directly.

#### 2. Cross-Subnet Routing Tests (PC0 → LAN 2 & LAN 3)

```bash
ping 192.168.10.66
ping 192.168.10.94
ping 192.168.10.98
ping 192.168.10.110
```

**Verification:** All four hosts across `/27` and `/28` return replies. Allow one initial timeout on the first packet to a new IP for ARP resolution.

#### 3. Verify Router Hop Between Subnets

```bash
tracert 192.168.10.110
```

**Verification:** Completes in 2 hops:

- Hop 1: `192.168.10.1` (Router0)
- Hop 2: `192.168.10.110` (PC5)

### B. Negative / Boundary Validation Tests (Proving Subnet Rules)

These two quick experiments prove that Packet Tracer enforces your subnet boundaries and are ideal screenshots for lab reports.

#### 1. Network ID & Broadcast ID Rejection Test

1. Open PC1 → Desktop → IP Configuration.
2. Temporarily try entering `192.168.10.63` (the broadcast address of `/26`) or `192.168.10.0` (the network ID).
3. Set the subnet mask to `255.255.255.192`.
4. Press Tab.

**Verification:** Packet Tracer immediately pops up:

```text
Invalid IP for this subnet mask entered
```

It rejects the address.

Restore PC1 to:

```text
IP Address: 192.168.10.62
Subnet Mask: 255.255.255.192
Default Gateway: 192.168.10.1
```

#### 2. Subnet Mask Mismatch Test (Proving Why /26 Matters)

1. On PC1, temporarily change Subnet Mask from `255.255.255.192` to `255.255.255.0` (`/24`).
2. From PC1's Command Prompt, run:

```bash
ping 192.168.10.66
```

**Verification:** The ping fails with:

```text
Request timed out
```

(100% loss).

Because PC1 now uses `/24`, it mistakenly believes `192.168.10.66` sits on its own local switch and broadcasts ARP instead of sending the packet to Router0 (`192.168.10.1`).

3. Change PC1's Subnet Mask back to `255.255.255.192`.
4. Re-run:

```bash
ping 192.168.10.66
```

**Verification:** Replies succeed immediately, confirming that the subnet mask controls when hosts forward traffic to the default gateway.

---

## Lab Conclusion

This Cisco Packet Tracer lab demonstrates:

1. VLSM subnetting using three different subnet sizes (`/26`, `/27`, and `/28`).
2. Efficient IP address allocation without overlapping subnets.
3. Static IPv4 configuration on six PCs.
4. Router interface configuration using a Cisco 2911 router.
5. Intra-subnet communication through switches.
6. Inter-subnet communication through router interfaces.
7. Network ID and broadcast address validation.
8. Subnet mask mismatch and its effect on network communication.

**Result:** Successful implementation and validation of a three-LAN VLSM network using a single Cisco 2911 router.
