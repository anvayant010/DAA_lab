// Experiment 10(a): Say Hello to each other using TCP
// Server: ./hello server 7000        Client: ./hello client <ip> 7000
#include "netcompat.h"
#include <iostream>
#include <string>
using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 3) { cerr << "usage: see comment at top of file\n"; return 1; }
    bool server = string(argv[1]) == "server";
    if (!server && argc < 4) { cerr << "client needs <ip> <port>\n"; return 1; }
    int s = socket(AF_INET, SOCK_STREAM, 0);              // 1. socket()
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(stoi(argv[server ? 2 : 3]));
    char buf[1024];
    int conn = s;

    if (server) {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        listen(s, 5);                                      // 3. listen()
        cout << "Server waiting..." << endl;
        conn = accept(s, nullptr, nullptr);                // 4. accept()
        cout << "Client connected" << endl;
    } else {
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("connect"); return 1; }
    }

    string hello = server ? "Hello from Server!" : "Hello from Client!";
    if (!server) send(conn, hello.data(), hello.size(), 0);
    int n = recv(conn, buf, sizeof(buf) - 1, 0);
    if (n > 0) { buf[n] = '\0'; cout << "Peer says: " << buf << endl; }
    if (server) send(conn, hello.data(), hello.size(), 0);

    close(conn);
    if (server) close(s);
    return 0;
}
