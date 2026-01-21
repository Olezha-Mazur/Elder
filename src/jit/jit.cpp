#include "jit.h"
#include "../codegen/opcodes.h"
#include "../vm/bytecode_loader.h"
#include "../vm/heap.h"
#include "../vm/stack.h"
#include <iomanip>
#include <iostream>
#include <map>


namespace elder {


class JITCompiler;
}

static std::map<int32_t, uint8_t> g_functionArity;
static std::map<int32_t, uint8_t> g_functionLocalCount;
static const std::vector<uint8_t>* g_bytecode = nullptr;

extern "C" {
int32_t jit_helper_getlocal(elder::VMStack* stack, uint8_t index) {
    return stack->getLocal(index);
}
void jit_helper_setlocal(elder::VMStack* stack, uint8_t index, int32_t value) {
    stack->setLocal(index, value);
}

int32_t jit_helper_call(elder::VMStack* stack, elder::VMHeap* heap,
                        int32_t targetAddress, const uint8_t* bytecode,
                        elder::JITCompiler* jit) {
    if (jit && jit->isCompiled(targetAddress)) {
        elder::CompiledNativeFunction* func =
            jit->getCompiledFunction(targetAddress);
        if (func) {
            return func->nativeCode(stack, heap);
        }
    }

    (void)bytecode;
    (void)heap;
    (void)stack;
    return 0;
}

int32_t jit_helper_newarr(elder::VMHeap* heap, int32_t size) {
    try {
        return heap->allocateArray(static_cast<size_t>(size));
    } catch (...) {
        return -1;
    }
}

int32_t jit_helper_aload(elder::VMHeap* heap, int32_t ref, int32_t index) {
    try {
        return heap->getArrayElement(ref, static_cast<size_t>(index));
    } catch (...) {
        return 0;
    }
}

void jit_helper_astore(elder::VMHeap* heap, int32_t ref, int32_t index,
                       int32_t value) {
    try {
        heap->setArrayElement(ref, static_cast<size_t>(index), value);
    } catch (...) {
    }
}

int32_t jit_helper_alen(elder::VMHeap* heap, int32_t ref) {
    try {
        return static_cast<int32_t>(heap->getArrayLength(ref));
    } catch (...) {
        return 0;
    }
}

void jit_helper_print(int32_t value) {
    std::cout << value << std::endl;
}
}

namespace elder {

JITCompiler::JITCompiler()
    : enabled(true), totalCompilations(0), totalExecutions(0),
      compilationFailures(0) {
}

bool JITCompiler::isCompiled(int32_t address) const {
    return compiledFunctions.find(address) != compiledFunctions.end();
}

CompiledNativeFunction* JITCompiler::getCompiledFunction(int32_t address) {
    auto it = compiledFunctions.find(address);
    if (it == compiledFunctions.end()) {
        return nullptr;
    }
    it->second->executionCount++;
    totalExecutions++;
    return it->second.get();
}

bool JITCompiler::compileFunction(int32_t address,
                                  const std::vector<uint8_t>& bytecode,
                                  size_t startPos, size_t endPos,
                                  uint8_t argCount) {
    if (!enabled) {
        return false;
    }
    if (startPos >= bytecode.size() || endPos > bytecode.size() ||
        startPos >= endPos) {
        compilationFailures++;
        return false;
    }

    if (isCompiled(address)) {
        return true;
    }
    g_functionArity[address] = argCount;
    uint8_t localCount = (argCount > 10) ? argCount + 5 : 15;
    g_functionLocalCount[address] = localCount;
    g_bytecode = &bytecode;
    try {
        asmjit::CodeHolder code;
        code.init(runtime.environment(), runtime.cpu_features());
        asmjit::x86::Compiler cc(&code);
        asmjit::FuncSignature signature(asmjit::CallConvId::kCDecl);
        signature.set_ret_t<int32_t>();
        signature.add_arg_t<void*>();
        signature.add_arg_t<void*>();
        asmjit::FuncNode* funcNode = cc.add_func(signature);
        asmjit::x86::Gp stackPtr = cc.new_gp_ptr("stackPtr");
        asmjit::x86::Gp heapPtr = cc.new_gp_ptr("heapPtr");
        funcNode->set_arg(0, stackPtr);
        funcNode->set_arg(1, heapPtr);
        if (!compileSimpleFunction(cc, bytecode, startPos, endPos, stackPtr,
                                   heapPtr, this, argCount)) {
            compilationFailures++;
            return false;
        }

        cc.end_func();
        cc.finalize();
        NativeFunction nativeFunc;
        asmjit::Error err = runtime.add(&nativeFunc, &code);
        if (err != asmjit::kErrorOk) {
            std::cerr << "AsmJit error: "
                      << asmjit::DebugUtils::error_as_string(err) << std::endl;
            compilationFailures++;
            return false;
        }

        size_t length = endPos - startPos;
        auto compiledFunc = std::make_unique<CompiledNativeFunction>(
            address, length, nativeFunc);
        compiledFunctions[address] = std::move(compiledFunc);
        totalCompilations++;
        std::cout << "[JIT] Successfully compiled function at address "
                  << address << " (" << length << " bytes)" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[JIT] Compilation failed: " << e.what() << std::endl;
        compilationFailures++;
        return false;
    }
}

bool JITCompiler::compileSimpleFunction(asmjit::x86::Compiler& cc,
                                        const std::vector<uint8_t>& bytecode,
                                        size_t startPos, size_t endPos,
                                        const asmjit::x86::Gp& stackPtr,
                                        const asmjit::x86::Gp& heapPtr,
                                        JITCompiler* jitPtr, uint8_t argCount) {
    std::vector<asmjit::x86::Gp> valueStack;
    std::vector<asmjit::x86::Gp> locals(256);
    std::map<size_t, asmjit::Label> labels;
    bool hasReturn = false;
    for (uint8_t i = 0; i < argCount; ++i) {
        locals[i] = cc.new_gp32("param");
        asmjit::InvokeNode* invokeNode;
        cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                  asmjit::imm((uint64_t)jit_helper_getlocal),
                  asmjit::FuncSignature::build<int32_t, void*, uint8_t>());
        invokeNode->set_arg(0, stackPtr);
        invokeNode->set_arg(1, asmjit::imm(i));
        invokeNode->set_ret(0, locals[i]);
    }

    size_t scanIp = startPos;
    while (scanIp < endPos) {
        uint8_t opcode = bytecode[scanIp++];
        switch (opcode) {
        case OP_JMP:
        case OP_JZ:
        case OP_JNZ:
            if (scanIp + 2 <= endPos) {
                int16_t offset =
                    *reinterpret_cast<const int16_t*>(&bytecode[scanIp]);
                size_t targetPos = static_cast<size_t>(
                    static_cast<int32_t>(scanIp + 2) + offset);
                if (targetPos >= startPos && targetPos < endPos) {
                    if (labels.find(targetPos) == labels.end()) {
                        labels[targetPos] = cc.new_label();
                    }
                }

                scanIp += 2;
            }

            break;
        case OP_ICONST:
        case OP_CALL:
            scanIp += 4;
            break;
        case OP_LOAD:
        case OP_STORE:
        case OP_RET:
            scanIp += 1;
            break;
        default:
            break;
        }
    }

    size_t ip = startPos;
    std::cout << "[JIT DEBUG] Starting code generation from " << startPos
              << " to " << endPos << std::endl;
    while (ip < endPos) {
        auto labelIt = labels.find(ip);
        if (labelIt != labels.end()) {
            std::cout << "[JIT DEBUG] Binding label at position " << ip
                      << std::endl;
            cc.bind(labelIt->second);
        }

        uint8_t opcode = bytecode[ip++];
        std::cout << "[JIT DEBUG] ip=" << (ip - 1) << " opcode=0x" << std::hex
                  << (int)opcode << std::dec;
        switch (opcode) {
        case OP_POP: {
            if (valueStack.empty())
                return false;
            valueStack.pop_back();
            break;
        }

        case OP_DUP: {
            if (valueStack.empty())
                return false;
            asmjit::x86::Gp top = valueStack.back();
            asmjit::x86::Gp dup = cc.new_gp32("dup");
            cc.mov(dup, top);
            valueStack.push_back(dup);
            break;
        }

        case OP_LOAD: {
            if (ip >= endPos)
                return false;
            uint8_t localIndex = bytecode[ip++];
            std::cout << " LOAD local[" << (int)localIndex << "]" << std::endl;
            if (!locals[localIndex].is_valid()) {
                locals[localIndex] = cc.new_gp32("local");
                cc.mov(locals[localIndex], 0);
                std::cout << "[JIT DEBUG]   Created new local variable "
                          << (int)localIndex << std::endl;
            }

            asmjit::x86::Gp value = cc.new_gp32("loaded");
            cc.mov(value, locals[localIndex]);
            valueStack.push_back(value);
            std::cout << "[JIT DEBUG]   valueStack.size now = "
                      << valueStack.size() << std::endl;
            break;
        }

        case OP_STORE: {
            if (ip >= endPos || valueStack.empty())
                return false;
            uint8_t localIndex = bytecode[ip++];
            asmjit::x86::Gp value = valueStack.back();
            valueStack.pop_back();
            if (!locals[localIndex].is_valid()) {
                locals[localIndex] = cc.new_gp32("local");
            }

            cc.mov(locals[localIndex], value);
            break;
        }

        case OP_JMP: {
            if (ip + 2 > endPos)
                return false;
            int16_t offset = *reinterpret_cast<const int16_t*>(&bytecode[ip]);
            size_t targetPos = ip + 2 + offset;
            ip += 2;
            auto targetLabel = labels.find(targetPos);
            if (targetLabel == labels.end())
                return false;
            cc.jmp(targetLabel->second);
            break;
        }

        case OP_JZ: {
            if (ip + 2 > endPos || valueStack.empty())
                return false;
            int16_t offset = *reinterpret_cast<const int16_t*>(&bytecode[ip]);
            size_t targetPos = ip + 2 + offset;
            ip += 2;
            auto targetLabel = labels.find(targetPos);
            if (targetLabel == labels.end())
                return false;
            asmjit::x86::Gp condition = valueStack.back();
            valueStack.pop_back();
            cc.test(condition, condition);
            cc.jz(targetLabel->second);
            break;
        }

        case OP_JNZ: {
            if (ip + 2 > endPos || valueStack.empty())
                return false;
            int16_t offset = *reinterpret_cast<const int16_t*>(&bytecode[ip]);
            size_t targetPos = ip + 2 + offset;
            ip += 2;
            auto targetLabel = labels.find(targetPos);
            if (targetLabel == labels.end())
                return false;
            asmjit::x86::Gp condition = valueStack.back();
            valueStack.pop_back();
            cc.test(condition, condition);
            cc.jnz(targetLabel->second);
            break;
        }

        case OP_ICONST: {
            if (ip + 4 > endPos)
                return false;
            int32_t value = *reinterpret_cast<const int32_t*>(&bytecode[ip]);
            ip += 4;
            asmjit::x86::Gp reg = cc.new_gp32("const");
            cc.mov(reg, value);
            valueStack.push_back(reg);
            break;
        }

        case OP_ADD: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("add_result");
            cc.mov(result, a);
            cc.add(result, b);
            valueStack.push_back(result);
            break;
        }

        case OP_SUB: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("sub_result");
            cc.mov(result, a);
            cc.sub(result, b);
            valueStack.push_back(result);
            break;
        }

        case OP_MUL: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("mul_result");
            cc.mov(result, a);
            cc.imul(result, b);
            valueStack.push_back(result);
            break;
        }

        case OP_DIV: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("div_result");
            cc.mov(asmjit::x86::eax, a);
            cc.cdq(asmjit::x86::edx, asmjit::x86::eax);
            cc.idiv(asmjit::x86::edx, asmjit::x86::eax, b);
            cc.mov(result, asmjit::x86::eax);
            valueStack.push_back(result);
            break;
        }

        case OP_MOD: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("mod_result");
            cc.mov(asmjit::x86::eax, a);
            cc.cdq(asmjit::x86::edx, asmjit::x86::eax);
            cc.idiv(asmjit::x86::edx, asmjit::x86::eax, b);
            cc.mov(result, asmjit::x86::edx);
            valueStack.push_back(result);
            break;
        }

        case OP_NEG: {
            if (valueStack.empty())
                return false;
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("neg_result");
            cc.mov(result, a);
            cc.neg(result);
            valueStack.push_back(result);
            break;
        }

        case OP_CMPEQ: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("cmp_result");
            cc.cmp(a, b);
            cc.sete(result.r8());
            cc.movzx(result, result.r8());
            valueStack.push_back(result);
            break;
        }

        case OP_CMPNE: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("cmp_result");
            cc.cmp(a, b);
            cc.setne(result.r8());
            cc.movzx(result, result.r8());
            valueStack.push_back(result);
            break;
        }

        case OP_CMPLT: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("cmp_result");
            cc.cmp(a, b);
            cc.setl(result.r8());
            cc.movzx(result, result.r8());
            valueStack.push_back(result);
            break;
        }

        case OP_CMPGT: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("cmp_result");
            cc.cmp(a, b);
            cc.setg(result.r8());
            cc.movzx(result, result.r8());
            valueStack.push_back(result);
            break;
        }

        case OP_CMPLE: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("cmp_result");
            cc.cmp(a, b);
            cc.setle(result.r8());
            cc.movzx(result, result.r8());
            valueStack.push_back(result);
            break;
        }

        case OP_CMPGE: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp b = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp a = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp result = cc.new_gp32("cmp_result");
            cc.cmp(a, b);
            cc.setge(result.r8());
            cc.movzx(result, result.r8());
            valueStack.push_back(result);
            break;
        }

        case OP_NEWARR: {
            if (valueStack.empty())
                return false;
            asmjit::x86::Gp size = valueStack.back();
            valueStack.pop_back();
            asmjit::InvokeNode* invokeNode;
            cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                      asmjit::imm((uint64_t)jit_helper_newarr),
                      asmjit::FuncSignature::build<int32_t, void*, int32_t>());
            invokeNode->set_arg(0, heapPtr);
            invokeNode->set_arg(1, size);
            asmjit::x86::Gp result = cc.new_gp32("newarr_result");
            invokeNode->set_ret(0, result);
            valueStack.push_back(result);
            break;
        }

        case OP_ALOAD: {
            if (valueStack.size() < 2)
                return false;
            asmjit::x86::Gp index = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp ref = valueStack.back();
            valueStack.pop_back();
            asmjit::InvokeNode* invokeNode;
            cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                      asmjit::imm((uint64_t)jit_helper_aload),
                      asmjit::FuncSignature::build<int32_t, void*, int32_t,
                                                   int32_t>());
            invokeNode->set_arg(0, heapPtr);
            invokeNode->set_arg(1, ref);
            invokeNode->set_arg(2, index);
            asmjit::x86::Gp result = cc.new_gp32("aload_result");
            invokeNode->set_ret(0, result);
            valueStack.push_back(result);
            break;
        }

        case OP_ASTORE: {
            if (valueStack.size() < 3)
                return false;
            asmjit::x86::Gp value = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp index = valueStack.back();
            valueStack.pop_back();
            asmjit::x86::Gp ref = valueStack.back();
            valueStack.pop_back();
            asmjit::InvokeNode* invokeNode;
            cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                      asmjit::imm((uint64_t)jit_helper_astore),
                      asmjit::FuncSignature::build<void, void*, int32_t,
                                                   int32_t, int32_t>());
            invokeNode->set_arg(0, heapPtr);
            invokeNode->set_arg(1, ref);
            invokeNode->set_arg(2, index);
            invokeNode->set_arg(3, value);
            break;
        }

        case OP_ALEN: {
            if (valueStack.empty())
                return false;
            asmjit::x86::Gp ref = valueStack.back();
            valueStack.pop_back();
            asmjit::InvokeNode* invokeNode;
            cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                      asmjit::imm((uint64_t)jit_helper_alen),
                      asmjit::FuncSignature::build<int32_t, void*, int32_t>());
            invokeNode->set_arg(0, heapPtr);
            invokeNode->set_arg(1, ref);
            asmjit::x86::Gp result = cc.new_gp32("alen_result");
            invokeNode->set_ret(0, result);
            valueStack.push_back(result);
            break;
        }

        case OP_PRINT: {
            if (valueStack.empty())
                return false;
            asmjit::x86::Gp value = valueStack.back();
            valueStack.pop_back();
            asmjit::InvokeNode* invokeNode;
            cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                      asmjit::imm((uint64_t)jit_helper_print),
                      asmjit::FuncSignature::build<void, int32_t>());
            invokeNode->set_arg(0, value);
            break;
        }

        case OP_CALL: {
            if (ip + 4 > endPos)
                return false;
            int32_t targetAddr =
                *reinterpret_cast<const int32_t*>(&bytecode[ip]);
            ip += 4;
            uint8_t calleeArity = 0;
            auto it = g_functionArity.find(targetAddr);
            if (it != g_functionArity.end()) {
                calleeArity = it->second;
            }

            if (calleeArity > 0 && valueStack.size() >= calleeArity) {
                std::vector<asmjit::x86::Gp> params;
                for (uint8_t i = 0; i < calleeArity; ++i) {
                    params.push_back(valueStack.back());
                    valueStack.pop_back();
                }

                for (uint8_t i = 0; i < calleeArity; ++i) {
                    asmjit::InvokeNode* setLocalNode;
                    cc.invoke(asmjit::Out<asmjit::InvokeNode*>(setLocalNode),
                              asmjit::imm((uint64_t)jit_helper_setlocal),
                              asmjit::FuncSignature::build<void, void*, uint8_t,
                                                           int32_t>());
                    setLocalNode->set_arg(0, stackPtr);
                    setLocalNode->set_arg(1, asmjit::imm(i));
                    setLocalNode->set_arg(2, params[i]);
                }
            }

            asmjit::x86::Gp targetReg = cc.new_gp32("call_target");
            cc.mov(targetReg, targetAddr);
            asmjit::InvokeNode* invokeNode;
            cc.invoke(asmjit::Out<asmjit::InvokeNode*>(invokeNode),
                      asmjit::imm((uint64_t)jit_helper_call),
                      asmjit::FuncSignature::build<int32_t, void*, void*,
                                                   int32_t, void*, void*>());
            invokeNode->set_arg(0, stackPtr);
            invokeNode->set_arg(1, heapPtr);
            invokeNode->set_arg(2, targetReg);
            invokeNode->set_arg(3, asmjit::imm((uint64_t)bytecode.data()));
            invokeNode->set_arg(4, asmjit::imm((uint64_t)jitPtr));
            asmjit::x86::Gp result = cc.new_gp32("call_result");
            invokeNode->set_ret(0, result);
            valueStack.push_back(result);
            break;
        }

        case OP_RET: {
            if (ip + 1 > endPos)
                return false;
            uint8_t argCount = bytecode[ip++];
            (void)argCount;
            std::cout << "[JIT DEBUG] RET argCount=" << (int)argCount
                      << " valueStack.size=" << valueStack.size() << std::endl;
            if (!valueStack.empty()) {
                asmjit::x86::Gp returnValue = valueStack.back();
                valueStack.pop_back();
                std::cout << "[JIT DEBUG] Returning value from valueStack"
                          << std::endl;
                cc.mov(asmjit::x86::eax, returnValue);
            } else {
                std::cout << "[JIT DEBUG] valueStack empty, returning 0"
                          << std::endl;
                cc.mov(asmjit::x86::eax, 0);
            }

            cc.ret(asmjit::x86::eax);
            hasReturn = true;
            break;
        }

        default:
            std::cerr << "[JIT] Unsupported opcode: 0x" << std::hex
                      << (int)opcode << std::dec << std::endl;
            return false;
        }
    }

    return hasReturn;
}

void JITCompiler::emitStackOperation(asmjit::x86::Compiler& cc, uint8_t opcode,
                                     const asmjit::x86::Gp& stackPtr,
                                     const asmjit::x86::Gp& tempReg) {
    (void)cc;
    (void)opcode;
    (void)stackPtr;
    (void)tempReg;
}

void JITCompiler::registerFunctionMetadata(int32_t address, uint8_t argCount,
                                           uint8_t localCount) {
    g_functionArity[address] = argCount;
    g_functionLocalCount[address] = localCount;
}

void JITCompiler::registerBytecode(const std::vector<uint8_t>* bytecode) {
    g_bytecode = bytecode;
}

void JITCompiler::removeFunction(int32_t address) {
    auto it = compiledFunctions.find(address);
    if (it != compiledFunctions.end()) {
        runtime.release(it->second->nativeCode);
        compiledFunctions.erase(it);
    }
}

void JITCompiler::clear() {
    for (auto& pair : compiledFunctions) {
        runtime.release(pair.second->nativeCode);
    }

    compiledFunctions.clear();
}

void JITCompiler::printStats() const {
    std::cout << "=== JIT Compiler Statistics (AsmJit) ===" << std::endl;
    std::cout << "Enabled: " << (enabled ? "YES" : "NO") << std::endl;
    std::cout << "Compiled functions: " << compiledFunctions.size()
              << std::endl;
    std::cout << "Total compilations: " << totalCompilations << std::endl;
    std::cout << "Compilation failures: " << compilationFailures << std::endl;
    std::cout << "Total JIT executions: " << totalExecutions << std::endl;
    std::cout << std::endl;
    if (!compiledFunctions.empty()) {
        std::cout << std::setw(12) << "Address" << std::setw(12) << "Length"
                  << std::setw(15) << "Executions" << std::endl;
        std::cout << std::string(39, '-') << std::endl;
        for (const auto& [address, func] : compiledFunctions) {
            std::cout << std::setw(12) << address << std::setw(12)
                      << func->length << std::setw(15) << func->executionCount
                      << std::endl;
        }
    }

    std::cout << "========================================" << std::endl;
}

} // namespace elder
