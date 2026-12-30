#include <algorithm>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
using namespace std;

struct Process {
    string name;
    int cpu, remaining, priority, quantum;
    int finish = 0;
};

void printSummary(const string& title, const vector<Process>& p, int n) {
    cout << "\n" << title << "\n";
    cout << left << setw(10) << "Process" << setw(12) << "CPU time"
         << setw(12) << "Finish" << setw(12) << "Turnaround" << "Weighted\n";
    double sumTurn = 0, sumWeighted = 0;
    for (const auto& x : p) {
        int turn = x.finish; // all generated processes arrive at time zero
        double weighted = static_cast<double>(turn) / x.cpu;
        sumTurn += turn;
        sumWeighted += weighted;
        cout << left << setw(10) << x.name << setw(12) << x.cpu
             << setw(12) << x.finish << setw(12) << turn
             << fixed << setprecision(2) << weighted << '\n';
    }
    cout << "Average turnaround=" << sumTurn / n
         << ", average weighted turnaround=" << sumWeighted / n << "\n";
}

int main() {
    int n;
    cout << "Enter process count (4-8): ";
    if (!(cin >> n) || n < 4 || n > 8) {
        cerr << "Process count must be from 4 to 8.\n";
        return 1;
    }

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> cpuDist(1, 20);
    uniform_int_distribution<int> priorityDist(1, 10);
    uniform_int_distribution<int> quantumDist(1, 4);

    vector<Process> original;
    for (int i = 0; i < n; ++i) {
        int cpu = cpuDist(gen);
        Process p;
        p.name = "P" + to_string(i + 1);
        p.cpu = cpu;
        p.remaining = cpu;
        p.priority = priorityDist(gen);
        p.quantum = quantumDist(gen);
        p.finish = 0;
        original.push_back(p);
    }

    cout << "\nGenerated processes (all arrive at time 0):\n";
    cout << left << setw(10) << "Process" << setw(12) << "CPU time"
         << setw(12) << "Initial priority" << "RR quantum\n";
    for (const auto& p : original)
        cout << left << setw(10) << p.name << setw(12) << p.cpu
             << setw(18) << p.priority << p.quantum << '\n';

    // Dynamic-priority scheduling: at each tick run the ready process with
    // the highest current priority; after one CPU tick its priority decreases.
    vector<Process> dyn = original;
    int now = 0, complete = 0;
    cout << "\nDynamic-priority scheduling (larger value has higher priority):\n";
    while (complete < n) {
        int pick = -1;
        for (int i = 0; i < n; ++i) if (dyn[i].remaining > 0 &&
            (pick == -1 || dyn[i].priority > dyn[pick].priority ||
             (dyn[i].priority == dyn[pick].priority && i < pick))) pick = i;
        cout << "t=" << now << " run " << dyn[pick].name
             << " priority=" << dyn[pick].priority << '\n';
        --dyn[pick].remaining;
        --dyn[pick].priority;
        ++now;
        if (dyn[pick].remaining == 0) {
            dyn[pick].finish = now;
            ++complete;
            cout << "t=" << now << " finish " << dyn[pick].name << '\n';
        }
    }
    printSummary("Dynamic-priority results", dyn, n);

    // Round robin: each process uses its generated quantum, then joins the tail.
    vector<Process> rr = original;
    vector<int> queue;
    for (int i = 0; i < n; ++i) queue.push_back(i);
    now = 0;
    size_t head = 0;
    cout << "\nRound-robin scheduling (per-process quantum shown above):\n";
    while (head < queue.size()) {
        int i = queue[head++];
        int slice = min(rr[i].quantum, rr[i].remaining);
        cout << "t=" << now << " run " << rr[i].name << " for " << slice
             << " unit(s), remaining=" << rr[i].remaining - slice << '\n';
        now += slice;
        rr[i].remaining -= slice;
        if (rr[i].remaining == 0) {
            rr[i].finish = now;
            cout << "t=" << now << " finish " << rr[i].name << '\n';
        } else {
            queue.push_back(i);
        }
    }
    printSummary("Round-robin results", rr, n);
    return 0;
}
