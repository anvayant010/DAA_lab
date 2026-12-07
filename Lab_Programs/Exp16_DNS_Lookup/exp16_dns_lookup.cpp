// Experiment 16: DNS lookup  (name -> IP  and  IP -> name)
#include "netcompat.h"
#include <cstring>
#include <iostream>
#include <set>
#include <string>
using namespace std;

void forwardLookup(const string &host) {
    addrinfo hints{}, *res;
    hints.ai_family = AF_UNSPEC;                    // IPv4 and IPv6
    hints.ai_socktype = SOCK_STREAM;
    int rc = getaddrinfo(host.c_str(), nullptr, &hints, &res);
    if (rc != 0) { cout << "Lookup failed: " << gai_strerror(rc) << endl; return; }
    set<string> seen;
    for (addrinfo *p = res; p; p = p->ai_next) {
        char ip[INET6_ADDRSTRLEN];
        const void *a = (p->ai_family == AF_INET)
            ? (const void *)&((sockaddr_in *)p->ai_addr)->sin_addr
            : (const void *)&((sockaddr_in6 *)p->ai_addr)->sin6_addr;
        inet_ntop(p->ai_family, a, ip, sizeof(ip));
        if (seen.insert(ip).second)
            cout << (p->ai_family == AF_INET ? "IPv4: " : "IPv6: ") << ip << endl;
    }
    freeaddrinfo(res);
}

void reverseLookup(const string &ip) {
    sockaddr_in v4{};
    sockaddr_in6 v6{};
    sockaddr *sa;
    socklen_t len;
    if (inet_pton(AF_INET, ip.c_str(), &v4.sin_addr) == 1) {
        v4.sin_family = AF_INET;
        sa = (sockaddr *)&v4; len = sizeof(v4);
    } else if (inet_pton(AF_INET6, ip.c_str(), &v6.sin6_addr) == 1) {
        v6.sin6_family = AF_INET6;
        sa = (sockaddr *)&v6; len = sizeof(v6);
    } else { cout << "Invalid IP address" << endl; return; }
    char host[NI_MAXHOST];
    int rc = getnameinfo(sa, len, host, sizeof(host), nullptr, 0, NI_NAMEREQD);
    if (rc != 0) cout << "No name found: " << gai_strerror(rc) << endl;
    else cout << "Host name: " << host << endl;
}

int main() {
    int choice;
    string input;
    while (true) {
        cout << "\n1. Name -> IP   2. IP -> Name   0. Exit\nChoice: ";
        if (!(cin >> choice) || choice == 0) break;
        cout << (choice == 1 ? "Host name: " : "IP address: ");
        cin >> input;
        if (choice == 1) forwardLookup(input);
        else if (choice == 2) reverseLookup(input);
    }
    cout << endl;
    return 0;
}
