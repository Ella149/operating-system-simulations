#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

struct FileEntry {
    string name;
    int length;
    bool canRead, canWrite, canExecute;
};
struct UserEntry {
    string name;
    vector<FileEntry> files;
};
struct OpenEntry {
    int userIndex, fileIndex, pointer;
};

int findFile(const UserEntry& user, const string& name) {
    for (int i = 0; i < static_cast<int>(user.files.size()); ++i)
        if (user.files[i].name == name) return i;
    return -1;
}
int findOpen(const vector<OpenEntry>& afd, int userIndex, int fileIndex) {
    for (int i = 0; i < static_cast<int>(afd.size()); ++i)
        if (afd[i].userIndex == userIndex && afd[i].fileIndex == fileIndex) return i;
    return -1;
}
bool validName(const string& name) {
    if (name.empty() || name.size() > 32) return false;
    for (char c : name)
        if (!(isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) return false;
    return true;
}
void listFiles(const vector<UserEntry>& users) {
    cout << "\nMFD / root\n";
    for (const auto& u : users) {
        cout << "  UFD /" << u.name << "\n";
        for (const auto& f : u.files)
            cout << "    file " << f.name << " length=" << f.length << " protection="
                 << (f.canRead ? '1' : '0') << (f.canWrite ? '1' : '0')
                 << (f.canExecute ? '1' : '0') << "\n";
    }
}
void showHelp() {
    cout << "\nCommands:\n"
         << "  create <file> <length> <protection>   protection is three bits RWE, e.g. 110\n"
         << "  delete <file>\n  open <file>\n  close <file>\n"
         << "  read <file> <units>\n  write <file> <units>\n"
         << "  seek <file> <position>   (extra)\n"
         << "  chmod <file> <protection>   (extra)\n"
         << "  rename <old-name> <new-name>   (extra)\n"
         << "  execute <file>\n  dir\n  help\n  switch\n  bye\n";
}

int main() {
    int userCount, maxFiles, afdCapacity;
    cout << "Number of users (1-10): ";
    if (!(cin >> userCount) || userCount < 1 || userCount > 10) return 1;
    cout << "Maximum files per user (1-10): ";
    if (!(cin >> maxFiles) || maxFiles < 1 || maxFiles > 10) return 1;
    cout << "Maximum simultaneously open files (example: 5): ";
    if (!(cin >> afdCapacity) || afdCapacity < 1) return 1;
    cin.ignore(10000, '\n');

    vector<UserEntry> mfd;
    for (int i = 0; i < userCount; ++i)
        mfd.push_back({"user" + to_string(i + 1), vector<FileEntry>()});
    vector<OpenEntry> afd;
    cout << "\nCreated users:";
    for (const auto& u : mfd) cout << " " << u.name;
    cout << "\n";

    string username;
    while (true) {
        cout << "\nLogin username (or quit): ";
        if (!(cin >> username)) return 0;
        cin.ignore(10000, '\n');
        if (username == "quit") break;
        int ui = -1;
        for (int i = 0; i < userCount; ++i) if (mfd[i].name == username) ui = i;
        if (ui < 0) { cout << "No such user.\n"; continue; }

        cout << "Logged in as " << username << ". Only this user's directory is accessible.\n";
        showHelp();
        string line;
        while (true) {
            cout << username << "> ";
            if (!getline(cin, line)) return 0;
            istringstream in(line);
            string cmd, name, second, protection;
            int number;
            in >> cmd;
            if (cmd.empty()) continue;
            if (cmd == "help") { showHelp(); continue; }
            if (cmd == "dir") { listFiles(mfd); continue; }
            if (cmd == "switch") {
                cout << "Switching user; open files remain in AFD.\n";
                break;
            }
            if (cmd == "bye") {
                for (int i = static_cast<int>(afd.size()) - 1; i >= 0; --i) {
                    if (afd[i].userIndex == ui) {
                        cout << "Auto-close " << mfd[ui].files[afd[i].fileIndex].name << "\n";
                        afd.erase(afd.begin() + i);
                    }
                }
                cout << "Logged out.\n";
                break;
            }
            if (cmd == "create") {
                if (!(in >> name >> number >> protection) || !validName(name) || number < 0 ||
                    protection.size() != 3 || findFile(mfd[ui], name) >= 0 ||
                    static_cast<int>(mfd[ui].files.size()) >= maxFiles) {
                    cout << "Create failed: check name, length, protection, or directory capacity.\n";
                    continue;
                }
                if (protection.find_first_not_of("01") != string::npos) {
                    cout << "Protection must contain exactly three 0/1 bits (RWE).\n"; continue;
                }
                mfd[ui].files.push_back({name, number, protection[0] == '1',
                                         protection[1] == '1', protection[2] == '1'});
                cout << "Created " << name << ".\n";
                continue;
            }
            if (cmd == "delete") {
                if (!(in >> name)) { cout << "Usage: delete <file>\n"; continue; }
                int fi = findFile(mfd[ui], name);
                if (fi < 0) { cout << "No such file in this user's directory.\n"; continue; }
                if (findOpen(afd, ui, fi) >= 0) { cout << "Close the file before deleting it.\n"; continue; }
                mfd[ui].files.erase(mfd[ui].files.begin() + fi);
                cout << "Deleted " << name << ".\n";
                continue;
            }
            if (cmd == "open") {
                if (!(in >> name)) { cout << "Usage: open <file>\n"; continue; }
                int fi = findFile(mfd[ui], name);
                if (fi < 0) { cout << "No such file in this user's directory.\n"; continue; }
                if (find_if(afd.begin(), afd.end(), [ui](const OpenEntry& e) { return e.userIndex == ui; }) != afd.end()) {
                    cout << "This user already has one open file. Close it first.\n"; continue;
                }
                if (static_cast<int>(afd.size()) >= afdCapacity) { cout << "AFD is full.\n"; continue; }
                afd.push_back({ui, fi, 0});
                cout << "Opened " << name << " at pointer 0.\n";
                continue;
            }
            if (cmd == "close") {
                if (!(in >> name)) { cout << "Usage: close <file>\n"; continue; }
                int fi = findFile(mfd[ui], name), oi = fi < 0 ? -1 : findOpen(afd, ui, fi);
                if (oi < 0) { cout << "File is not open.\n"; continue; }
                afd.erase(afd.begin() + oi);
                cout << "Closed " << name << ".\n";
                continue;
            }
            if (cmd == "read" || cmd == "write" || cmd == "seek") {
                if (!(in >> name >> number)) { cout << "Usage: " << cmd << " <file> <units/position>\n"; continue; }
                int fi = findFile(mfd[ui], name), oi = fi < 0 ? -1 : findOpen(afd, ui, fi);
                if (oi < 0) { cout << "Open the file first.\n"; continue; }
                FileEntry& f = mfd[ui].files[fi];
                if (cmd == "read") {
                    if (!f.canRead) { cout << "Read permission denied.\n"; continue; }
                    if (number < 0) { cout << "Units must be non-negative.\n"; continue; }
                    afd[oi].pointer = min(f.length, afd[oi].pointer + number);
                    cout << "Read simulated; pointer=" << afd[oi].pointer << " (no file contents stored).\n";
                } else if (cmd == "write") {
                    if (!f.canWrite) { cout << "Write permission denied.\n"; continue; }
                    if (number < 0) { cout << "Units must be non-negative.\n"; continue; }
                    afd[oi].pointer += number;
                    f.length = max(f.length, afd[oi].pointer);
                    cout << "Write simulated; pointer=" << afd[oi].pointer << ", length=" << f.length << ".\n";
                } else {
                    if (number < 0 || number > f.length) { cout << "Position must be between 0 and file length.\n"; continue; }
                    afd[oi].pointer = number;
                    cout << "Pointer moved to " << number << ".\n";
                }
                continue;
            }
            if (cmd == "execute") {
                if (!(in >> name)) { cout << "Usage: execute <file>\n"; continue; }
                int fi = findFile(mfd[ui], name), oi = fi < 0 ? -1 : findOpen(afd, ui, fi);
                if (oi < 0) { cout << "Open the file first.\n"; continue; }
                if (!mfd[ui].files[fi].canExecute) { cout << "Execute permission denied.\n"; continue; }
                cout << "Execute simulated for " << name << ".\n";
                continue;
            }
            if (cmd == "chmod") {
                if (!(in >> name >> protection) || protection.size() != 3 ||
                    protection.find_first_not_of("01") != string::npos) {
                    cout << "Usage: chmod <file> <three RWE bits, e.g. 110>\n"; continue;
                }
                int fi = findFile(mfd[ui], name);
                if (fi < 0) { cout << "No such file.\n"; continue; }
                mfd[ui].files[fi].canRead = protection[0] == '1';
                mfd[ui].files[fi].canWrite = protection[1] == '1';
                mfd[ui].files[fi].canExecute = protection[2] == '1';
                cout << "Protection updated.\n";
                continue;
            }
            if (cmd == "rename") {
                if (!(in >> name >> second) || !validName(second)) { cout << "Usage: rename <old-name> <new-name>\n"; continue; }
                int fi = findFile(mfd[ui], name);
                if (fi < 0 || findFile(mfd[ui], second) >= 0) { cout << "Rename failed: source missing or target exists.\n"; continue; }
                int oi = findOpen(afd, ui, fi);
                mfd[ui].files[fi].name = second;
                cout << "Renamed " << name << " to " << second << ".\n";
                (void)oi;
                continue;
            }
            cout << "Unknown command. Type help.\n";
        }
    }
    cout << "File system simulation ended.\n";
    return 0;
}
