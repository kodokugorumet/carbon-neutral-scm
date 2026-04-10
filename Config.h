#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <map>

class Config {
private:
    std::map<std::string, std::string> settings;
    std::string trim(const std::string& str);
public:
    void load(const std::string& filename);
    std::string get(const std::string& key);
};

#endif