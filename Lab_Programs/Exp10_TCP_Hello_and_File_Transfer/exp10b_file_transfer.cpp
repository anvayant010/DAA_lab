// Experiment 10(b): File transfer using TCP
// Receiver (server): ./ftp server 7001 <save-as>
// Sender   (client): ./ftp client <ip> 7001 <file>
#include "netcompat.h"
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 4) { cerr << "usage: see comment at top of file\n"; return 1; }
    bool server = string(argv[1]) == "server";
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    char buf[4096];
    long total = 0;

    if (server) {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        listen(s, 1);
        cout << "Waiting for file..." << endl;
        int c = accept(s, nullptr, nullptr);
        ofstream out(argv[3], ios::binary);
        if (!out) { cerr << "cannot create output file\n"; return 1; }
        int n;
        while ((n = recv(c, buf, sizeof(buf), 0)) > 0) {   // 0 = peer closed
            out.write(buf, n);
            total += n;
        }
        cout << "Saved " << total << " bytes to " << argv[3] << endl;
        close(c);
    } else {
        if (argc < 5) { cerr << "client <ip> <port> <file>\n"; return 1; }
        ifstream in(argv[4], ios::binary);
        if (!in) { cerr << "cannot open " << argv[4] << endl; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("connect"); return 1; }
        while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
            ssize_t len = in.gcount(), done = 0;
            while (done < len) {                           // send() may be partial
                ssize_t k = send(s, buf + done, len - done, 0);
                if (k <= 0) { perror("send"); return 1; }
                done += k;
            }
            total += len;
        }
        cout << "Sent " << total << " bytes" << endl;
    }
    close(s);
    return 0;
}
