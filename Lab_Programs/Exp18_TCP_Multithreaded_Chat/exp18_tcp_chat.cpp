// Experiment 18: Multithreaded chat using TCP
// Server: exp18_tcp_chat.exe server 9000
// Client: exp18_tcp_chat.exe client <ip> 9000 <name> (type /quit to leave)
#include "netcompat.h"
#include <algorithm>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace std;

vector<int> clients;
mutex lockClients;                       // protects the shared list

void broadcast(const string &msg, int sender) {
    lock_guard<mutex> g(lockClients);
    for (int fd : clients)
        if (fd != sender) send(fd, msg.data(), msg.size(), MSG_NOSIGNAL);
}

void serveClient(int fd) {               // one thread per client
    char buf[1024];
    ssize_t n;
    while ((n = recv(fd, buf, sizeof(buf), 0)) > 0) {
        string msg(buf, n);
        cout << msg << flush;
        broadcast(msg, fd);
    }
    {
        lock_guard<mutex> g(lockClients);
        clients.erase(remove(clients.begin(), clients.end(), fd), clients.end());
    }
    close(fd);
}

void receiveLoop(int fd) {               // client's receiving thread
    char buf[1024];
    ssize_t n;
    while ((n = recv(fd, buf, sizeof(buf), 0)) > 0)
        cout << string(buf, n) << flush;
}

int main(int argc, char *argv[]) {
    if (argc < 3) { cerr << "usage: see comment at top of file\n"; return 1; }
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;

    if (string(argv[1]) == "server") {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_port = htons(stoi(argv[2]));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        listen(s, 10);
        cout << "Chat server running" << endl;
        while (true) {
            int c = accept(s, nullptr, nullptr);
            if (c < 0) continue;
            { lock_guard<mutex> g(lockClients); clients.push_back(c); }
            thread(serveClient, c).detach();
        }
    } else {
        if (argc < 5) { cerr << "client <ip> <port> <name>\n"; return 1; }
        addr.sin_port = htons(stoi(argv[3]));
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("connect"); return 1; }
        thread rx(receiveLoop, s);       // receive while we type
        string line, name = argv[4];
        while (getline(cin, line) && line != "/quit") {
            string msg = name + ": " + line + "\n";
            send(s, msg.data(), msg.size(), MSG_NOSIGNAL);
        }
        shutdown(s, SHUT_RDWR);          // wakes up the receiver thread
        rx.join();
        close(s);
    }
    return 0;
}
