#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

struct Job {
    string name;
    int arrival, burst, need, priority;
    int start = -1, finish = -1;
};

void printResults(const string& title, vector<Job> jobs) {
    cout << "\n" << title << "\n";
    double turnSum = 0, weightedSum = 0;
    cout << left << setw(10) << "Job" << setw(10) << "Start" << setw(10)
         << "Finish" << setw(10) << "Turnaround" << "Weighted\n";
    for (const auto& j : jobs) {
        int turn = j.finish - j.arrival;
        double weighted = static_cast<double>(turn) / j.burst;
        turnSum += turn; weightedSum += weighted;
        cout << left << setw(10) << j.name << setw(10) << j.start << setw(10)
             << j.finish << setw(10) << turn << fixed << setprecision(2)
             << weighted << "\n";
    }
    cout << "Average turnaround=" << turnSum / jobs.size()
         << ", average weighted turnaround=" << weightedSum / jobs.size() << "\n";
}

int main() {
    int n;
    cout << "Job count: ";
    if (!(cin >> n) || n <= 0) return 1;
    vector<Job> jobs(n);
    for (int i = 0; i < n; ++i) {
        jobs[i].name = "J" + to_string(i + 1);
        cout << jobs[i].name << " arrival burst resource_need priority: ";
        cin >> jobs[i].arrival >> jobs[i].burst >> jobs[i].need >> jobs[i].priority;
        if (jobs[i].arrival < 0 || jobs[i].burst <= 0 || jobs[i].need < 0) {
            cerr << "Invalid job data.\n"; return 1;
        }
    }

    // Part 2: multiprogram FCFS with a finite shared resource pool.
    int capacity;
    cout << "Total resource units available: ";
    cin >> capacity;
    if (capacity < 0) return 1;
    for (const auto& j : jobs) if (j.need > capacity) {
        cerr << j.name << " requires more resources than the system owns.\n";
        return 1;
    }
    vector<int> order(n), remaining(n), resident(n, 0);
    for (int i = 0; i < n; ++i) { order[i] = i; remaining[i] = jobs[i].burst; }
    stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return jobs[a].arrival < jobs[b].arrival;
    });
    int available = capacity, time = 0, finished = 0, running = -1;
    // Jobs may reside and hold resources while waiting for the single CPU.
    // The CPU itself runs one FCFS job at a time, without preemption.
    while (finished < n) {
        for (int index : order) {
            Job& j = jobs[index];
            if (!resident[index] && j.finish == -1 && j.arrival <= time && j.need <= available) {
                resident[index] = 1;
                available -= j.need;
                cout << "t=" << time << ": admit " << j.name
                     << " (resources allocated=" << j.need << ", available="
                     << available << ")\n";
            }
        }
        if (running == -1) {
            for (int index : order) if (resident[index] && jobs[index].start == -1) {
                running = index;
                jobs[index].start = time;
                cout << "t=" << time << ": CPU starts " << jobs[index].name << "\n";
                break;
            }
        }
        if (running == -1) {
            ++time;
            continue;
        }
        --remaining[running];
        ++time;
        if (remaining[running] == 0) {
            Job& j = jobs[running];
            j.finish = time;
            available += j.need;
            resident[running] = 0;
            cout << "t=" << time << ": finish " << j.name
                 << " (resources released=" << j.need << ", available="
                 << available << ")\n";
            ++finished;
            running = -1;
        }
    }
    printResults("Part 2: multiprogram FCFS", jobs);

    // Part 3: preemptive priority scheduling; larger number means higher priority.
    vector<int> left(n), first(n, -1), done(n, 0);
    for (int i = 0; i < n; ++i) left[i] = jobs[i].burst;
    vector<Job> priorityJobs = jobs;
    int completed = 0, now = 0;
    while (completed < n) {
        int pick = -1;
        for (int i = 0; i < n; ++i) if (!done[i] && jobs[i].arrival <= now &&
            (pick == -1 || jobs[i].priority > jobs[pick].priority ||
             (jobs[i].priority == jobs[pick].priority && jobs[i].arrival < jobs[pick].arrival))) pick = i;
        if (pick == -1) { ++now; continue; }
        if (first[pick] == -1) first[pick] = now;
        cout << "t=" << now << " run " << jobs[pick].name << " (priority " << jobs[pick].priority << ")\n";
        --left[pick]; ++now;
        if (left[pick] == 0) {
            done[pick] = 1; ++completed;
            priorityJobs[pick].start = first[pick];
            priorityJobs[pick].finish = now;
        }
    }
    printResults("Part 3: preemptive priority", priorityJobs);
    return 0;
}
