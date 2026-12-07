// Experiment 3: Hamming code for 7/8-bit ASCII, peer to peer over TCP
// Receiver: ./hamming recv 5003
// Sender  : ./hamming send <ip> 5003 <message> <7|8> [bit position to corrupt]
#include "netcompat.h"
#include <iostream>
#include <string>
using namespace std;

int parityBits(int m) {                       // smallest r: 2^r >= m + r + 1
    int r = 0;
    while ((1 << r) < m + r + 1) r++;
    return r;
}

// code[0] is position 1. Parity bits sit at positions 1,2,4,8 (even parity)
string encode(unsigned char c, int m) {
    int r = parityBits(m), n = m + r;
    string code(n, '0');
    int bit = m - 1;                          // data MSB first
    for (int pos = 1; pos <= n; pos++)
        if (pos & (pos - 1))                  // not a power of 2 -> data
            code[pos - 1] = ((c >> bit--) & 1) ? '1' : '0';
    for (int p = 1; p <= n; p <<= 1) {
        int ones = 0;
        for (int pos = 1; pos <= n; pos++)
            if ((pos & p) && code[pos - 1] == '1') ones++;
        if (ones % 2) code[p - 1] = '1';
    }
    return code;
}

// Corrects a single-bit error in place and returns the syndrome
int correct(string &code) {
    int n = code.size(), syndrome = 0;
    for (int pos = 1; pos <= n; pos++)
        if (code[pos - 1] == '1') syndrome ^= pos;
    if (syndrome >= 1 && syndrome <= n)
        code[syndrome - 1] ^= 1;              // '0' <-> '1'
    return syndrome;
}

char decode(const string &code) {
    int value = 0;
    for (int pos = 1; pos <= (int)code.size(); pos++)
        if (pos & (pos - 1)) value = value * 2 + (code[pos - 1] - '0');
    return (char)value;
}

bool readLine(int fd, string &line) {
    line.clear();
    char c;
    while (recv(fd, &c, 1, 0) == 1) {
        if (c == '\n') return true;
        line += c;
    }
    return false;
}

int main(int argc, char *argv[]) {
    if (argc < 3) { cerr << "usage: see comment at top of file\n"; return 1; }
    string mode = argv[1];
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;

    if (mode == "recv") {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0 || listen(s, 1) < 0) {
            perror("bind/listen"); return 1;
        }
        cout << "Waiting for sender..." << endl;
        int c = accept(s, nullptr, nullptr);
        string code, message;
        while (readLine(c, code)) {
            cout << "Received " << code;
            int syn = correct(code);
            if (syn == 0) cout << "  -> no error";
            else if (syn <= (int)code.size())
                cout << "  -> error at bit " << syn << ", corrected to " << code;
            else cout << "  -> uncorrectable (multiple errors)";
            char ch = decode(code);
            cout << "  -> '" << ch << "'" << endl;
            message += ch;
        }
        cout << "Final message: " << message << endl;
        close(c);
    } else {
        if (argc < 6) { cerr << "send <ip> <port> <msg> <7|8> [errbit]\n"; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) {
            perror("connect"); return 1;
        }
        string msg = argv[4];
        int m = stoi(argv[5]);
        int err = (argc > 6) ? stoi(argv[6]) : 0;
        for (unsigned char ch : msg) {
            string code = encode(ch, m);
            cout << "'" << ch << "' encoded: " << code;
            if (err >= 1 && err <= (int)code.size()) {
                code[err - 1] ^= 1;
                cout << "  sent with bit " << err << " flipped: " << code;
            }
            cout << endl;
            code += '\n';
            send(s, code.data(), code.size(), 0);
            sleepMs(100);                   // one packet per character
        }
    }
    close(s);
    return 0;
}
