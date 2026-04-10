#include "Config.h"
#include <fstream>
#include <stdexcept>
#include <iostream>

using namespace std;

string Config::trim(const string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (string::npos == first) return str;
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

void Config::load(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) throw runtime_error("Config file not found: " + filename);

    string line;
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t delimiterPos = line.find('=');
        if (delimiterPos != string::npos) {
            string key = line.substr(0, delimiterPos);
            string value = line.substr(delimiterPos + 1);
            settings[trim(key)] = trim(value);
        }
    }
}

string Config::get(const string& key) {
    if (settings.find(key) == settings.end()) throw runtime_error("Key not found in config: " + key);
    return settings[key];
}