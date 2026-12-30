#include <algorithm>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
using namespace std;

const int STREAM_SIZE = 320;
const int PAGE_SIZE = 10; // 1 KB page / 100-byte instruction address unit

vector<int> makeAddressStream(mt19937& gen) {
    // Keep all derived addresses inside [0, 319] and leave room for m'+2.
    uniform_int_distribution<int> firstDist(0, STREAM_SIZE - 2);
    vector<int> stream;
    stream.reserve(STREAM_SIZE);
    while (static_cast<int>(stream.size()) < STREAM_SIZE) {
        int m = firstDist(gen);
        stream.push_back(m);
        if (stream.size() == STREAM_SIZE) break;
        stream.push_back(m + 1);
        if (stream.size() == STREAM_SIZE) break;

        uniform_int_distribution<int> frontDist(0, min(m + 1, STREAM_SIZE - 3));
        int mp = frontDist(gen);
        stream.push_back(mp);
        if (stream.size() == STREAM_SIZE) break;
        stream.push_back(mp + 1);
        if (stream.size() == STREAM_SIZE) break;

        int low = mp + 2;
        uniform_int_distribution<int> backDist(low, STREAM_SIZE - 1);
        stream.push_back(backDist(gen));
    }
    return stream;
}

int simulate(const vector<int>& pages, int frames, int algorithm) {
    vector<int> memory;
    vector<int> lastUsed(32, -1), frequency(32, 0), loadedAt(32, -1);
    int faults = 0;
    for (int t = 0; t < static_cast<int>(pages.size()); ++t) {
        int page = pages[t];
        auto found = find(memory.begin(), memory.end(), page);
        if (found != memory.end()) {
            lastUsed[page] = t;
            ++frequency[page];
            continue;
        }
        ++faults;
        if (static_cast<int>(memory.size()) < frames) {
            memory.push_back(page);
            loadedAt[page] = t;
            lastUsed[page] = t;
            frequency[page] = 1;
            continue;
        }

        int victimIndex = 0;
        if (algorithm == 1) { // OPT: evict the page used farthest in future
            int farthest = -1;
            for (int i = 0; i < static_cast<int>(memory.size()); ++i) {
                int next = STREAM_SIZE;
                for (int k = t + 1; k < STREAM_SIZE; ++k)
                    if (pages[k] == memory[i]) { next = k; break; }
                if (next > farthest) { farthest = next; victimIndex = i; }
            }
        } else if (algorithm == 2) { // LRU
            int oldest = STREAM_SIZE + 1;
            for (int i = 0; i < static_cast<int>(memory.size()); ++i)
                if (lastUsed[memory[i]] < oldest) {
                    oldest = lastUsed[memory[i]]; victimIndex = i;
                }
        } else if (algorithm == 3) { // FIFO
            int oldest = STREAM_SIZE + 1;
            for (int i = 0; i < static_cast<int>(memory.size()); ++i)
                if (loadedAt[memory[i]] < oldest) {
                    oldest = loadedAt[memory[i]]; victimIndex = i;
                }
        } else { // LFU; ties are broken by oldest load time
            int least = STREAM_SIZE + 1, oldest = STREAM_SIZE + 1;
            for (int i = 0; i < static_cast<int>(memory.size()); ++i) {
                int p = memory[i];
                if (frequency[p] < least ||
                    (frequency[p] == least && loadedAt[p] < oldest)) {
                    least = frequency[p]; oldest = loadedAt[p]; victimIndex = i;
                }
            }
        }
        memory[victimIndex] = page;
        loadedAt[page] = t;
        lastUsed[page] = t;
        frequency[page] = 1;
    }
    return faults;
}

int main() {
    random_device rd;
    mt19937 gen(rd());
    vector<int> addresses = makeAddressStream(gen);
    vector<int> pages;
    pages.reserve(STREAM_SIZE);
    for (int address : addresses) pages.push_back(address / PAGE_SIZE);

    cout << "Start memory management simulation.\n";
    cout << "Generated " << addresses.size() << " instruction addresses (0..319).\n";
    cout << "Address stream:\n";
    for (int i = 0; i < STREAM_SIZE; ++i)
        cout << setw(4) << addresses[i] << ((i + 1) % 20 == 0 ? '\n' : ' ');
    cout << "\nPage stream (10 instructions per page):\n";
    for (int i = 0; i < STREAM_SIZE; ++i)
        cout << setw(2) << pages[i] << ((i + 1) % 20 == 0 ? '\n' : ' ');

    cout << "\nSelect algorithm: 0=all, 1=OPT, 2=LRU, 3=FIFO, 4=LFU: ";
    int choice;
    if (!(cin >> choice) || choice < 0 || choice > 4) {
        cerr << "Please enter a number from 0 to 4.\n";
        return 1;
    }

    const string names[] = {"", "OPT", "LRU", "FIFO", "LFU"};
    cout << "\nPage-fault rate and hit rate by memory capacity\n";
    cout << left << setw(10) << "Frames" << setw(10) << "Algorithm"
         << setw(14) << "Faults" << "Hit rate\n";
    int first = choice == 0 ? 1 : choice;
    int last = choice == 0 ? 4 : choice;
    for (int frames = 4; frames <= 32; ++frames) {
        for (int algorithm = first; algorithm <= last; ++algorithm) {
            int faults = simulate(pages, frames, algorithm);
            double hitRate = 1.0 - static_cast<double>(faults) / STREAM_SIZE;
            cout << left << setw(10) << frames << setw(10) << names[algorithm]
                 << setw(14) << faults << fixed << setprecision(4) << hitRate << '\n';
        }
    }
    return 0;
}
