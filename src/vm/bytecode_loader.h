#ifndef BYTECODE_LOADER_H
#define BYTECODE_LOADER_H
#include "../codegen/codegen.h"
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>


namespace elder {


class BytecodeLoader {
  public:

    struct LoadResult {
        std::vector<uint8_t> bytecode;
        std::vector<FunctionInfo> functions;
        bool success;
        std::string error;
        LoadResult() : success(false) {
        }
    };
    static LoadResult loadFromFile(const std::string& filename);
    static LoadResult loadFromVector(const std::vector<uint8_t>& data);
    static bool validateBytecode(const std::vector<uint8_t>& code);
    static void analyzeBytecode(const std::vector<uint8_t>& code);

  private:

    static bool validateInstruction(const std::vector<uint8_t>& code,
                                    size_t& pos);
    static size_t getOperandSize(uint8_t opcode);
    static bool validateJumps(const std::vector<uint8_t>& code);
    static bool validateCalls(const std::vector<uint8_t>& code,
                              const std::vector<FunctionInfo>& functions);
};

class BytecodeException : public std::exception {
  private:

    std::string message;

  public:

    explicit BytecodeException(const std::string& msg) : message(msg) {
    }

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class InvalidBytecodeException : public BytecodeException {
  public:

    explicit InvalidBytecodeException(const std::string& reason)
        : BytecodeException("Invalid bytecode: " + reason) {
    }
};

class FileLoadException : public BytecodeException {
  public:

    explicit FileLoadException(const std::string& filename)
        : BytecodeException("Failed to load file: " + filename) {
    }
};
} // namespace elder

#endif