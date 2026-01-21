#include "stack.h"
#include <iomanip>
#include <iostream>


namespace elder {

VMStack::VMStack() : currentLocalBase(0) {
    operandStack.reserve(1024);
    callFrames.reserve(64);
}

void VMStack::push(int32_t value) {
    operandStack.push_back(value);
}

int32_t VMStack::pop() {
    if (operandStack.empty()) {
        throw StackUnderflowException();
    }

    int32_t value = operandStack.back();
    operandStack.pop_back();
    return value;
}

int32_t VMStack::peek(size_t offset) const {
    if (offset >= operandStack.size()) {
        throw StackUnderflowException();
    }

    return operandStack[operandStack.size() - 1 - offset];
}

void VMStack::dup() {
    if (operandStack.empty()) {
        throw StackUnderflowException();
    }

    operandStack.push_back(operandStack.back());
}

int32_t VMStack::getOperand(size_t index) const {
    if (index >= operandStack.size()) {
        throw std::out_of_range("Operand index out of range");
    }

    return operandStack[index];
}

void VMStack::setLocal(uint8_t index, int32_t value) {
    validateLocalIndex(index);
    size_t absoluteIndex = getAbsoluteLocalIndex(index);
    while (operandStack.size() <= absoluteIndex) {
        operandStack.push_back(0);
    }

    operandStack[absoluteIndex] = value;
}

int32_t VMStack::getLocal(uint8_t index) const {
    validateLocalIndex(index);
    size_t absoluteIndex = getAbsoluteLocalIndex(index);
    if (absoluteIndex >= operandStack.size()) {
        throw InvalidLocalIndexException(index);
    }

    return operandStack[absoluteIndex];
}

uint8_t VMStack::getLocalCount() const {
    if (callFrames.empty()) {
        return 0;
    }
    return callFrames.back().localCount;
}

void VMStack::pushFrame(size_t returnAddr, uint8_t localCount) {
    size_t newLocalBase = operandStack.size();
    callFrames.emplace_back(returnAddr, newLocalBase, localCount);
    currentLocalBase = newLocalBase;
    for (uint8_t i = 0; i < localCount; ++i) {
        operandStack.push_back(0);
    }
}

void VMStack::popFrame() {
    if (callFrames.empty()) {
        throw NoActiveFrameException();
    }

    const CallFrame& frame = callFrames.back();
    size_t newSize = frame.localBase;
    operandStack.resize(newSize);
    callFrames.pop_back();
    if (!callFrames.empty()) {
        currentLocalBase = callFrames.back().localBase;
    } else {
        currentLocalBase = 0;
    }
}

size_t VMStack::getCurrentReturnAddress() const {
    if (callFrames.empty()) {
        throw NoActiveFrameException();
    }

    return callFrames.back().returnAddress;
}

void VMStack::clear() {
    operandStack.clear();
    callFrames.clear();
    currentLocalBase = 0;
}

bool VMStack::isValid() const {
    for (const auto& frame : callFrames) {
        if (frame.localBase > operandStack.size()) {
            return false;
        }
        if (frame.localBase + frame.localCount > operandStack.size()) {
            return false;
        }
    }

    if (!callFrames.empty()) {
        if (currentLocalBase != callFrames.back().localBase) {
            return false;
        }
    } else {
        if (currentLocalBase != 0) {
            return false;
        }
    }

    return true;
}

void VMStack::dump() const {
    std::cout << "=== VM Stack Dump ===" << std::endl;
    std::cout << "Operand Stack Size: " << operandStack.size() << std::endl;
    std::cout << "Call Frames: " << callFrames.size() << std::endl;
    std::cout << "Current Local Base: " << currentLocalBase << std::endl;
    std::cout << "\nOperand Stack:" << std::endl;
    for (size_t i = 0; i < operandStack.size(); ++i) {
        std::cout << "  [" << std::setw(3) << i << "] = " << std::setw(10)
                  << operandStack[i];
        for (size_t j = 0; j < callFrames.size(); ++j) {
            const CallFrame& frame = callFrames[j];
            if (i >= frame.localBase &&
                i < frame.localBase + frame.localCount) {
                std::cout << " (local " << (i - frame.localBase) << " of frame "
                          << j << ")";
                break;
            }
        }

        std::cout << std::endl;
    }

    std::cout << "\nCall Frames:" << std::endl;
    for (size_t i = 0; i < callFrames.size(); ++i) {
        const CallFrame& frame = callFrames[i];
        std::cout << "  Frame " << i << ": ret=" << frame.returnAddress
                  << ", base=" << frame.localBase
                  << ", locals=" << static_cast<int>(frame.localCount)
                  << std::endl;
    }

    std::cout << "=====================" << std::endl;
}

void VMStack::validateLocalIndex(uint8_t index) const {
    if (callFrames.empty()) {
        throw NoActiveFrameException();
    }

    const CallFrame& frame = callFrames.back();
    if (index >= frame.localCount) {
        throw InvalidLocalIndexException(index);
    }
}

size_t VMStack::getAbsoluteLocalIndex(uint8_t index) const {
    if (callFrames.empty()) {
        throw NoActiveFrameException();
    }

    return callFrames.back().localBase + index;
}

const CallFrame& VMStack::getFrame(size_t index) const {
    if (index >= callFrames.size()) {
        throw std::out_of_range("Frame index out of range");
    }

    return callFrames[index];
}

int32_t VMStack::getLocalFromFrame(size_t frameIndex,
                                   uint8_t localIndex) const {
    if (frameIndex >= callFrames.size()) {
        throw std::out_of_range("Frame index out of range");
    }

    const CallFrame& frame = callFrames[frameIndex];
    if (localIndex >= frame.localCount) {
        throw InvalidLocalIndexException(localIndex);
    }

    size_t absoluteIndex = frame.localBase + localIndex;
    if (absoluteIndex >= operandStack.size()) {
        return 0;
    }
    return operandStack[absoluteIndex];
}

} // namespace elder
