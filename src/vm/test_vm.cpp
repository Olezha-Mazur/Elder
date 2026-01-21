#include "vm.h"
#include <cassert>
#include <iostream>
#include <vector>

using namespace elder;
std::vector<uint8_t> createBytecode(std::initializer_list<uint8_t> bytes) {
    return std::vector<uint8_t>(bytes);
}

void addInt32(std::vector<uint8_t>& bytecode, int32_t value) {
    bytecode.push_back(value & 0xFF);
    bytecode.push_back((value >> 8) & 0xFF);
    bytecode.push_back((value >> 16) & 0xFF);
    bytecode.push_back((value >> 24) & 0xFF);
}

void addInt16(std::vector<uint8_t>& bytecode, int16_t value) {
    bytecode.push_back(value & 0xFF);
    bytecode.push_back((value >> 8) & 0xFF);
}

void testBasicStackOps() {
    std::cout << "Testing basic stack operations..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({OP_ICONST});
    addInt32(bytecode, 42);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 13);
    bytecode.push_back(OP_ADD);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    int result = vm.execute();
    assert(result == 0);
    std::cout << "✓ Basic stack operations test passed" << std::endl;
}

void testArithmetic() {
    std::cout << "Testing arithmetic operations..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({OP_ICONST});
    addInt32(bytecode, 10);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 5);
    bytecode.push_back(OP_ADD);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 3);
    bytecode.push_back(OP_MUL);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 2);
    bytecode.push_back(OP_SUB);
    bytecode.push_back(OP_PRINT);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    int result = vm.execute();
    assert(result == 0);
    std::cout << "✓ Arithmetic operations test passed" << std::endl;
}

void testLocalVariables() {
    std::cout << "Testing local variables..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({});
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 100);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 200);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(1);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(1);
    bytecode.push_back(OP_ADD);
    bytecode.push_back(OP_PRINT);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    vm.getStack().pushFrame(0, 3);
    int result = vm.execute();
    assert(result == 0);
    std::cout << "✓ Local variables test passed" << std::endl;
}

void testConditionalJumps() {
    std::cout << "Testing comparisons..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({});
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 10);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 5);
    bytecode.push_back(OP_CMPGT);
    bytecode.push_back(OP_PRINT);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 5);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 5);
    bytecode.push_back(OP_CMPEQ);
    bytecode.push_back(OP_PRINT);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    int result = vm.execute();
    assert(result == 0);
    std::cout << "✓ Comparisons test passed" << std::endl;
}

void testArrays() {
    std::cout << "Testing arrays..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({});
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 3);
    bytecode.push_back(OP_NEWARR);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(0);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 10);
    bytecode.push_back(OP_ASTORE);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 1);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 20);
    bytecode.push_back(OP_ASTORE);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 0);
    bytecode.push_back(OP_ALOAD);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 1);
    bytecode.push_back(OP_ALOAD);
    bytecode.push_back(OP_ADD);
    bytecode.push_back(OP_PRINT);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    vm.getStack().pushFrame(0, 5);
    int result = vm.execute();
    assert(result == 0);
    std::cout << "✓ Arrays test passed" << std::endl;
}

void testSimpleRecursion() {
    std::cout << "Testing simple recursion..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({});
    size_t functionStart = bytecode.size();
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 1);
    bytecode.push_back(OP_CMPLE);
    bytecode.push_back(OP_JZ);
    addInt16(bytecode, 8);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 1);
    bytecode.push_back(OP_RET);
    bytecode.push_back(1);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_LOAD);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 1);
    bytecode.push_back(OP_SUB);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(0);
    bytecode.push_back(OP_CALL);
    addInt32(bytecode, static_cast<int32_t>(functionStart));
    bytecode.push_back(OP_MUL);
    bytecode.push_back(OP_RET);
    bytecode.push_back(1);
    size_t mainStart = bytecode.size();
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 3);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(0);
    bytecode.push_back(OP_CALL);
    addInt32(bytecode, static_cast<int32_t>(functionStart));
    bytecode.push_back(OP_PRINT);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    vm.getStack().pushFrame(mainStart, 5);
    int result = vm.execute();
    assert(result == 0);
    std::cout << "✓ Simple recursion test passed" << std::endl;
}

void testGarbageCollection() {
    std::cout << "Testing garbage collection..." << std::endl;
    ElderVM vm;
    auto bytecode = createBytecode({});
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 5);
    bytecode.push_back(OP_NEWARR);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(0);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 10);
    bytecode.push_back(OP_NEWARR);
    bytecode.push_back(OP_POP);
    bytecode.push_back(OP_ICONST);
    addInt32(bytecode, 3);
    bytecode.push_back(OP_NEWARR);
    bytecode.push_back(OP_STORE);
    bytecode.push_back(1);
    bytecode.push_back(OP_HALT);
    vm.loadBytecodeFromVector(bytecode, {});
    vm.getStack().pushFrame(0, 5);
    size_t objectsBefore = vm.getHeap().getLiveObjectCount();
    int result = vm.execute();
    vm.getHeap().clearMarks();
    vm.getHeap().markArray(0);
    vm.getHeap().markArray(2);
    size_t freed = vm.getHeap().sweep();
    assert(result == 0);
    assert(freed > 0);
    std::cout << "✓ Garbage collection test passed (freed " << freed
              << " objects)" << std::endl;
}

int main() {
    std::cout << "=== Elder VM Test Suite ===" << std::endl;
    try {
        testBasicStackOps();
        testArithmetic();
        testLocalVariables();
        testConditionalJumps();
        testArrays();
        testSimpleRecursion();
        testGarbageCollection();
        std::cout << "\n🎉 All tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Test failed: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "==============================" << std::endl;
    return 0;
}
