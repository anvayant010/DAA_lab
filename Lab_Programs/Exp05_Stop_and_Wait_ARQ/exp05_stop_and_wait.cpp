// Experiment 5: Stop-and-Wait (One-bit) ARQ over UDP
// Receiver: ./saw recv 6000
// Sender  : ./saw send <ip> 6000 <number of frames> [frame to lose]
#include "netcompat.h"
#include <cstdio>
#include <iostream>
#include <string>
using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 3) { cerr << "usage: see comment at top of file\n"; return 1; }
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    char buf[256];

    if (string(argv[1]) == "recv") {
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        cout << "Receiver ready" << endl;
        int expected = 0;
        while (true) {
            sockaddr_in from{};
            socklen_t len = sizeof(from);
            int n = recvfrom(s, buf, sizeof(buf) - 1, 0, (sockaddr *)&from, &len);
            if (n <= 0) continue;
            buf[n] = '\0';
            if (string(buf) == "END") break;
            int seq;
            if (sscanf(buf, "FRAME %d", &seq) != 1) continue;
            if (seq == expected) {
                cout << "Got " << buf << " -> accepted" << endl;
                expected = 1 - expected;
            } else {
                cout << "Got " << buf << " -> duplicate, discarded" << endl;
            }
            string ack = "ACK " + to_string(expected);   // next frame wanted
            sendto(s, ack.data(), ack.size(), 0, (sockaddr *)&from, len);
        }
    } else {
        if (argc < 5) { cerr << "send <ip> <port> <frames> [lose]\n"; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        int total = stoi(argv[4]);
        int lose = (argc > 5) ? stoi(argv[5]) : -1;
        setRecvTimeout(s, 1000);
        int seq = 0;
        for (int i = 0; i < total; i++) {
            string frame = "FRAME " + to_string(seq) + " data" + to_string(i);
            while (true) {
                if (i == lose) {
                    cout << "Send " << frame << "  (lost in channel)" << endl;
                    lose = -1;
                } else {
                    cout << "Send " << frame << endl;
                    sendto(s, frame.data(), frame.size(), 0,
                           (sockaddr *)&addr, sizeof(addr));
                }
                int n = recv(s, buf, sizeof(buf) - 1, 0);
                if (n < 0) { cout << "  Timeout! retransmit" << endl; continue; }
                buf[n] = '\0';
                cout << "  Received " << buf << endl;
                if (string(buf) == "ACK " + to_string(1 - seq)) break;
            }
            seq = 1 - seq;                               // alternate 0,1
        }
        sendto(s, "END", 3, 0, (sockaddr *)&addr, sizeof(addr));
    }
    close(s);
    return 0;
}
