#pragma once
#include "fetch.hpp"

uint8_t getRs1(const Instruction& I);
uint8_t getRs2(const Instruction& I);

bool usesRs1(const Instruction& I);
bool usesRs2(const Instruction& I);

bool writesRegister(const Instruction& I);
bool isSysInst(const Instruction& I);

bool resultReadyAfterExecute(const Instruction& I);

bool hasLoadUseHazard(const Instruction& executing, const Instruction& decoding);