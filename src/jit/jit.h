#ifndef JIT_H
#define JIT_H
#include <asmjit/x86.h>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>


namespace elder {

class VMStack;
class VMHeap;
typedef int32_t (*NativeFunction)(VMStack*, VMHeap*);

struct CompiledNativeFunction {
    int32_t address;
    size_t length;
    NativeFunction nativeCode;
    size_t executionCount;
    CompiledNativeFunction(int32_t addr, size_t len, NativeFunction code)
        : address(addr), length(len), nativeCode(code), executionCount(0) {
    }
};

class JITCompiler {
  private:

    asmjit::JitRuntime runtime;
    std::map<int32_t, std::unique_ptr<CompiledNativeFunction>>
        compiledFunctions;
    bool enabled;
    size_t totalCompilations;
    size_t totalExecutions;
    size_t compilationFailures;
    bool compileSimpleFunction(asmjit::x86::Compiler& cc,
                               const std::vector<uint8_t>& bytecode,
                               size_t startPos, size_t endPos,
                               const asmjit::x86::Gp& stackPtr,
                               const asmjit::x86::Gp& heapPtr,
                               JITCompiler* jitPtr, uint8_t argCount);
    void emitStackOperation(asmjit::x86::Compiler& cc, uint8_t opcode,
                            const asmjit::x86::Gp& stackPtr,
                            const asmjit::x86::Gp& tempReg);

  public:

    JITCompiler();
    ~JITCompiler() = default;
    void setEnabled(bool enable) {
        enabled = enable;
    }

    bool isEnabled() const {
        return enabled;
    }
    bool isCompiled(int32_t address) const;
    CompiledNativeFunction* getCompiledFunction(int32_t address);
    bool compileFunction(int32_t address, const std::vector<uint8_t>& bytecode,
                         size_t startPos, size_t endPos, uint8_t argCount);
    void registerFunctionMetadata(int32_t address, uint8_t argCount,
                                  uint8_t localCount);
    void registerBytecode(const std::vector<uint8_t>* bytecode);
    void removeFunction(int32_t address);
    void clear();
    size_t getCompiledCount() const {
        return compiledFunctions.size();
    }
    size_t getTotalCompilations() const {
        return totalCompilations;
    }
    size_t getTotalExecutions() const {
        return totalExecutions;
    }
    size_t getCompilationFailures() const {
        return compilationFailures;
    }
    void printStats() const;
};
} // namespace elder

#endif
