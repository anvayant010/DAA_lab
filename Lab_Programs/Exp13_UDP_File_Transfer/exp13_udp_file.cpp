// Experiment 13: Reliable file transfer over UDP (script/text/audio/video)
// Receiver: ./udpfile recv 8000 <save-as>
// Sender  : ./udpfile send <ip> 8000 <file>
// Packet  : 4-byte sequence number + up to 1024 data bytes
//           A packet with no data marks the end of file.
#include "netcompat.h"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

const int CHUNK = 1024;
struct Packet { uint32_t seq; char data[CHUNK]; };

int main(int argc, char *argv[]) {
    if (argc < 4) { cerr << "usage: see comment at top of file\n"; return 1; }
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    Packet p;
    long bytes = 0;

    if (string(argv[1]) == "recv") {
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        ofstream out(argv[3], ios::binary);
        cout << "Waiting for file..." << endl;
        uint32_t expected = 0;
        while (true) {
            sockaddr_in from{};
            socklen_t len = sizeof(from);
            ssize_t n = recvfrom(s, (char *)&p, sizeof(p), 0, (sockaddr *)&from, &len);
            if (n < 4) continue;
            uint32_t seq = ntohl(p.seq);
            bool last = false;
            if (seq == expected) {
                if (n == 4) last = true;
                else { out.write(p.data, n - 4); bytes += n - 4; }
                expected++;
            }
            uint32_t ack = htonl(seq);               // ACK duplicates too
            if (seq < expected)
                sendto(s, (const char *)&ack, 4, 0, (sockaddr *)&from, len);
            if (last) break;
        }
        // Stay for a moment in case the final ACK was lost
        setRecvTimeout(s, 2000);
        sockaddr_in from{};
        socklen_t len = sizeof(from);
        while (recvfrom(s, (char *)&p, sizeof(p), 0, (sockaddr *)&from, &len) >= 4)
            sendto(s, (const char *)&p.seq, 4, 0, (sockaddr *)&from, len);
        cout << "Saved " << bytes << " bytes to " << argv[3] << endl;
    } else {
        if (argc < 5) { cerr << "send <ip> <port> <file>\n"; return 1; }
        ifstream in(argv[4], ios::binary);
        if (!in) { cerr << "cannot open " << argv[4] << endl; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        setRecvTimeout(s, 500);

        uint32_t seq = 0;
        while (true) {
            in.read(p.data, CHUNK);
            size_t n = in.gcount();                   // 0 at end of file
            p.seq = htonl(seq);
            int tries = 0;
            uint32_t ack = 0;
            while (true) {                            // stop-and-wait
                sendto(s, (const char *)&p, 4 + n, 0, (sockaddr *)&addr, sizeof(addr));
                if (recv(s, (char *)&ack, 4, 0) == 4 && ntohl(ack) == seq) break;
                if (++tries == 20) { cerr << "receiver not responding\n"; return 1; }
            }
            if (n == 0) break;
            bytes += n;
            seq++;
        }
        cout << "Sent " << bytes << " bytes in " << seq << " packets" << endl;
    }
    close(s);
    return 0;
}
