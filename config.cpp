#include "config.hpp"
#include <string>
#include <iostream>
#include <fstream>
#include <string>

Config Config::parseConfig(int argc, char* argv[]){
    Config config;
    for (int i = 0; i < argc; ++i) {
        if(std::string(argv[i]) == "-f"){
            std::string fileName(argv[i + 1]);
            config.fileReadConfig(fileName);
        }
    }

    return config;
}

Config Config::fileReadConfig(std::string filename){
    std::ifstream confFile(filename);
    if (!confFile.is_open()) {
        throw std::runtime_error("Could not open config file");
    }

    Config config;

    std::string line;
    while (std::getline(confFile, line)) {
        // Process the line (for now, we just print it)
        std::cout << line << std::endl;
    }

    return config;
}