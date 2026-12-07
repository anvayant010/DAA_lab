// Experiment 7: Selective Repeat ARQ over UDP
// Receiver: ./sr recv 6002 <window>
// Sender  : ./sr send <ip> 6002 <frames> <window> [frame to lose]
#include "netcompat.h"
#include <chrono>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

int main(int argc, char *argv[]) {
    if (argc < 4) { cerr << "usage: see comment at top of file\n"; return 1; }
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    char buf[256];

    if (string(argv[1]) == "recv") {
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        int window = stoi(argv[3]), base = 0;
        vector<bool> got(10000, false);
        cout << "Receiver ready" << endl;
        while (true) {
            sockaddr_in from{};
            socklen_t len = sizeof(from);
            int n = recvfrom(s, buf, sizeof(buf) - 1, 0, (sockaddr *)&from, &len);
            if (n <= 0) continue;
            buf[n] = '\0';
            if (string(buf) == "END") break;
            int seq;
            if (sscanf(buf, "FRAME %d", &seq) != 1 || seq < 0 || seq >= 10000) continue;
            if (seq >= base + window) continue;         // beyond window
            if (seq >= base && !got[seq]) {
                got[seq] = true;
                cout << "Got frame " << seq
                     << (seq == base ? " -> accepted" : " -> buffered") << endl;
            }
            while (got[base]) {                         // deliver in order
                cout << "   deliver " << base << " to upper layer" << endl;
                base++;
            }
            string ack = "ACK " + to_string(seq);       // individual ACK
            sendto(s, ack.data(), ack.size(), 0, (sockaddr *)&from, len);
        }
    } else {
        if (argc < 6) { cerr << "send <ip> <port> <frames> <window> [lose]\n"; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        int total = stoi(argv[4]), window = stoi(argv[5]);
        int lose = (argc > 6) ? stoi(argv[6]) : -1;
        setRecvTimeout(s, 100);
        vector<bool> acked(total, false);
        vector<Clock::time_point> sentAt(total);        // one timer per frame

        auto transmit = [&](int i) {
            string f = "FRAME " + to_string(i);
            sentAt[i] = Clock::now();
            if (i == lose) {
                cout << "Send frame " << i << "  (lost)" << endl;
                lose = -1;
                return;
            }
            cout << "Send frame " << i << endl;
            sendto(s, f.data(), f.size(), 0, (sockaddr *)&addr, sizeof(addr));
        };

        int base = 0, next = 0;
        while (base < total) {
            while (next < base + window && next < total) transmit(next++);
            int n = recv(s, buf, sizeof(buf) - 1, 0);
            if (n > 0) {
                buf[n] = '\0';
                int a;
                if (sscanf(buf, "ACK %d", &a) == 1 && a >= 0 && a < total) {
                    acked[a] = true;
                    cout << "  ACK " << a << endl;
                    while (base < total && acked[base]) base++;
                }
            }
            for (int i = base; i < next; i++)           // check timers
                if (!acked[i] && Clock::now() - sentAt[i] > chrono::seconds(1)) {
                    cout << "Timeout for frame " << i << " only" << endl;
                    transmit(i);
                }
        }
        sendto(s, "END", 3, 0, (sockaddr *)&addr, sizeof(addr));
    }
    close(s);
    return 0;
}
