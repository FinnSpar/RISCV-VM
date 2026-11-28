#include "hart_pipeline.hpp"

HartPipeline::HartPipeline(uint32_t hartID, const Config& conf, MemorySystem& ms, std::ostream& stream, std::mutex& mtx, std::queue<uint8_t>& q, machineController& controller)
                            :hart(hartID, conf.mmu), mEnabled(conf.m), aEnabled(conf.a), memSys(ms), fetch(conf.bp, conf.bpD), memory(ms, hart), writeback(hart, stream, mtx, q, controller){
}


void HartPipeline::rising_edge(){
    fetch.rising_edge(hart, memSys);
    decode.rising_edge(hart, fetch.getCurrent(), mEnabled, aEnabled, fetch.getCurrentPrediction(), memory.getCurrentMemory());
    redirect = execute.rising_edge(decode.getCurrentDecode(), memory.getCurrentMemory(), decode.getCurrentPrediction());
    memory.rising_edge(execute.getCurrentExecute());
    writeback.rising_edge(memory.getCurrentMemory());
}

void HartPipeline::falling_edge(){
    fetch.falling_edge(hart);
    decode.falling_edge();
    execute.falling_edge();
    memory.falling_edge();
    writeback.falling_edge();
}
        