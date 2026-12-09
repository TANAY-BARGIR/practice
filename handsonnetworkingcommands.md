
# 1. Master Reference Table (IPs & Ports)

| Device (Model) | Interface / Connection | Cable Type | IPv4 Address | Subnet Mask | Default Gateway | DNS Server |
|---|---|---|---|---|---|---|
| Router0 (2911) | G0/0 → Switch0 Fa0/4 | Straight-Through | 192.168.1.1 | 255.255.255.0 | N/A | N/A |
| Router0 (2911) | G0/1 → Server0 Fa0 | Cross-Over | 192.168.2.1 | 255.255.255.0 | N/A | N/A |
| Switch0 (2960-24TT) | VLAN 10 (SVI) | N/A | 192.168.1.2 | 255.255.255.0 | 192.168.1.1 | N/A |
| Access Point0 (AP-PT) | Port 0 → Switch0 Fa0/3 | Straight-Through | N/A (Layer 2) | N/A | N/A | N/A |
| PC0 (PC-PT) | Fa0 → Switch0 Fa0/1 | Straight-Through | 192.168.1.10 | 255.255.255.0 | 192.168.1.1 | 192.168.2.10 |
| PC1 (PC-PT) | Fa0 → Switch0 Fa0/2 | Straight-Through | 192.168.1.11 | 255.255.255.0 | 192.168.1.1 | 192.168.2.10 |
| Laptop0 (Laptop-PT) | Wireless0 → AP0 (LabWiFi) | Wireless (WPC300N) | 192.168.1.20 | 255.255.255.0 | 192.168.1.1 | 192.168.2.10 |
| Laptop1 (Laptop-PT) | Wireless0 → AP0 (LabWiFi) | Wireless (WPC300N) | 192.168.1.21 | 255.255.255.0 | 192.168.1.1 | 192.168.2.10 |
| Server0 (Server-PT) | Fa0 → Router0 G0/1 | Cross-Over | 192.168.2.10 | 255.255.255.0 | 192.168.2.1 | 192.168.2.10 |

---

# 2. Build Topology, Hardware, Cabling & End-Device Setup

## 2.1 Enable Port Labels and Place All 8 Devices

**Purpose:** Prevents wrong-port errors.

1. Go to `Options → Preferences`.
2. Check **Always Show Port Labels in Logical Workspace**.
3. Place these 8 devices from left to right:
   - Server0 (Server-PT)
   - Router0 (2911)
   - Switch0 (2960-24TT)
   - PC0 and PC1 (PC-PT)
   - Access Point0 (AP-PT under Network Devices → Wireless Devices)
   - Laptop0 and Laptop1 (Laptop-PT)

**Verification:** All 8 devices sit cleanly on the workspace without crossing lines.

## 2.2 Install Wireless NICs (WPC300N)

**Devices:** Laptop0 and Laptop1.

1. Click Laptop0 → Physical tab.
2. Click the small power button on the side to power it OFF.
3. Drag the default Ethernet module (`PT-LAPTOP-NM-1CFE`) out of the slot into the left modules pane.
4. Drag `WPC300N` into the empty slot.
5. Power the laptop back ON.
6. Repeat the process for Laptop1.

**Verification:** Dashed wireless signal lines appear between both laptops and Access Point0.

## 2.3 Connect All 5 Wired Links

**Important:** Pick cables manually. Skip Auto-Cable.

1. Click Connections (orange lightning bolt).
2. Select **Copper Straight-Through** (solid black line).
3. Make these four connections:

| From | To |
|---|---|
| PC0 Fa0 | Switch0 Fa0/1 |
| PC1 Fa0 | Switch0 Fa0/2 |
| Access Point0 Port 0 | Switch0 Fa0/3 |
| Router0 G0/0 | Switch0 Fa0/4 |

4. Select **Copper Cross-Over** (dashed black line).
5. Connect Router0 G0/1 to Server0 Fa0.

**Verification:**
- Confirm the port labels on screen match the reference table.
- Links on Switch0 Fa0/1–Fa0/3 turn green (click Fast Forward Time at bottom left).
- Links touching Router0 stay red until Section 3.4.

## 2.4 Configure Access Point0 and Reconnect Laptops

**Security:** WPA2-PSK Wi-Fi setup.

1. Click Access Point0 → Config tab → Port 1.
2. Set SSID to `LabWiFi`.
3. Select `WPA2-PSK`.
4. Enter Pass Phrase: `Cisco12345`.

### Connect Laptop0

1. Click Laptop0 → Desktop → PC Wireless.
2. Open the Connect tab.
3. Click Refresh.
4. Select `LabWiFi`.
5. Click Connect.
6. Enter password: `Cisco12345`.
7. Click Connect again.

Repeat the same process on Laptop1.

**Verification:** Both dashed wireless signal lines reconnect to Access Point0.

## 2.5 Assign Static IPv4 Addresses

**Devices:** PC0, PC1, Laptop0, Laptop1, Server0.

1. On each of the 5 end devices, open Desktop → IP Configuration.
2. Select Static.
3. Enter the exact IPv4 Address, Subnet Mask, Default Gateway, and DNS Server from Section 1.

**Verification:**

Open PC0 → Desktop → Command Prompt and run:

```bash
ping 192.168.1.20
```

All 4 packets should receive replies from Laptop0.

## 2.6 Enable DNS Service and Add A Record on Server0

**Purpose:** Required for `nslookup`.

1. Click Server0 → Services tab → DNS.
2. Click the **On** radio button for DNS Service.
3. Enter Name: `lab.local`.
4. Keep Type as `A Record`.
5. Enter Address: `192.168.2.10`.
6. Click Add.

**Verification:**
- DNS Service shows On.
- `lab.local (192.168.2.10)` appears in the Resource Records table.

---

# 3. Configure Router0 (CLI)

1. Click Router0 → CLI tab.
2. If prompted:

```text
Continue with configuration dialog? [yes/no]:
```

Type `no` and press Enter.
3. Press Enter again to reach `Router>`.

### Router0 Configuration

Paste or enter this exact configuration block:

```cisco
enable
configure terminal

hostname Router0
no ip domain-lookup
enable secret Cisco12345
service password-encryption
banner motd #Authorized Access Only#

interface g0/0
 description Gateway for LAN 1 (Switch0)
 ip address 192.168.1.1 255.255.255.0
 no shutdown
 exit

interface g0/1
 description Gateway for LAN 2 (Server0)
 ip address 192.168.2.1 255.255.255.0
 no shutdown
 exit

end
copy running-config startup-config
```

Press Enter to confirm `[startup-config]`.

### Verification

1. Click Fast Forward Time (bottom-left double-arrow icon).
2. Run:

```cisco
show ip interface brief
```

**Expected results:**
- Every link triangle in the entire workspace is green.
- GigabitEthernet0/0 (192.168.1.1) shows `up/up`.
- GigabitEthernet0/1 (192.168.2.1) shows `up/up`.

---

# 4. Configure Switch0 (CLI — VLAN 10 & Port Assignment)

1. Click Switch0 → CLI tab.
2. Press Enter to reach `Switch>`.

### Switch0 Configuration

Paste or enter this exact configuration block.

Ports Fa0/1–Fa0/4 are kept active in VLAN 10, and all remaining unused ports Fa0/5–Fa0/24 and G0/1–G0/2 are shut down.

```cisco
enable
configure terminal

hostname Switch0
no ip domain-lookup
enable secret Cisco12345
service password-encryption
banner motd #Authorized Access Only#

vlan 10
 name Office_LAN
 exit

interface range fa0/1-4
 description Assigned to Office_LAN
 switchport mode access
 switchport access vlan 10
 no shutdown
 exit

interface range fa0/5-24, g0/1-2
 description Unused Port - Disabled
 shutdown
 exit

interface vlan 10
 description Switch Management SVI
 ip address 192.168.1.2 255.255.255.0
 no shutdown
 exit

ip default-gateway 192.168.1.1

end
copy running-config startup-config
```

Press Enter to confirm `[startup-config]`.

### Verification

Click Fast Forward Time, then run these commands on Switch0:

```cisco
show vlan brief
show ip interface brief
```

**Expected results:**
- All workspace links remain green.
- VLAN 10 (`Office_LAN`) lists:
  - Fa0/1
  - Fa0/2
  - Fa0/3
  - Fa0/4
- Vlan10 shows `192.168.1.2 (up/up)`.
- Fa0/5–Fa0/24 and Gig0/1–Gig0/2 show administratively down.

---

# 5. Run Verification & Hands-On Commands

## A. Inside Packet Tracer (PC0 → Desktop → Command Prompt)

Run these commands in order.

**Note:** One initial timeout on the first ping to a new subnet/device is normal due to ARP resolution.

### 1. Check IP Configuration

```bash
ipconfig /all
```

**Verification:**
- IPv4: `192.168.1.10`
- Gateway: `192.168.1.1`
- DNS: `192.168.2.10`
- MAC address is displayed.

### 2. Ping Laptop0

```bash
ping 192.168.1.20
```

**Verification:** Replies from Laptop0 (wired-to-wireless LAN works).

### 3. Ping Switch0

```bash
ping 192.168.1.2
```

**Verification:** Replies from Switch0 (VLAN 10 SVI works).

### 4. Ping Server0

```bash
ping 192.168.2.10
```

**Verification:** Replies from Server0 (cross-subnet routing works).

### 5. Check ARP Table

```bash
arp -a
```

**Verification:** Lists dynamic MAC entries for:
- `192.168.1.1`
- `192.168.1.2`
- `192.168.1.20`

### 6. Trace Route to Server0

```bash
tracert 192.168.2.10
```

**Verification:** Completes in 2 hops:

```text
192.168.1.1 → 192.168.2.10
```

### 7. Verify DNS Resolution

```bash
nslookup lab.local
```

**Verification:** Returns:

```text
Name:    lab.local
Address: 192.168.2.10
```

With zero timeouts.

### 8. Check Network Connections

```bash
netstat
```

**Verification:** Prints the active connections header.

To also confirm HTTP over DNS:

1. Open PC0 → Desktop → Web Browser.
2. Load:

```text
http://lab.local
```

---

## B. On Your Real Computer (Commands Not Simulated by Packet Tracer)

Run these commands in your host OS terminal for the remaining syllabus screenshots.

| Command / Utility | Windows Command Prompt | Linux Terminal |
|---|---|---|
| IP Configuration | `ipconfig /all` | `ifconfig` (or `ip a`) |
| Path Diagnostics | `pathping 8.8.8.8` | `mtr 8.8.8.8` |
| NetBIOS Statistics | `nbtstat -nn` | `mblookup` (Windows-native command) |
| Routing Table | `route print` | `route -n` (or `ip route`) |
| Network Connections | `netstat -ano` | `netstat -tulnp` (or `ss -tulnp`) |
| Network Scanning | `nmap 127.0.0.1` | `nmap 127.0.0.1` |

---

# End of Configuration Guide
