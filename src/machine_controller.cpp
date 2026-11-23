#include "machine_controller.hpp"
#include "hart.hpp"

machineController::machineController(uint32_t hartCount, bool MMUstate){
    harts.reserve(hartCount);

    // Fills up the Harts vector with in place creation of new harts, one for each declared in the count.
    for (uint32_t id = 0; id < hartCount; ++id) {
        harts.emplace_back(id, MMUstate);
    }
    

}

void machineController::requestExit(uint32_t code) {
    if (!exitCode.has_value()) {
        exitCode = code;
    }
}

std::optional<uint32_t> machineController::getExitCode() const {
    return exitCode;
}

uint32_t machineController::startHart(uint32_t targetID, uint32_t entryPC, uint32_t argument){
    if(targetID >= harts.size()){
        return 1;
    }

    // Checks to see if the hart is running, if it is, return an error
    Hart& target = harts[targetID];
    if (!target.isParked()) {
        return 1;
    }

    target.setPC(entryPC);
    target.writeRegister(10, argument);
    target.setParkStatus(false, ParkReason::None);
    return 0;
}

int32_t machineController::stopHart(uint32_t targetID) {
    if (targetID >= harts.size()) {
        return 1;
    }

    Hart& target = harts[targetID];
    if (target.isParked()) {
        return 1;
    }

    target.setParkStatus(true, ParkReason::StopHart);
    return 0;
}

Hart& machineController::getHart(uint32_t id) {
    return harts.at(id);
}

std::optional<uint32_t> machineController::finishTick() {
    
    //For each writeback stage in writebacks, call the currrent one wb and call its falling edge.
    for (writeBackStage& wb : writebacks) {
        wb.falling_edge();
    }

    //Already has a value
    if (exitCode.has_value()) {
        return exitCode;
    }

    //At least one hart can run another tick.
    for (const Hart& hart : harts) {
        if (!hart.isParked()) {
            return std::nullopt; 
        }
    }

    //All harts are parked in this case so end the VM with code 0
    return 0u;  
}