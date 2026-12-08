// Experiment 17: Decode Ethernet, IP, TCP and UDP headers from a capture file
// In Wireshark: File > Save As > "Wireshark/tcpdump/... - pcap"
// Run: analyze capture.pcap [max packets]
// Works with Ethernet captures and with Windows "Npcap Loopback" captures.
#include "netcompat.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

uint16_t be16(const uint8_t *p) { return (p[0] << 8) | p[1]; }
uint32_t be32(const uint8_t *p) { return ((uint32_t)be16(p) << 16) | be16(p + 2); }
uint32_t swap32(uint32_t v) { return __builtin_bswap32(v); }

void printMAC(const char *label, const uint8_t *m) {
    printf("    %-12s %02x:%02x:%02x:%02x:%02x:%02x\n",
           label, m[0], m[1], m[2], m[3], m[4], m[5]);
}

void tcp(const uint8_t *p, size_t n) {
    if (n < 20) return;
    printf("  [TCP]\n    Ports        %u -> %u\n", be16(p), be16(p + 2));
    printf("    Sequence     %u\n    Ack number   %u\n", be32(p + 4), be32(p + 8));
    printf("    Header len   %d bytes\n    Flags        ", (p[12] >> 4) * 4);
    const char *names[6] = {"FIN", "SYN", "RST", "PSH", "ACK", "URG"};
    for (int i = 0; i < 6; i++)
        if (p[13] & (1 << i)) printf("%s ", names[i]);
    printf("\n    Window       %u\n    Checksum     0x%04x\n", be16(p + 14), be16(p + 16));
}

void udp(const uint8_t *p, size_t n) {
    if (n < 8) return;
    printf("  [UDP]\n    Ports        %u -> %u\n", be16(p), be16(p + 2));
    printf("    Length       %u\n    Checksum     0x%04x\n", be16(p + 4), be16(p + 6));
}

void ipv4(const uint8_t *p, size_t n) {
    if (n < 20) return;
    int ihl = (p[0] & 0x0F) * 4;
    if (ihl < 20 || (size_t)ihl > n) return;
    char src[INET_ADDRSTRLEN], dst[INET_ADDRSTRLEN];
    in_addr srcAddr, dstAddr;
    memcpy(&srcAddr, p + 12, sizeof(srcAddr));
    memcpy(&dstAddr, p + 16, sizeof(dstAddr));
    inet_ntop(AF_INET, &srcAddr, src, sizeof(src));
    inet_ntop(AF_INET, &dstAddr, dst, sizeof(dst));
    printf("  [IPv4]\n    Version/IHL  %d / %d bytes\n", p[0] >> 4, ihl);
    printf("    Total length %u\n    Ident        0x%04x\n", be16(p + 2), be16(p + 4));
    printf("    Flags        DF=%d MF=%d  offset=%u\n", (p[6] >> 6) & 1,
           (p[6] >> 5) & 1, (be16(p + 6) & 0x1FFF) * 8);
    printf("    TTL          %d\n    Protocol     %d\n", p[8], p[9]);
    printf("    Checksum     0x%04x\n    Source       %s\n    Destination  %s\n",
           be16(p + 10), src, dst);
    if ((be16(p + 6) & 0x1FFF) != 0) return;     // later fragment: no L4 header
    if (p[9] == 6) tcp(p + ihl, n - ihl);
    else if (p[9] == 17) udp(p + ihl, n - ihl);
}

int main(int argc, char *argv[]) {
    if (argc < 2) { cerr << "usage: analyze file.pcap [count]\n"; return 1; }
    ifstream in(argv[1], ios::binary);
    int limit = (argc > 2) ? stoi(argv[2]) : 5;
    uint32_t gh[6];                               // 24-byte global header
    if (!in.read((char *)gh, 24)) { cerr << "cannot read file\n"; return 1; }
    bool swapped;
    if (gh[0] == 0xa1b2c3d4 || gh[0] == 0xa1b23c4d) swapped = false;
    else if (gh[0] == 0xd4c3b2a1 || gh[0] == 0x4d3cb2a1) swapped = true;
    else { cerr << "Not a pcap file (save as pcap, not pcapng)\n"; return 1; }
    uint32_t link = swapped ? swap32(gh[5]) : gh[5];
    if (link != 1 && link != 0) {
        cerr << "Only Ethernet (1) and Loopback (0) captures are supported\n"; return 1;
    }

    uint32_t rh[4];                               // per-packet header
    for (int num = 1; num <= limit && in.read((char *)rh, 16); num++) {
        uint32_t caplen = swapped ? swap32(rh[2]) : rh[2];
        if (caplen > 262144) break;               // corrupt file
        vector<uint8_t> d(caplen);
        if (!in.read((char *)d.data(), caplen)) break;
        printf("\n========== Packet %d (%u bytes) ==========\n", num, caplen);
        if (link == 0) {                          // Windows/BSD loopback capture
            if (caplen < 4) continue;
            printf("  [Null/Loopback header, 4 bytes - no MAC addresses]\n");
            ipv4(&d[4], caplen - 4);
            continue;
        }
        if (caplen < 14) continue;
        printf("  [Ethernet II]\n");
        printMAC("Destination", &d[0]);
        printMAC("Source", &d[6]);
        uint16_t type = be16(&d[12]);
        printf("    EtherType    0x%04x\n", type);
        if (type == 0x0800) ipv4(&d[14], caplen - 14);
        else if (type == 0x0806) printf("  [ARP packet]\n");
        else if (type == 0x86DD) printf("  [IPv6 packet]\n");
    }
    return 0;
}
