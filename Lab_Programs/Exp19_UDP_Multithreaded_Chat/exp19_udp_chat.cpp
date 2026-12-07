// Experiment 19: Multithreaded peer-to-peer chat using UDP
// PC1: ./uchat 9100 <ip of PC2> 9101 Alice
// PC2: ./uchat 9101 <ip of PC1> 9100 Bob       (type /quit to leave)
#include "netcompat.h"
#include <atomic>
#include <iostream>
#include <string>
#include <thread>
using namespace std;

atomic<bool> running{true};

void receiveLoop(int s) {
    char buf[1500];
    while (running) {
        ssize_t n = recv(s, buf, sizeof(buf), 0);   // returns every 500 ms
        if (n > 0) cout << string(buf, n) << endl;
    }
}

int main(int argc, char *argv[]) {
    if (argc < 5) { cerr << "usage: uchat <myPort> <peerIP> <peerPort> <name>\n"; return 1; }
    int s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in me{}, peer{};
    me.sin_family = AF_INET;
    me.sin_port = htons(stoi(argv[1]));
    me.sin_addr.s_addr = INADDR_ANY;
    if (bind(s, (sockaddr *)&me, sizeof(me)) < 0) { perror("bind"); return 1; }

    peer.sin_family = AF_INET;
    peer.sin_port = htons(stoi(argv[3]));
    inet_pton(AF_INET, argv[2], &peer.sin_addr);

    setRecvTimeout(s, 500);

    thread rx(receiveLoop, s);           // thread 1: receive
    string line, name = argv[4];         // main thread: send
    while (getline(cin, line) && line != "/quit") {
        string msg = name + ": " + line;
        sendto(s, msg.data(), msg.size(), 0, (sockaddr *)&peer, sizeof(peer));
    }
    running = false;
    rx.join();
    close(s);
    return 0;
}
