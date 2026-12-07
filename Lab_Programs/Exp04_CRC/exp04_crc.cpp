// Experiment 4: CRC-8 error detection and correction, peer to peer over TCP
// Generator G(x) = x^8 + x^2 + x + 1  (100000111)
// Receiver: ./crc recv 5004
// Sender  : ./crc send <ip> 5004 <message> [errors to inject: 0, 1 or 2]
#include "netcompat.h"
#include <iostream>
#include <string>
using namespace std;

const string GEN = "100000111";

string mod2div(string bits) {                 // remainder of modulo-2 division
    for (size_t i = 0; i + GEN.size() <= bits.size(); i++)
        if (bits[i] == '1')
            for (size_t j = 0; j < GEN.size(); j++)
                bits[i + j] = (bits[i + j] == GEN[j]) ? '0' : '1';
    return bits.substr(bits.size() - (GEN.size() - 1));
}

string toBits(unsigned char c) {
    string s;
    for (int i = 7; i >= 0; i--) s += ((c >> i) & 1) ? '1' : '0';
    return s;
}

// For a 16-bit codeword every single-bit error has a unique remainder,
// so try flipping each bit until the remainder becomes zero.
int correctOneBit(string &cw) {
    for (size_t i = 0; i < cw.size(); i++) {
        cw[i] ^= 1;
        if (mod2div(cw) == "00000000") return i + 1;
        cw[i] ^= 1;
    }
    return 0;                                 // 2 (or more) errors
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

void sendLine(int fd, string s) {
    s += '\n';
    send(fd, s.data(), s.size(), 0);
}

int main(int argc, char *argv[]) {
    if (argc < 3) { cerr << "usage: see comment at top of file\n"; return 1; }
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;

    if (string(argv[1]) == "recv") {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0 || listen(s, 1) < 0) {
            perror("bind/listen"); return 1;
        }
        cout << "Waiting for sender..." << endl;
        int c = accept(s, nullptr, nullptr);
        string cw, message;
        while (readLine(c, cw)) {
            cout << "Received " << cw << " remainder " << mod2div(cw);
            if (mod2div(cw) != "00000000") {
                int pos = correctOneBit(cw);
                if (pos) cout << " -> bit " << pos << " wrong, corrected";
                else {
                    cout << " -> multiple errors, NAK" << endl;
                    sendLine(c, "NAK");
                    continue;
                }
            } else cout << " -> OK";
            char ch = (char)stoi(cw.substr(0, 8), nullptr, 2);
            cout << " -> '" << ch << "'" << endl;
            message += ch;
            sendLine(c, "ACK");
        }
        cout << "Final message: " << message << endl;
        close(c);
    } else {
        if (argc < 5) { cerr << "send <ip> <port> <msg> [errors]\n"; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) {
            perror("connect"); return 1;
        }
        int errors = (argc > 5) ? stoi(argv[5]) : 0;
        for (unsigned char ch : string(argv[4])) {
            string data = toBits(ch);
            string cw = data + mod2div(data + "00000000");
            string reply;
            bool first = true;
            do {
                string tx = cw;
                if (first && errors >= 1) tx[2] ^= 1;   // noise on 1st attempt
                if (first && errors >= 2) tx[5] ^= 1;
                cout << "'" << ch << "' codeword " << cw << " sent " << tx;
                sendLine(s, tx);
                if (!readLine(s, reply)) return 1;
                cout << " <- " << reply << endl;
                first = false;
            } while (reply != "ACK");                   // retransmit on NAK
        }
    }
    close(s);
    return 0;
}
