#include <cstdint>
#include <string>
struct configuration{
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
    //hs = Cycle frequency in Hertz
    //cL = Cache levels available. 
    uint64_t mem = 1048576;
    uint8_t harts = 4;
    uint32_t hz = 100;
    uint8_t cL = 3;

    //Cache type for L1, L2, and L3 (if avaialbe)
    //m = direct-mapped, 
    //sa,<ways exponent> = set-associative
    //fa = fully-associative.
    std::string c1 = "dm"; 
    std::string c2 = "sa,3";
    std::string c3 = "fa";

    //Cache size for L1, L2, L3
    uint64_t cS1 = 1024;
    uint64_t cS2 = 2048;
    uint64_t cS3 = 4096;
    
    //L1 , L2, L3 cache block size as a power of two
    uint8_t cB1 = 4;
    uint8_t cB2 = 5;
    uint8_t cB3 = 6;

    //L1, L2, L3, cache write policy (wb = write-back or wt = write-through)
    std::string cW1 = "wt";
    std::string cW2 = "wt";
    std::string cW3 = "wb";

    std::string cE1 = "fifo";
    std::string cE1 = "fifo";
    std::string cE1 = "fifo";

};