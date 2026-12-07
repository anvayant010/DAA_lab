// Experiment 12: Audio / Video file transfer over TCP with verification
// Receiver: ./media server 7003
// Sender  : ./media client <ip> 7003 <song.mp3 | movie.mp4>
// Protocol: header "name size checksum\n" followed by the raw bytes
#include "netcompat.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

// FNV-1a hash, updated chunk by chunk
void hashUpdate(uint32_t &h, const char *p, size_t n) {
    for (size_t i = 0; i < n; i++) { h ^= (unsigned char)p[i]; h *= 16777619u; }
}

bool sendAll(int fd, const char *p, size_t n) {
    while (n > 0) {
        ssize_t k = send(fd, p, n, 0);
        if (k <= 0) return false;
        p += k;
        n -= k;
    }
    return true;
}

int main(int argc, char *argv[]) {
    if (argc < 3) { cerr << "usage: see comment at top of file\n"; return 1; }
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    char buf[8192];
    uint32_t h = 2166136261u;

    if (string(argv[1]) == "server") {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        listen(s, 1);
        cout << "Waiting for media file..." << endl;
        int c = accept(s, nullptr, nullptr);

        string header;
        char ch;
        while (recv(c, &ch, 1, 0) == 1 && ch != '\n') header += ch;
        istringstream hs(header);
        string name;
        long size = 0, got = 0;
        uint32_t expected = 0;
        hs >> name >> size >> expected;
        name = "received_" + name.substr(name.find_last_of('/') + 1);

        ofstream out(name, ios::binary);
        while (got < size) {
            ssize_t n = recv(c, buf, min<long>(sizeof(buf), size - got), 0);
            if (n <= 0) break;
            out.write(buf, n);
            hashUpdate(h, buf, n);
            got += n;
        }
        cout << "Received " << got << "/" << size << " bytes -> " << name << endl;
        cout << (got == size && h == expected ? "Integrity check PASSED"
                                              : "Integrity check FAILED") << endl;
        close(c);
    } else {
        if (argc < 5) { cerr << "client <ip> <port> <file>\n"; return 1; }
        string path = argv[4];
        ifstream in(path, ios::binary);
        if (!in) { cerr << "cannot open " << path << endl; return 1; }
        long size = 0;
        while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {   // 1st pass
            hashUpdate(h, buf, in.gcount());
            size += in.gcount();
        }
        in.clear();
        in.seekg(0);

        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("connect"); return 1; }

        string name = path.substr(path.find_last_of('/') + 1);
        replace(name.begin(), name.end(), ' ', '_');
        string header = name + " " + to_string(size) + " " + to_string(h) + "\n";
        sendAll(s, header.data(), header.size());

        long sent = 0;
        int shown = 0;
        while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {   // 2nd pass
            if (!sendAll(s, buf, in.gcount())) { perror("send"); return 1; }
            sent += in.gcount();
            int pct = (int)(100 * sent / size);
            if (pct >= shown + 25) {
                shown = pct / 25 * 25;
                cout << "Sent " << shown << "%" << endl;
            }
        }
        cout << "Done: " << sent << " bytes" << endl;
    }
    close(s);
    return 0;
}
