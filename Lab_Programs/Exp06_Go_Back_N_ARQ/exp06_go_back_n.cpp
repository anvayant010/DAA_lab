// Experiment 6: Go-Back-N ARQ over UDP
// Receiver: ./gbn recv 6001
// Sender  : ./gbn send <ip> 6001 <frames> <window> [frame to lose]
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
        int expected = 0;                       // receiver window = 1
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
                cout << "Got frame " << seq << " -> accepted" << endl;
                expected++;
            } else {
                cout << "Got frame " << seq << " -> out of order, discarded" << endl;
            }
            string ack = "ACK " + to_string(expected);   // cumulative
            sendto(s, ack.data(), ack.size(), 0, (sockaddr *)&from, len);
        }
    } else {
        if (argc < 6) { cerr << "send <ip> <port> <frames> <window> [lose]\n"; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        int total = stoi(argv[4]), window = stoi(argv[5]);
        int lose = (argc > 6) ? stoi(argv[6]) : -1;
        setRecvTimeout(s, 1000);
        int base = 0, next = 0;
        while (base < total) {
            while (next < base + window && next < total) {   // fill window
                string f = "FRAME " + to_string(next);
                if (next == lose) {
                    cout << "Send frame " << next << "  (lost)" << endl;
                    lose = -1;
                } else {
                    cout << "Send frame " << next << endl;
                    sendto(s, f.data(), f.size(), 0, (sockaddr *)&addr, sizeof(addr));
                }
                next++;
            }
            int n = recv(s, buf, sizeof(buf) - 1, 0);
            if (n < 0) {
                cout << "Timeout! go back to frame " << base << endl;
                next = base;                    // resend whole window
                continue;
            }
            buf[n] = '\0';
            int ack;
            if (sscanf(buf, "ACK %d", &ack) == 1 && ack > base) {
                base = ack;                     // slide window
                cout << "  ACK " << ack << " -> window starts at " << base << endl;
            }
        }
        sendto(s, "END", 3, 0, (sockaddr *)&addr, sizeof(addr));
    }
    close(s);
    return 0;
}
