
#include <iostream>
#include <cstdint>
#include <winsock2.h>

using namespace std;

// Ethernet Header
#pragma pack(push, 1)
struct EthernetHeader
{
    uint8_t destinationMAC[6];
    uint8_t sourceMAC[6];
    uint16_t type;
};

// IPv4 Header
struct IPHeader
{
    uint8_t version_ihl;
    uint8_t tos;
    uint16_t totalLength;
    uint16_t identification;
    uint16_t flags_fragment;
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    uint32_t sourceIP;
    uint32_t destinationIP;
};

// TCP Header
struct TCPHeader
{
    uint16_t sourcePort;
    uint16_t destinationPort;
    uint32_t sequenceNumber;
    uint32_t acknowledgmentNumber;
    uint8_t dataOffset;
    uint8_t flags;
    uint16_t window;
    uint16_t checksum;
    uint16_t urgentPointer;
};

// UDP Header
struct UDPHeader
{
    uint16_t sourcePort;
    uint16_t destinationPort;
    uint16_t length;
    uint16_t checksum;
};
#pragma pack(pop)

int main()
{
    cout << "===== NETWORK PACKET ANALYSIS =====\n";

    // 1. Ethernet
    cout << "\n1. ETHERNET HEADER\n";
    cout << "Destination MAC : 6 bytes\n";
    cout << "Source MAC      : 6 bytes\n";
    cout << "Type            : 2 bytes\n";
    cout << "Total Size      : "
         << sizeof(EthernetHeader) << " bytes\n";

    // 2. IP
    cout << "\n2. IP HEADER (IPv4)\n";
    cout << "Version/IHL     : 1 byte\n";
    cout << "Type of Service : 1 byte\n";
    cout << "Total Length    : 2 bytes\n";
    cout << "Identification  : 2 bytes\n";
    cout << "Flags/Fragment  : 2 bytes\n";
    cout << "TTL             : 1 byte\n";
    cout << "Protocol        : 1 byte\n";
    cout << "Checksum        : 2 bytes\n";
    cout << "Source IP       : 4 bytes\n";
    cout << "Destination IP  : 4 bytes\n";
    cout << "Total Size      : "
         << sizeof(IPHeader) << " bytes\n";

    // 3. TCP
    cout << "\n3. TCP HEADER\n";
    cout << "Source Port      : 2 bytes\n";
    cout << "Destination Port : 2 bytes\n";
    cout << "Sequence Number  : 4 bytes\n";
    cout << "Acknowledgment   : 4 bytes\n";
    cout << "Data Offset      : 1 byte\n";
    cout << "Flags            : 1 byte\n";
    cout << "Window           : 2 bytes\n";
    cout << "Checksum         : 2 bytes\n";
    cout << "Urgent Pointer   : 2 bytes\n";
    cout << "Total Size       : "
         << sizeof(TCPHeader) << " bytes\n";

    // 4. UDP
    cout << "\n4. UDP HEADER\n";
    cout << "Source Port      : 2 bytes\n";
    cout << "Destination Port : 2 bytes\n";
    cout << "Length           : 2 bytes\n";
    cout << "Checksum         : 2 bytes\n";
    cout << "Total Size       : "
         << sizeof(UDPHeader) << " bytes\n";

    cout << "\nPacket header structures displayed successfully!\n";

    return 0;
}
