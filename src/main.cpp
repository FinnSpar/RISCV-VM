#include "machine_controller.hpp"
#include <iostream>

int main() {
    machineController machine(2, false);
    Hart& hart0 = machine.getHart(0);
    Hart& hart1 = machine.getHart(1);

    hart0.setParkStatus(false, ParkReason::None);
    hart1.setParkStatus(true, ParkReason::StopHart);

    // Give HART 1 known starting values so we can see both updates.
    hart1.setPC(0);
    hart1.writeRegister(10, 0);

    // Test 1: Start parked HART 1 at 0x1000 with argument 42.
    int32_t status = machine.startHart(1, 0x1000, 42);

    if (status != 0) {
        std::cerr << "FAIL: Starting parked HART 1 returned " << status << '\n';
        return 1;
    }
    if (hart1.isParked()) {
        std::cerr << "FAIL: HART 1 is still parked after startHart.\n";
        return 1;
    }
    if (hart1.getPC() != 0x1000) {
        std::cerr << "FAIL: HART 1's PC should be 0x1000.\n";
        return 1;
    }
    if (hart1.readRegister(10) != 42) {
        std::cerr << "FAIL: HART 1's x10 should contain 42.\n";
        return 1;
    }

    // Test 2: A second start should fail and preserve HART 1's state.
    status = machine.startHart(1, 0x2000, 99);

    if (status == 0) {
        std::cerr << "FAIL: Starting an already-running HART returned success.\n";
        return 1;
    }
    if (hart1.isParked() || hart1.getPC() != 0x1000 ||
        hart1.readRegister(10) != 42) {
        std::cerr << "FAIL: The rejected start changed HART 1's state.\n";
        return 1;
    }

    // Test 3: A machine with two HARTs has IDs 0 and 1.
    status = machine.startHart(2, 0x3000, 77);

    if (status == 0) {
        std::cerr << "FAIL: Target ID 2 should be out of range.\n";
        return 1;
    }

    std::cout << "PASS: All three startHart tests passed.\n";
    return 0;
}