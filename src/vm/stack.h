#ifndef STACK_H
#define STACK_H
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>


namespace elder {


struct CallFrame {
    size_t returnAddress;
    size_t localBase;
    uint8_t localCount;
    CallFrame(size_t retAddr, size_t base, uint8_t count)
        : returnAddress(retAddr), localBase(base), localCount(count) {
    }
};

class VMStack {
  private:

    std::vector<int32_t> operandStack;
    std::vector<CallFrame> callFrames;
    size_t currentLocalBase;

  public:

    VMStack();
    ~VMStack() = default;
    void push(int32_t value);
    int32_t pop();
    int32_t peek(size_t offset = 0) const;
    void dup();
    size_t getOperandCount() const {
        return operandStack.size();
    }
    int32_t getOperand(size_t index) const;
    void setLocal(uint8_t index, int32_t value);
    int32_t getLocal(uint8_t index) const;
    uint8_t getLocalCount() const;
    void pushFrame(size_t returnAddr, uint8_t localCount);
    void popFrame();
    size_t getCurrentReturnAddress() const;
    bool hasFrames() const {
        return !callFrames.empty();
    }
    void clear();
    bool isValid() const;
    void dump() const;
    size_t getCallDepth() const {
        return callFrames.size();
    }
    const CallFrame& getFrame(size_t index) const;
    int32_t getLocalFromFrame(size_t frameIndex, uint8_t localIndex) const;

  private:

    void validateLocalIndex(uint8_t index) const;
    size_t getAbsoluteLocalIndex(uint8_t index) const;
};

class StackException : public std::exception {
  private:

    std::string message;

  public:

    explicit StackException(const std::string& msg) : message(msg) {
    }

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class StackUnderflowException : public StackException {
  public:

    StackUnderflowException() : StackException("Stack underflow") {
    }
};

class InvalidLocalIndexException : public StackException {
  public:

    explicit InvalidLocalIndexException(uint8_t index)
        : StackException("Invalid local variable index: " +
                         std::to_string(index)) {
    }
};

class NoActiveFrameException : public StackException {
  public:

    NoActiveFrameException() : StackException("No active call frame") {
    }
};
} // namespace elder

#endif