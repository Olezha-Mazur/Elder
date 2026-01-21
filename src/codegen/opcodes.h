#ifndef OPCODES_H
#define OPCODES_H
#include <cstdint>


namespace elder {

constexpr uint8_t OP_ICONST = 0x01;
constexpr uint8_t OP_LOAD = 0x02;
constexpr uint8_t OP_STORE = 0x03;
constexpr uint8_t OP_POP = 0x04;
constexpr uint8_t OP_DUP = 0x05;
constexpr uint8_t OP_ADD = 0x10;
constexpr uint8_t OP_SUB = 0x11;
constexpr uint8_t OP_MUL = 0x12;
constexpr uint8_t OP_DIV = 0x13;
constexpr uint8_t OP_MOD = 0x14;
constexpr uint8_t OP_NEG = 0x15;
constexpr uint8_t OP_CMPEQ = 0x20;
constexpr uint8_t OP_CMPNE = 0x21;
constexpr uint8_t OP_CMPLT = 0x22;
constexpr uint8_t OP_CMPGT = 0x23;
constexpr uint8_t OP_CMPLE = 0x24;
constexpr uint8_t OP_CMPGE = 0x25;
constexpr uint8_t OP_JMP = 0x30;
constexpr uint8_t OP_JZ = 0x31;
constexpr uint8_t OP_JNZ = 0x32;
constexpr uint8_t OP_NEWARR = 0x40;
constexpr uint8_t OP_ALOAD = 0x41;
constexpr uint8_t OP_ASTORE = 0x42;
constexpr uint8_t OP_ALEN = 0x43;
constexpr uint8_t OP_CALL = 0x50;
constexpr uint8_t OP_RET = 0x51;
constexpr uint8_t OP_PRINT = 0x60;
constexpr uint8_t OP_HALT = 0xFF;
inline const char* getOpcodeName(uint8_t opcode) {
    switch (opcode) {
    case OP_ICONST:
        return "ICONST";
    case OP_LOAD:
        return "LOAD";
    case OP_STORE:
        return "STORE";
    case OP_POP:
        return "POP";
    case OP_DUP:
        return "DUP";
    case OP_ADD:
        return "ADD";
    case OP_SUB:
        return "SUB";
    case OP_MUL:
        return "MUL";
    case OP_DIV:
        return "DIV";
    case OP_MOD:
        return "MOD";
    case OP_NEG:
        return "NEG";
    case OP_CMPEQ:
        return "CMPEQ";
    case OP_CMPNE:
        return "CMPNE";
    case OP_CMPLT:
        return "CMPLT";
    case OP_CMPGT:
        return "CMPGT";
    case OP_CMPLE:
        return "CMPLE";
    case OP_CMPGE:
        return "CMPGE";
    case OP_JMP:
        return "JMP";
    case OP_JZ:
        return "JZ";
    case OP_JNZ:
        return "JNZ";
    case OP_NEWARR:
        return "NEWARR";
    case OP_ALOAD:
        return "ALOAD";
    case OP_ASTORE:
        return "ASTORE";
    case OP_ALEN:
        return "ALEN";
    case OP_CALL:
        return "CALL";
    case OP_RET:
        return "RET";
    case OP_PRINT:
        return "PRINT";
    case OP_HALT:
        return "HALT";
    default:
        return "UNKNOWN";
    }
}

} // namespace elder

#endif