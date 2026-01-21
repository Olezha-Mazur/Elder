#ifndef HEAP_H
#define HEAP_H
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>


namespace elder {


struct ArrayObject {
    int32_t* data;
    size_t size;
    bool marked;
    ArrayObject(size_t arraySize);
    ~ArrayObject();
    ArrayObject(const ArrayObject&) = delete;
    ArrayObject& operator=(const ArrayObject&) = delete;
};

class VMHeap {
  private:

    std::vector<std::unique_ptr<ArrayObject>> arrays;
    std::vector<size_t> freeSlots;
    size_t totalAllocated;
    size_t gcThreshold;
    size_t gcCollections;
    size_t objectsAllocated;
    size_t objectsFreed;
    static constexpr size_t DEFAULT_GC_THRESHOLD = 1024 * 1024;

  public:

    static constexpr size_t MAX_ARRAY_SIZE = 1000000;

  private:


  public:

    VMHeap();
    ~VMHeap();
    int32_t allocateArray(size_t size);
    int32_t getArrayElement(int32_t ref, size_t index);
    void setArrayElement(int32_t ref, size_t index, int32_t value);
    size_t getArrayLength(int32_t ref);
    bool isValidReference(int32_t ref) const;
    void markArray(int32_t ref);
    void clearMarks();
    size_t sweep();
    bool needsGC() const;
    size_t getTotalAllocated() const {
        return totalAllocated;
    }
    size_t getLiveObjectCount() const;

    struct GCStats {
        size_t collections;
        size_t objectsAllocated;
        size_t objectsFreed;
        size_t totalAllocated;
        size_t liveObjects;
    };
    GCStats getGCStats() const;
    void setGCThreshold(size_t threshold) {
        gcThreshold = threshold;
    }

    void dump() const;
    bool validate() const;
    void clear();
    void defragment();

  private:

    size_t findFreeSlot();
    void freeSlot(size_t index);
    void validateReference(int32_t ref) const;
    void validateArrayIndex(int32_t ref, size_t index) const;
    void updateAllocationStats(size_t size);
    void updateDeallocationStats(size_t size);
};

class HeapException : public std::exception {
  private:

    std::string message;

  public:

    explicit HeapException(const std::string& msg) : message(msg) {
    }

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class InvalidReferenceException : public HeapException {
  public:

    explicit InvalidReferenceException(int32_t ref)
        : HeapException("Invalid array reference: " + std::to_string(ref)) {
    }
};

class ArrayIndexOutOfBoundsException : public HeapException {
  public:

    ArrayIndexOutOfBoundsException(size_t index, size_t size)
        : HeapException("Array index out of bounds: " + std::to_string(index) +
                        " (size: " + std::to_string(size) + ")") {
    }
};

class ArraySizeException : public HeapException {
  public:

    explicit ArraySizeException(size_t size)
        : HeapException("Invalid array size: " + std::to_string(size)) {
    }
};

class OutOfMemoryException : public HeapException {
  public:

    OutOfMemoryException() : HeapException("Out of memory") {
    }
};
} // namespace elder

#endif