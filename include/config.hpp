#include <cstdint>
#include <string>
#pragma once


/**
 * This is the main configuration function
 * 
 * each switch in the config function is public so that 
 * whoever needs info from the config file can read it.
 * 
 */

struct Config{


    //Function to take in command line args, return the actual 
    static Config parseConfig(uint32_t argc, char* argv[]);
    void parseConfigFile(std::string filename);
    void applySetting(std::string arg, std::string value);


    //f = configuration file
    //i = input ELf File
    //o = output file
    std::string f = ""; 
    std::string i = "";
    std::string o = "-";

    //m = State of the RV32M extension.
    //a = State of the RV32A extension. 
    bool m = true;
    bool a = true;

    //mem = memory (RAM) size
    //harts = number of harts
    //hz = Cycle frequency in Hertz
    //cL = Cache levels available. 
    uint64_t mem = 1048576;
    uint32_t harts = 4;
    uint64_t hz = 100;
    uint32_t cL = 3;

    //Cache type for L1, L2, and L3 (if avaialbe)
    //m = direct-mapped, 
    //sa,<ways exponent> = set-associative
    //fa = fully-associative.
    std::string c1 = "dm"; 
    std::string c2 = "sa,3";
    std::string c3 = "fa";

    //Cache size for L1, L2, L3
    uint32_t cS1 = 1024;
    uint32_t cS2 = 2048;
    uint32_t cS3 = 4096;
    
    //L1 , L2, L3 cache block size as a power of two
    uint32_t cB1 = 4;
    uint32_t cB2 = 5;
    uint32_t cB3 = 6;

    //L1, L2, L3, cache write policy (wb = write-back or wt = write-through)
    std::string cW1 = "wt";
    std::string cW2 = "wt";
    std::string cW3 = "wb";

    //L1, L2, L3 eviction policy (fifo = FIFO, lru = LRU, lfu = LFU)
    std::string cE1 = "fifo";
    std::string cE2 = "lru";
    std::string cE3 = "lfu";

    //Specifies the cache coherency protocol. Can be none, snoop, or dir for 
    //no coherency, snooping coherency, and directory-based coherency, 
    //respectively. The MESI protocol will be used.
    std::string cC = "snoop";

    //Number of rows in the branch predictor table. 
    //0 disables branch prediction.
    uint32_t bp = 64;

    //Default prediction if branch address is not in the table. 
    //Can be 0 (strongly not taken), 1, 2, or 3 (strongly taken)
    uint32_t bpD = 0;

    //MMU state (on = can be turned on via satp register,
    //off = satp register hardwired to 0)
    bool mmu = true;

    //Number of TLB slots. 0 disables the TLB.
    uint32_t tlb = 8;

    //The eviction policy of the TLB (fifo = first-in,
    //first-out, lfu = least-frequently used, or lru = least-recently used)
    std::string tlbE = "lru";
};

//Function that is meant to convert strings with "G", "K", "M"
//suffixes and turn them into numbers
uint64_t suffix(std::string value, std::string arg, bool hex);

//Helper function that converts strings to numbers, while also checking thier validity
uint64_t argsetter(std::string value, std::string arg);
