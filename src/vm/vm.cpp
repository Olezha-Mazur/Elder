#include "vm.h"

#include <iomanip>
#include <iostream>

namespace elder {

ElderVM::ElderVM() : ip(0), running(false), exitCode(0) {
    stack = std::make_unique<VMStack>();
    heap = std::make_unique<VMHeap>();
    profiler = std::make_unique<JITProfiler>(10);
    jit = std::make_unique<JITCompiler>();
}

ElderVM::~ElderVM() = default;

bool ElderVM::loadBytecode(const std::string& filename) {
    auto result = BytecodeLoader::loadFromFile(filename);
    if (!result.success) {
        std::cerr << "Failed to load bytecode: " << result.error << std::endl;
        return false;
    }

    return loadBytecodeFromVector(result.bytecode, result.functions);
}

bool ElderVM::loadBytecodeFromVector(const std::vector<uint8_t>& code,
                                     const std::vector<FunctionInfo>& funcs) {
    if (code.empty()) {
        std::cerr << "Empty bytecode" << std::endl;
        return false;
    }

    bytecode = code;
    functions = funcs;
    if (jit) {
        jit->registerBytecode(&bytecode);
        for (const auto& func : functions) {
            jit->registerFunctionMetadata(
                func.entryAddr, static_cast<uint8_t>(func.arity),
                static_cast<uint8_t>(func.localCount));
        }
    }

    reset();
    return true;
}

int ElderVM::execute() {
    if (bytecode.empty()) {
        std::cerr << "No bytecode loaded" << std::endl;
        return -1;
    }

    running = true;
    exitCode = 0;
    ip = 0;

    uint8_t mainLocalCount = 10;
    for (const auto& func : functions) {
        if (func.name == "main") {
            ip = func.entryAddr;
            mainLocalCount = func.localCount;
            break;
        }
    }

    stack->pushFrame(bytecode.size(), mainLocalCount);

    try {
        while (running && ip < bytecode.size()) {
            uint8_t opcode = bytecode[ip++];
            switch (opcode) {
            case OP_ICONST:
                executeIconst();
                break;
            case OP_LOAD:
                executeLoad();
                break;
            case OP_STORE:
                executeStore();
                break;
            case OP_POP:
                executePop();
                break;
            case OP_DUP:
                executeDup();
                break;
            case OP_ADD:
                executeAdd();
                break;
            case OP_SUB:
                executeSub();
                break;
            case OP_MUL:
                executeMul();
                break;
            case OP_DIV:
                executeDiv();
                break;
            case OP_MOD:
                executeMod();
                break;
            case OP_NEG:
                executeNeg();
                break;
            case OP_CMPEQ:
                executeCmpEq();
                break;
            case OP_CMPNE:
                executeCmpNe();
                break;
            case OP_CMPLT:
                executeCmpLt();
                break;
            case OP_CMPGT:
                executeCmpGt();
                break;
            case OP_CMPLE:
                executeCmpLe();
                break;
            case OP_CMPGE:
                executeCmpGe();
                break;
            case OP_JMP:
                executeJmp();
                break;
            case OP_JZ:
                executeJz();
                break;
            case OP_JNZ:
                executeJnz();
                break;
            case OP_NEWARR:
                executeNewarr();
                break;
            case OP_ALOAD:
                executeAload();
                break;
            case OP_ASTORE:
                executeAstore();
                break;
            case OP_ALEN:
                executeAlen();
                break;
            case OP_CALL:
                executeCall();
                break;
            case OP_RET:
                executeRet();
                break;
            case OP_PRINT:
                executePrint();
                break;
            case OP_HALT:
                executeHalt();
                break;
            default:
                throw VMException("Unknown opcode: 0x" + std::to_string(opcode),
                                  ip - 1);
            }
        }

    } catch (const VMException& e) {
        std::cerr << "VM Exception at IP " << e.getIP() << ": " << e.what()
                  << std::endl;
        dumpState();
        return -1;
    } catch (const std::exception& e) {
        std::cerr << "Runtime error at IP " << ip << ": " << e.what()
                  << std::endl;
        dumpState();
        return -1;
    }

    return exitCode;
}

void ElderVM::reset() {
    ip = 0;
    running = false;
    exitCode = 0;
    stack->clear();
    heap->clear();
}

uint8_t ElderVM::readUint8() {
    if (ip >= bytecode.size()) {
        throw VMException("Unexpected end of bytecode", ip);
    }

    return bytecode[ip++];
}

int16_t ElderVM::readInt16() {
    if (ip + 1 >= bytecode.size()) {
        throw VMException("Unexpected end of bytecode", ip);
    }

    int16_t value = bytecode[ip] | (bytecode[ip + 1] << 8);
    ip += 2;
    return value;
}

int32_t ElderVM::readInt32() {
    if (ip + 3 >= bytecode.size()) {
        throw VMException("Unexpected end of bytecode", ip);
    }

    int32_t value = bytecode[ip] | (bytecode[ip + 1] << 8) |
                    (bytecode[ip + 2] << 16) | (bytecode[ip + 3] << 24);
    ip += 4;
    return value;
}

void ElderVM::executeIconst() {
    int32_t value = readInt32();
    stack->push(value);
}

void ElderVM::executeLoad() {
    uint8_t index = readUint8();
    int32_t value = stack->getLocal(index);
    stack->push(value);
}

void ElderVM::executeStore() {
    uint8_t index = readUint8();
    int32_t value = stack->pop();
    stack->setLocal(index, value);
}

void ElderVM::executePop() {
    stack->pop();
}

void ElderVM::executeDup() {
    stack->dup();
}

void ElderVM::executeAdd() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a + b);
}

void ElderVM::executeSub() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a - b);
}

void ElderVM::executeMul() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a * b);
}

void ElderVM::executeDiv() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    if (b == 0) {
        throw VMException("Division by zero", ip);
    }

    stack->push(a / b);
}

void ElderVM::executeMod() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    if (b == 0) {
        throw VMException("Modulo by zero", ip);
    }

    stack->push(a % b);
}

void ElderVM::executeNeg() {
    int32_t value = stack->pop();
    stack->push(-value);
}

void ElderVM::executeCmpEq() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a == b ? 1 : 0);
}

void ElderVM::executeCmpNe() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a != b ? 1 : 0);
}

void ElderVM::executeCmpLt() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a < b ? 1 : 0);
}

void ElderVM::executeCmpGt() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a > b ? 1 : 0);
}

void ElderVM::executeCmpLe() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a <= b ? 1 : 0);
}

void ElderVM::executeCmpGe() {
    int32_t b = stack->pop();
    int32_t a = stack->pop();
    stack->push(a >= b ? 1 : 0);
}

void ElderVM::executeJmp() {
    int16_t offset = readInt16();
    ip = static_cast<size_t>(static_cast<int32_t>(ip) + offset);
}

void ElderVM::executeJz() {
    int16_t offset = readInt16();
    int32_t condition = stack->pop();
    if (condition == 0) {
        ip = static_cast<size_t>(static_cast<int32_t>(ip) + offset);
    }
}

void ElderVM::executeJnz() {
    int16_t offset = readInt16();
    int32_t condition = stack->pop();
    if (condition != 0) {
        ip = static_cast<size_t>(static_cast<int32_t>(ip) + offset);
    }
}

void ElderVM::executeNewarr() {
    int32_t size = stack->pop();
    if (size < 0) {
        throw VMException("Negative array size: " + std::to_string(size), ip);
    }

    if (heap->needsGC()) {
        runGarbageCollection();
    }

    int32_t ref = heap->allocateArray(static_cast<size_t>(size));
    stack->push(ref);
}

void ElderVM::executeAload() {
    int32_t index = stack->pop();
    int32_t ref = stack->pop();
    if (index < 0) {
        throw VMException("Negative array index: " + std::to_string(index), ip);
    }

    int32_t value = heap->getArrayElement(ref, static_cast<size_t>(index));
    stack->push(value);
}

void ElderVM::executeAstore() {
    int32_t value = stack->pop();
    int32_t index = stack->pop();
    int32_t ref = stack->pop();
    if (index < 0) {
        throw VMException("Negative array index: " + std::to_string(index), ip);
    }

    heap->setArrayElement(ref, static_cast<size_t>(index), value);
}

void ElderVM::executeAlen() {
    int32_t ref = stack->pop();
    size_t length = heap->getArrayLength(ref);
    stack->push(static_cast<int32_t>(length));
}

void ElderVM::executeCall() {
    int32_t address = readInt32();
    if (address < 0 || address >= static_cast<int32_t>(bytecode.size())) {
        throw VMException(
            "Invalid function address: " + std::to_string(address), ip);
    }

    profiler->recordCall(address);
    uint8_t argCount = 0;
    for (const auto& func : functions) {
        if (func.entryAddr == address) {
            argCount = static_cast<uint8_t>(func.arity);
            break;
        }
    }

    if (profiler->isHot(address) && !jit->isCompiled(address)) {
        size_t startAddr = address;
        size_t endAddr = bytecode.size();
        for (const auto& func : functions) {
            if (func.entryAddr == address) {
                for (const auto& nextFunc : functions) {
                    if (nextFunc.entryAddr > address &&
                        nextFunc.entryAddr < static_cast<int32_t>(endAddr)) {
                        endAddr = nextFunc.entryAddr;
                    }
                }

                break;
            }
        }

        jit->compileFunction(address, bytecode, startAddr, endAddr, argCount);
    }

    if (jit->isCompiled(address)) {
        CompiledNativeFunction* compiledFunc =
            jit->getCompiledFunction(address);
        if (compiledFunc) {
            uint8_t localCount = 10;
            for (const auto& func : functions) {
                if (func.entryAddr == address) {
                    localCount = static_cast<uint8_t>(func.localCount);
                    break;
                }
            }

            std::vector<int32_t> args(argCount);
            for (int i = argCount - 1; i >= 0; --i) {
                if (stack->getOperandCount() == 0) {
                    throw VMException(
                        "Not enough arguments for JIT function call", ip);
                }

                args[i] = stack->pop();
            }

            stack->pushFrame(ip, localCount);
            for (uint8_t i = 0; i < argCount; ++i) {
                stack->setLocal(i, args[i]);
            }

            int32_t result = compiledFunc->nativeCode(stack.get(), heap.get());
            stack->popFrame();
            stack->push(result);
            return;
        }
    }

    uint8_t localCount = 10;
    for (const auto& func : functions) {
        if (func.entryAddr == address) {
            argCount = static_cast<uint8_t>(func.arity);
            localCount = static_cast<uint8_t>(func.localCount);
            break;
        }
    }

    std::vector<int32_t> args(argCount);
    for (int i = argCount - 1; i >= 0; --i) {
        if (stack->getOperandCount() == 0) {
            throw VMException("Not enough arguments for function call", ip);
        }

        args[i] = stack->pop();
    }

    stack->pushFrame(ip, localCount);
    for (uint8_t i = 0; i < argCount; ++i) {
        stack->setLocal(i, args[i]);
    }

    ip = static_cast<size_t>(address);
}

void ElderVM::executeRet() {
    uint8_t argCount = readUint8();
    int32_t returnValue = 0;
    if (stack->getOperandCount() > 0) {
        returnValue = stack->pop();
    }
    if (stack->hasFrames()) {
        ip = stack->getCurrentReturnAddress();
        stack->popFrame();
        stack->push(returnValue);
    } else {
        exitCode = returnValue;
        running = false;
    }
}

void ElderVM::executePrint() {
    int32_t value = stack->pop();
    std::cout << value << std::endl;
}

void ElderVM::executeHalt() {
    running = false;
}

void ElderVM::runGarbageCollection() {
    auto beforeStats = heap->getGCStats();
    size_t liveBefore = heap->getLiveObjectCount();
    std::cout << "[GC] Starting collection..." << std::endl;
    std::cout << "  Live objects before: " << liveBefore << std::endl;
    std::cout << "  Total allocated before: " << beforeStats.totalAllocated
              << " bytes" << std::endl;
    markReachableObjects();
    size_t freed = heap->sweep();
    auto afterStats = heap->getGCStats();
    size_t liveAfter = heap->getLiveObjectCount();
    std::cout << "  Freed objects: " << freed << std::endl;
    std::cout << "  Live objects after: " << liveAfter << std::endl;
    std::cout << "  Total allocated after: " << afterStats.totalAllocated
              << " bytes" << std::endl;
    std::cout << "  Collections total: " << afterStats.collections << std::endl;
    std::cout << "[GC] Collection finished." << std::endl << std::endl;
}

void ElderVM::markReachableObjects() {
    heap->clearMarks();
    for (size_t frameIdx = 0; frameIdx < stack->getCallDepth(); ++frameIdx) {
        const auto& frame = stack->getFrame(frameIdx);
        for (uint8_t localIdx = 0; localIdx < frame.localCount; ++localIdx) {
            try {
                int32_t value = stack->getLocalFromFrame(frameIdx, localIdx);
                if (heap->isValidReference(value)) {
                    heap->markArray(value);
                }

            } catch (...) {
            }
        }
    }

    for (size_t i = 0; i < stack->getOperandCount(); ++i) {
        int32_t value = stack->getOperand(i);
        if (heap->isValidReference(value)) {
            heap->markArray(value);
        }
    }
}

void ElderVM::dumpState() const {
    std::cout << "=== VM State Dump ===" << std::endl;
    std::cout << "IP: " << ip << std::endl;
    std::cout << "Running: " << (running ? "true" : "false") << std::endl;
    std::cout << "Exit Code: " << exitCode << std::endl;
    if (ip > 0 && ip <= bytecode.size()) {
        std::cout << "Current Instruction: 0x" << std::hex
                  << static_cast<int>(bytecode[ip - 1]) << std::dec << " ("
                  << getOpcodeName(bytecode[ip - 1]) << ")" << std::endl;
    }

    std::cout << std::endl;
    stack->dump();
    std::cout << std::endl;
    heap->dump();
    std::cout << "=====================" << std::endl;
}

void ElderVM::setDebugMode(bool enabled) {
    (void)enabled;
}

void ElderVM::enableJIT(bool enable) {
    if (jit) {
        jit->setEnabled(enable);
    }

    if (profiler) {
        profiler->setEnabled(enable);
    }
}

void ElderVM::setJITThreshold(size_t threshold) {
    if (profiler) {
        profiler->setHotThreshold(threshold);
    }
}

void ElderVM::printJITStats() const {
    if (profiler) {
        profiler->printStats();
    }

    if (jit) {
        jit->printStats();
    }
}

} // namespace elder
