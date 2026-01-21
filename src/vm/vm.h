#ifndef VM_H
#define VM_H

#include "../codegen/opcodes.h"
#include "../jit/jit.h"
#include "../jit/profiler.h"
#include "bytecode_loader.h"
#include "heap.h"
#include "stack.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace elder {

class VMException : public std::exception {
  private:

    std::string message;
    size_t instructionPointer;

  public:

    VMException(const std::string& msg, size_t ip = 0)
        : message(msg), instructionPointer(ip) {
    }

    const char* what() const noexcept override {
        return message.c_str();
    }

    size_t getIP() const {
        return instructionPointer;
    }
};

class ElderVM {
  private:

    std::vector<uint8_t> bytecode;
    size_t ip;
    std::unique_ptr<VMStack> stack;
    std::unique_ptr<VMHeap> heap;
    std::unique_ptr<JITProfiler> profiler;
    std::unique_ptr<JITCompiler> jit;
    std::vector<FunctionInfo> functions;
    bool running;
    int exitCode;

    uint8_t readUint8();
    int16_t readInt16();
    int32_t readInt32();

    void executeIconst();
    void executeLoad();
    void executeStore();
    void executePop();
    void executeDup();

    void executeAdd();
    void executeSub();
    void executeMul();
    void executeDiv();
    void executeMod();
    void executeNeg();

    void executeCmpEq();
    void executeCmpNe();
    void executeCmpLt();
    void executeCmpGt();
    void executeCmpLe();
    void executeCmpGe();

    void executeJmp();
    void executeJz();
    void executeJnz();

    void executeNewarr();
    void executeAload();
    void executeAstore();
    void executeAlen();

    void executeCall();
    void executeRet();
    void executePrint();
    void executeHalt();

    void runGarbageCollection();
    void markReachableObjects();

  public:

    ElderVM();
    ~ElderVM();

    bool loadBytecode(const std::string& filename);
    bool loadBytecodeFromVector(const std::vector<uint8_t>& code,
                                const std::vector<FunctionInfo>& funcs);

    int execute();
    void reset();
    void dumpState() const;

    void setDebugMode(bool enabled);
    void enableJIT(bool enable);
    void setJITThreshold(size_t threshold);
    void printJITStats() const;

    const VMStack& getStack() const {
        return *stack;
    }

    const VMHeap& getHeap() const {
        return *heap;
    }

    VMStack& getStack() {
        return *stack;
    }

    VMHeap& getHeap() {
        return *heap;
    }

    size_t getIP() const {
        return ip;
    }

    bool isRunning() const {
        return running;
    }

    JITProfiler* getProfiler() {
        return profiler.get();
    }

    JITCompiler* getJIT() {
        return jit.get();
    }
};

} // namespace elder

#endif