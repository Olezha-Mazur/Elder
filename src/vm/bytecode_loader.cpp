#include "bytecode_loader.h"
#include <cstring>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>


namespace elder {

BytecodeLoader::LoadResult
BytecodeLoader::loadFromFile(const std::string& filename) {
    LoadResult result;
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        result.error = "Cannot open file: " + filename;
        return result;
    }

    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    if (fileSize == 0) {
        result.error = "Empty file";
        return result;
    }

    std::vector<uint8_t> fileData(fileSize);
    file.read(reinterpret_cast<char*>(fileData.data()), fileSize);
    if (!file.good()) {
        result.error = "Failed to read file";
        return result;
    }

    file.close();
    if (fileSize < 4 || memcmp(fileData.data(), "ARCV", 4) != 0) {
        result.error = "Invalid ARCV file format";
        return result;
    }

    size_t pos = 4;
    if (pos + 2 > fileSize) {
        result.error = "Truncated ARCV file";
        return result;
    }

    uint16_t version = *reinterpret_cast<uint16_t*>(&fileData[pos]);
    pos += 2;
    (void)version;
    if (pos + 4 > fileSize) {
        result.error = "Truncated ARCV file";
        return result;
    }

    uint32_t functionCount = *reinterpret_cast<uint32_t*>(&fileData[pos]);
    pos += 4;
    for (uint32_t i = 0; i < functionCount; i++) {
        if (pos + 2 > fileSize) {
            result.error = "Truncated function table";
            return result;
        }

        uint16_t nameLength = *reinterpret_cast<uint16_t*>(&fileData[pos]);
        pos += 2;
        if (pos + nameLength > fileSize) {
            result.error = "Truncated function name";
            return result;
        }

        std::string functionName(reinterpret_cast<char*>(&fileData[pos]),
                                 nameLength);
        pos += nameLength;
        if (pos >= fileSize) {
            result.error = "Truncated function arity";
            return result;
        }

        uint8_t arity = fileData[pos++];
        if (pos + 4 > fileSize) {
            result.error = "Truncated function entry point";
            return result;
        }

        uint32_t entryPoint = *reinterpret_cast<uint32_t*>(&fileData[pos]);
        pos += 4;
        result.functions.emplace_back(functionName, entryPoint, arity);
    }

    if (pos + 4 > fileSize) {
        result.error = "Truncated bytecode size";
        return result;
    }

    uint32_t bytecodeSize = *reinterpret_cast<uint32_t*>(&fileData[pos]);
    pos += 4;
    if (pos + bytecodeSize > fileSize) {
        result.error = "Truncated bytecode";
        return result;
    }

    result.bytecode.assign(fileData.begin() + pos,
                           fileData.begin() + pos + bytecodeSize);
    if (!validateBytecode(result.bytecode)) {
        result.error = "Invalid bytecode format";
        return result;
    }

    result.success = true;
    return result;
}

BytecodeLoader::LoadResult
BytecodeLoader::loadFromVector(const std::vector<uint8_t>& data) {
    LoadResult result;
    result.bytecode = data;
    if (!validateBytecode(result.bytecode)) {
        result.error = "Invalid bytecode format";
        return result;
    }

    result.success = true;
    return result;
}

bool BytecodeLoader::validateBytecode(const std::vector<uint8_t>& code) {
    if (code.empty()) {
        return false;
    }
    size_t pos = 0;
    while (pos < code.size()) {
        if (!validateInstruction(code, pos)) {
            return false;
        }
    }

    return true;
}

void BytecodeLoader::analyzeBytecode(const std::vector<uint8_t>& code) {
    std::cout << "=== Bytecode Analysis ===" << std::endl;
    std::cout << "Size: " << code.size() << " bytes" << std::endl;
    std::map<uint8_t, size_t> instructionCounts;
    size_t pos = 0;
    while (pos < code.size()) {
        uint8_t opcode = code[pos];
        instructionCounts[opcode]++;
        size_t operandSize = getOperandSize(opcode);
        pos += 1 + operandSize;
        if (pos > code.size()) {
            std::cout << "Warning: Instruction at " << (pos - 1 - operandSize)
                      << " extends beyond bytecode" << std::endl;
            break;
        }
    }

    std::cout << "Instructions found:" << std::endl;
    for (const auto& [opcode, count] : instructionCounts) {
        std::cout << "  0x" << std::hex << std::setfill('0') << std::setw(2)
                  << static_cast<int>(opcode) << ": " << std::dec << count
                  << std::endl;
    }
}

bool BytecodeLoader::validateInstruction(const std::vector<uint8_t>& code,
                                         size_t& pos) {
    if (pos >= code.size()) {
        return false;
    }
    uint8_t opcode = code[pos];
    size_t operandSize = getOperandSize(opcode);
    if (pos + 1 + operandSize > code.size()) {
        return false;
    }
    pos += 1 + operandSize;
    return true;
}

size_t BytecodeLoader::getOperandSize(uint8_t opcode) {
    switch (opcode) {
    case 0x01:
        return 4;
    case 0x02:
        return 1;
    case 0x03:
        return 1;
    case 0x10:
        return 0;
    case 0x11:
        return 0;
    case 0x12:
        return 0;
    case 0x13:
        return 0;
    case 0x14:
        return 0;
    case 0x20:
        return 0;
    case 0x21:
        return 0;
    case 0x22:
        return 0;
    case 0x23:
        return 0;
    case 0x24:
        return 0;
    case 0x25:
        return 0;
    case 0x30:
        return 2;
    case 0x31:
        return 2;
    case 0x32:
        return 2;
    case 0x40:
        return 0;
    case 0x41:
        return 0;
    case 0x42:
        return 0;
    case 0x43:
        return 0;
    case 0x50:
        return 4;
    case 0x51:
        return 1;
    case 0x60:
        return 0;
    case 0x70:
        return 0;
    case 0x71:
        return 0;
    case 0xff:
        return 0;
    default:
        return 0;
    }
}

bool BytecodeLoader::validateJumps(const std::vector<uint8_t>& code) {
    size_t pos = 0;
    while (pos < code.size()) {
        uint8_t opcode = code[pos];
        if (opcode == 0x30 || opcode == 0x31 || opcode == 0x32) {
            if (pos + 3 > code.size()) {
                return false;
            }
            int16_t offset = *reinterpret_cast<const int16_t*>(&code[pos + 1]);
            size_t targetPos =
                static_cast<size_t>(static_cast<int64_t>(pos) + offset);
            if (targetPos >= code.size()) {
                return false;
            }
        }

        size_t operandSize = getOperandSize(opcode);
        pos += 1 + operandSize;
    }

    return true;
}

bool BytecodeLoader::validateCalls(const std::vector<uint8_t>& code,
                                   const std::vector<FunctionInfo>& functions) {
    size_t pos = 0;
    while (pos < code.size()) {
        uint8_t opcode = code[pos];
        if (opcode == 0x50) {
            if (pos + 5 > code.size()) {
                return false;
            }
            uint32_t targetAddress =
                *reinterpret_cast<const uint32_t*>(&code[pos + 1]);
            bool validCall = false;
            for (const auto& func : functions) {
                if (func.entryAddr == targetAddress) {
                    validCall = true;
                    break;
                }
            }

            if (!validCall) {
                return false;
            }
        }

        size_t operandSize = getOperandSize(opcode);
        pos += 1 + operandSize;
    }

    return true;
}

} // namespace elder
