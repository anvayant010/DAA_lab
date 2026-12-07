// Experiment 1: Line coding techniques
#include <iostream>
#include <string>
#include <vector>
using namespace std;

// Each bit = two half-bit samples. +1 = +V, 0 = zero, -1 = -V
typedef vector<int> Signal;

void put(Signal &s, int first, int second) {
    s.push_back(first);
    s.push_back(second);
}

Signal unipolarNRZ(const string &d) {          // 1 -> +V, 0 -> 0
    Signal s;
    for (char b : d) put(s, b == '1', b == '1');
    return s;
}
Signal polarNRZL(const string &d) {            // 1 -> +V, 0 -> -V
    Signal s;
    for (char b : d) { int v = (b == '1') ? 1 : -1; put(s, v, v); }
    return s;
}
Signal polarRZ(const string &d) {              // pulse returns to 0 mid-bit
    Signal s;
    for (char b : d) put(s, (b == '1') ? 1 : -1, 0);
    return s;
}
Signal nrzi(const string &d) {                 // 1 -> invert, 0 -> hold
    Signal s;
    int level = -1;                            // assumed starting level
    for (char b : d) {
        if (b == '1') level = -level;
        put(s, level, level);
    }
    return s;
}
Signal bipolarAMI(const string &d) {           // 0 -> 0, 1 -> alternate +V/-V
    Signal s;
    int last = -1;                             // so the first 1 is +V
    for (char b : d) {
        if (b == '1') { last = -last; put(s, last, last); }
        else put(s, 0, 0);
    }
    return s;
}
Signal manchester(const string &d) {           // IEEE 802.3: 0 = high->low, 1 = low->high
    Signal s;
    for (char b : d) {
        if (b == '1') put(s, -1, 1);
        else          put(s, 1, -1);
    }
    return s;
}
Signal diffManchester(const string &d) {       // 0 = transition at start, 1 = none
    Signal s;
    int level = 1;                             // level before the first bit
    for (char b : d) {
        if (b == '0') level = -level;
        int first = level;
        level = -level;                        // compulsory mid-bit transition
        put(s, first, level);
    }
    return s;
}

// Draw the waveform with text characters (3 rows: +V, 0, -V)
void draw(const string &name, const string &d, const Signal &s) {
    cout << "\n=== " << name << " ===\n     ";
    for (char b : d) cout << "|  " << b << "   ";
    cout << "|\n";
    const int level[3] = {1, 0, -1};
    const char *label[3] = {" +V  ", "  0  ", " -V  "};
    for (int r = 0; r < 3; r++) {
        cout << label[r];
        for (size_t i = 0; i < s.size(); i++) {
            bool edge = (i > 0 && s[i] != s[i - 1]);
            int hi = edge ? max(s[i], s[i - 1]) : 0;
            int lo = edge ? min(s[i], s[i - 1]) : 0;
            char join = ' ';
            if (edge && level[r] <= hi && level[r] >= lo) join = '|';
            else if (!edge && s[i] == level[r]) join = '_';
            cout << join << (s[i] == level[r] ? "__" : "  ");
        }
        cout << "\n";
    }
}

int main() {
    string data;
    cout << "Enter binary data: ";
    cin >> data;
    if (data.empty() || data.find_first_not_of("01") != string::npos) {
        cout << "Only 0s and 1s are allowed.\n";
        return 1;
    }
    int ch;
    cout << "1.Unipolar NRZ  2.Polar NRZ-L  3.Polar RZ  4.NRZ-I\n"
         << "5.Bipolar AMI   6.Manchester   7.Differential Manchester  0.All\n"
         << "Choice: ";
    cin >> ch;

    const string names[7] = {"Unipolar NRZ", "Polar NRZ-L", "Polar RZ",
        "NRZ Inverted (NRZ-I)", "Bipolar AMI", "Manchester",
        "Differential Manchester"};
    Signal (*fn[7])(const string &) = {unipolarNRZ, polarNRZL, polarRZ, nrzi,
        bipolarAMI, manchester, diffManchester};

    for (int i = 0; i < 7; i++)
        if (ch == 0 || ch == i + 1) draw(names[i], data, fn[i](data));
    return 0;
}
