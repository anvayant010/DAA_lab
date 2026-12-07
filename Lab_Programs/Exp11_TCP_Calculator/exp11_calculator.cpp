// Experiment 11: Arithmetic and Trigonometric calculator over TCP
// Server: ./calc server 7002        Client: ./calc client <ip> 7002
// Requests: "+ 5 3"  "- 9 4"  "* 6 7"  "/ 8 2"  "^ 2 10"
//           "sin 30" "cos 60" "tan 45"  (degrees)     "quit"
#include "netcompat.h"
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

string evaluate(const string &req) {
    istringstream in(req);
    string op;
    double a, b, r;
    in >> op;
    if (op == "+" || op == "-" || op == "*" || op == "/" || op == "^") {
        if (!(in >> a >> b)) return "ERROR: need two numbers";
        if (op == "+") r = a + b;
        else if (op == "-") r = a - b;
        else if (op == "*") r = a * b;
        else if (op == "^") r = pow(a, b);
        else {
            if (b == 0) return "ERROR: divide by zero";
            r = a / b;
        }
    } else if (op == "sin" || op == "cos" || op == "tan") {
        if (!(in >> a)) return "ERROR: need an angle";
        double rad = a * acos(-1.0) / 180.0;
        if (op == "sin") r = sin(rad);
        else if (op == "cos") r = cos(rad);
        else {
            if (fabs(cos(rad)) < 1e-12) return "ERROR: tan undefined";
            r = tan(rad);
        }
    } else return "ERROR: unknown operator";
    if (fabs(r) < 1e-12) r = 0;
    ostringstream out;
    out << "Result = " << r;
    return out.str();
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
    bool server = string(argv[1]) == "server";
    if (!server && argc < 4) { cerr << "client needs <ip> <port>\n"; return 1; }
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(stoi(argv[server ? 2 : 3]));
    string line, reply;

    if (server) {
        int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
        listen(s, 1);
        cout << "Calculator server ready" << endl;
        int c = accept(s, nullptr, nullptr);
        while (readLine(c, line) && line != "quit") {
            reply = evaluate(line);
            cout << line << "  ->  " << reply << endl;
            reply += '\n';
            send(c, reply.data(), reply.size(), 0);
        }
        close(c);
    } else {
        inet_pton(AF_INET, argv[2], &addr.sin_addr);
        if (connect(s, (sockaddr *)&addr, sizeof(addr)) < 0) { perror("connect"); return 1; }
        while (cout << "calc> " && getline(cin, line)) {
            string msg = line + "\n";
            send(s, msg.data(), msg.size(), 0);
            if (line == "quit" || !readLine(s, reply)) break;
            cout << reply << endl;
        }
    }
    close(s);
    return 0;
}
