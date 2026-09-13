#include "config.hpp"
#include "debug.hpp"
#include <string>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>


Config Config::parseConfig(int argc, char* argv[]){
    Config config;
    for (int i = 0; i < argc; ++i) {
        if(std::string(argv[i]) == "-f"){
            std::string fileName(argv[i + 1]);
            config.parseConfigFile(fileName);
            break;
        }
    }

    std::string a;
    std::string v;
    for(int i = 1; i < argc; i++){
        if(std::string(argv[i]) == "-i"){
            config.i = argv[i + 1];
            if (i + 1 >= argc) {
                throw std::invalid_argument(std::string(argv[i]) + " has no value");
            }
            i++;
            continue;
        }else if(std::string(argv[i]) == "-o"){
            config.o = argv[i + 1];
            if (i + 1 >= argc) {
                throw std::invalid_argument(std::string(argv[i]) + " has no value");
            }
            i++;
            continue;
        }else if(std::string(argv[i]) == "-f"){
            if (i + 1 >= argc) {
                throw std::invalid_argument(std::string(argv[i]) + " has no value");
            }
            config.f = argv[i + 1];
            i++;
            continue;
        }else{
            if (i + 1 >= argc) {
                throw std::invalid_argument(std::string(argv[i]) + " has no value");
            }
            a = argv[i];
            v = argv[i + 1];
            if(a[0] == '-'){
                a.erase(0,1);
            }else{
                throw std::invalid_argument(a + " is not a valid argument");
            }
            config.applySetting(a, v);
            i++;
        }
    }
    return config;
}

void Config::parseConfigFile(std::string filename){

    std::ifstream confFile(filename);
    if (!confFile.is_open()) {
        throw std::runtime_error("Could not open config file");
    }
    
    std::string line;
    while (std::getline(confFile, line)) {
        size_t commentPos = line.find('#');

        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }
    
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) {
            continue;
        }


        std::istringstream iss(line);
        std::string arg;
        std::string value;
        iss >> arg >> value;

        applySetting(arg, value);
    }
}


//this function is meant to 
uint64_t suffix(std::string value, std::string arg){
    if(value.empty()){
        throw std::invalid_argument("empty argument for " + arg);
    }

    uint32_t multipliter = 1;
    std::string v = value;
    v.pop_back();
    if(value.back() == 'G'){
        multipliter = 1073741824;
    }else if(value.back() == 'M'){
        multipliter = 1048576;
    }else if(value.back() == 'K'){
        multipliter = 1024;
    }else if(isalpha(value.back())){
        throw std::invalid_argument("argument for \"" + arg + "\" is invalid: " + value);
    }

    uint64_t number = argsetter(v, arg);

    return (number *= multipliter);
}


uint64_t argsetter(std::string value, std::string arg){
    size_t pos;
    uint64_t number = std::stoull(value, &pos);
    if (pos != value.size()) {
        throw std::invalid_argument("incorrect argument for " + arg + ": " + value);
    }
    return number;
}

void Config::applySetting(std::string arg, std::string value){
    uint64_t temp;
    if(arg == "m"){
            if(value == "on"){
                m = true;
            }else if(value == "off"){
                m = false;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if(arg == "a"){
            if(value == "on"){
                a = true;
            }else if(value == "off"){
                a = false;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if(arg == "mem"){
            temp = suffix(value, arg); 
            mem = temp;

        }else if(arg == "harts"){
            temp = argsetter(value, arg);
            std::cout << temp << std::endl;
            if(temp >= 1 && temp <= 16){
                harts = temp;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if(arg == "hz"){
            temp = suffix(value, arg); 
            hz = temp;

        }else if(arg == "cL"){
            temp = argsetter(value, arg);
            if(temp <= 3){
                cL = temp;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if(arg == "c1"){
            if(value == "dm" || value == "fa"){
                c1 = value;
            }else{
                size_t comma = value.find(',');

                std::string type = value.substr(0, comma);
                std::string ways = value.substr(comma + 1);
                
                argsetter(ways, arg);

                if(type == "sa"){c1 = value;}
            }

        }else if(arg == "c2"){
            if(value == "dm" || value == "fa"){
                c2 = value;
            }else{
                size_t comma = value.find(',');

                std::string type = value.substr(0, comma);
                std::string ways = value.substr(comma + 1);
                
                argsetter(ways, arg);

                if(type == "sa"){c2 = value;}
            }
        }else if(arg == "c3"){
            if(value == "dm" || value == "fa"){
                c3 = value;
            }else{
                size_t comma = value.find(',');

                std::string type = value.substr(0, comma);
                std::string ways = value.substr(comma + 1);
                
                argsetter(ways, arg);

                if(type == "sa"){c3 = value;}
            }
        }else if (arg == "cS1"){
            temp = suffix(value, arg); 
            cS1 = temp;
        }else if (arg == "cS2"){
            temp = suffix(value, arg); 
            cS2 = temp;
        }else if (arg == "cS3"){
            temp = suffix(value, arg); 
            cS3 = temp;

        }else if(arg == "cB1"){
            temp = argsetter(value, arg);
            cB1 = temp;
        }else if(arg == "cB2"){
            temp = argsetter(value, arg);
            cB2 = temp;
        }else if(arg == "cB3"){
            temp = argsetter(value, arg);
            cB3 = temp;

        }else if(arg == "cW1"){
            if(value == "wb" || value == "wt"){
                cW1 = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else if(arg == "cW2"){
            if(value == "wb" || value == "wt"){
                cW2 = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else if(arg == "cW3"){
            if(value == "wb" || value == "wt"){
                cW3 = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if(arg == "cE1"){
            if(value == "fifo" || value == "lru" || value == "lfu"){
                cE1 = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else if(arg == "cE2"){
            if(value == "fifo" || value == "lru" || value == "lfu"){
                cE2 = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else if(arg == "cE3"){
            if(value == "fifo" || value == "lru" || value == "lfu"){
                cE3 = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if(arg == "cC"){
            if(value == "none" || value == "snoop" || value == "dir"){
                cC = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else if(arg == "bp"){
            temp = argsetter(value, arg);
            bp = temp;
        }else if(arg == "bpD"){
            temp = argsetter(value, arg);
            if(temp <= 3){
                bpD = temp;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else if(arg == "mmu"){
            if(value == "on"){
                mmu = true;
            }else if(value == "off"){
                mmu = false;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }

        }else if (arg == "tlb"){
            temp = argsetter(value, arg);
            tlb = temp;

        }else if(arg == "tlbE"){
            if(value == "fifo" || value == "lru" || value == "lfU"){
            tlbE = value;
            }else{
                throw std::invalid_argument("\"" + value + "\" is not a valid value for " + arg);
            }
        }else{
            throw std::invalid_argument("\"" + arg + " " + value + "\" is not a valid argument. ");  
        }
}



void printConfig(const Config& config){
    std::cout << std::boolalpha;
    std::cout << "===== CONFIG =====\n";

    std::cout << "f:     " << config.f << '\n';
    std::cout << "i:     " << config.i << '\n';
    std::cout << "o:     " << config.o << '\n';

    std::cout << "m:     " << config.m << '\n';
    std::cout << "a:     " << config.a << '\n';

    std::cout << "mem:   " << config.mem << '\n';
    std::cout << "harts: " << config.harts << '\n';
    std::cout << "hz:    " << config.hz << '\n';

    std::cout << "cL:    " << config.cL << '\n';

    std::cout << "c1:    " << config.c1 << '\n';
    std::cout << "c2:    " << config.c2 << '\n';
    std::cout << "c3:    " << config.c3 << '\n';

    std::cout << "cS1:   " << config.cS1 << '\n';
    std::cout << "cS2:   " << config.cS2 << '\n';
    std::cout << "cS3:   " << config.cS3 << '\n';

    std::cout << "cB1:   " << config.cB1 << '\n';
    std::cout << "cB2:   " << config.cB2 << '\n';
    std::cout << "cB3:   " << config.cB3 << '\n';

    std::cout << "cW1:   " << config.cW1 << '\n';
    std::cout << "cW2:   " << config.cW2 << '\n';
    std::cout << "cW3:   " << config.cW3 << '\n';

    std::cout << "cE1:   " << config.cE1 << '\n';
    std::cout << "cE2:   " << config.cE2 << '\n';
    std::cout << "cE3:   " << config.cE3 << '\n';

    std::cout << "cC:    " << config.cC << '\n';

    std::cout << "bp:    " << config.bp << '\n';
    std::cout << "bpD:   " << config.bpD << '\n';

    std::cout << "mmu:   " << config.mmu << '\n';

    std::cout << "tlb:   " << config.tlb << '\n';
    std::cout << "tlbE:  " << config.tlbE << '\n';

    std::cout << "==================\n";
}