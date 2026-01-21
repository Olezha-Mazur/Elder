#include "heap.h"
#include <algorithm>
#include <iomanip>
#include <iostream>


namespace elder {

ArrayObject::ArrayObject(size_t arraySize)
    : size(arraySize), marked(false) {
    if (arraySize == 0) {
        throw ArraySizeException(arraySize);
    }

    if (arraySize > VMHeap::MAX_ARRAY_SIZE) {
        throw ArraySizeException(arraySize);
    }

    try {
        data = new int32_t[arraySize];
        std::fill(data, data + arraySize, 0);
    } catch (const std::bad_alloc&) {
        throw OutOfMemoryException();
    }
}

ArrayObject::~ArrayObject() {
    delete[] data;
}

VMHeap::VMHeap()
    : totalAllocated(0), gcThreshold(DEFAULT_GC_THRESHOLD),
      gcCollections(0), objectsAllocated(0), objectsFreed(0) {
    arrays.reserve(1024);
}

VMHeap::~VMHeap() {
    clear();
}

int32_t VMHeap::allocateArray(size_t size) {
    if (size == 0) {
        throw ArraySizeException(size);
    }

    if (size > MAX_ARRAY_SIZE) {
        throw ArraySizeException(size);
    }

    try {
        auto arrayObj = std::make_unique<ArrayObject>(size);
        size_t memoryUsed = size * sizeof(int32_t) + sizeof(ArrayObject);
        size_t index = findFreeSlot();
        if (index == arrays.size()) {
            arrays.push_back(std::move(arrayObj));
        } else {
            arrays[index] = std::move(arrayObj);
        }

        updateAllocationStats(memoryUsed);
        return static_cast<int32_t>(index);
    } catch (const std::bad_alloc&) {
        throw OutOfMemoryException();
    }
}

int32_t VMHeap::getArrayElement(int32_t ref, size_t index) {
    validateReference(ref);
    validateArrayIndex(ref, index);
    return arrays[ref]->data[index];
}

void VMHeap::setArrayElement(int32_t ref, size_t index, int32_t value) {
    validateReference(ref);
    validateArrayIndex(ref, index);
    arrays[ref]->data[index] = value;
}

size_t VMHeap::getArrayLength(int32_t ref) {
    validateReference(ref);
    return arrays[ref]->size;
}

bool VMHeap::isValidReference(int32_t ref) const {
    return ref >= 0 && static_cast<size_t>(ref) < arrays.size() &&
           arrays[ref] != nullptr;
}

void VMHeap::markArray(int32_t ref) {
    if (isValidReference(ref)) {
        arrays[ref]->marked = true;
    }
}

void VMHeap::clearMarks() {
    for (auto& array : arrays) {
        if (array) {
            array->marked = false;
        }
    }
}

size_t VMHeap::sweep() {
    size_t freedObjects = 0;
    size_t freedMemory = 0;
    for (size_t i = 0; i < arrays.size(); ++i) {
        if (arrays[i] && !arrays[i]->marked) {
            size_t objectSize =
                arrays[i]->size * sizeof(int32_t) + sizeof(ArrayObject);
            arrays[i].reset();
            freeSlot(i);
            freedObjects++;
            freedMemory += objectSize;
        }
    }

    objectsFreed += freedObjects;
    totalAllocated -= freedMemory;
    return freedObjects;
}

bool VMHeap::needsGC() const {
    return totalAllocated >= gcThreshold;
}

size_t VMHeap::getLiveObjectCount() const {
    size_t count = 0;
    for (const auto& array : arrays) {
        if (array) {
            count++;
        }
    }

    return count;
}

VMHeap::GCStats VMHeap::getGCStats() const {
    return {gcCollections, objectsAllocated, objectsFreed, totalAllocated,
            getLiveObjectCount()};
}

void VMHeap::dump() const {
    std::cout << "=== VM Heap Dump ===" << std::endl;
    std::cout << "Total Allocated: " << totalAllocated << " bytes" << std::endl;
    std::cout << "GC Threshold: " << gcThreshold << " bytes" << std::endl;
    std::cout << "Live Objects: " << getLiveObjectCount() << std::endl;
    std::cout << "GC Collections: " << gcCollections << std::endl;
    std::cout << "Objects Allocated: " << objectsAllocated << std::endl;
    std::cout << "Objects Freed: " << objectsFreed << std::endl;
    std::cout << "\nArray Objects:" << std::endl;
    for (size_t i = 0; i < arrays.size(); ++i) {
        if (arrays[i]) {
            std::cout << "  [" << std::setw(3) << i << "] size=" << std::setw(6)
                      << arrays[i]->size
                      << ", marked=" << (arrays[i]->marked ? "Y" : "N")
                      << ", data=[";
            size_t showCount =
                std::min(arrays[i]->size, static_cast<size_t>(5));
            for (size_t j = 0; j < showCount; ++j) {
                if (j > 0)
                    std::cout << ", ";
                std::cout << arrays[i]->data[j];
            }

            if (arrays[i]->size > showCount) {
                std::cout << ", ...";
            }

            std::cout << "]" << std::endl;
        }
    }

    std::cout << "\nFree Slots: ";
    for (size_t slot : freeSlots) {
        std::cout << slot << " ";
    }

    std::cout << std::endl;
    std::cout << "===================" << std::endl;
}

bool VMHeap::validate() const {
    for (size_t i = 0; i < arrays.size(); ++i) {
        if (arrays[i]) {
            if (arrays[i]->data == nullptr) {
                return false;
            }
            if (arrays[i]->size == 0 || arrays[i]->size > MAX_ARRAY_SIZE) {
                return false;
            }
        }
    }

    for (size_t slot : freeSlots) {
        if (slot >= arrays.size() || arrays[slot] != nullptr) {
            return false;
        }
    }

    return true;
}

void VMHeap::clear() {
    arrays.clear();
    freeSlots.clear();
    totalAllocated = 0;
    objectsAllocated = 0;
    objectsFreed = 0;
    gcCollections = 0;
}

void VMHeap::defragment() {
    size_t writeIndex = 0;
    for (size_t readIndex = 0; readIndex < arrays.size(); ++readIndex) {
        if (arrays[readIndex]) {
            if (writeIndex != readIndex) {
                arrays[writeIndex] = std::move(arrays[readIndex]);
            }

            writeIndex++;
        }
    }

    arrays.resize(writeIndex);
    freeSlots.clear();
}

size_t VMHeap::findFreeSlot() {
    if (!freeSlots.empty()) {
        size_t slot = freeSlots.back();
        freeSlots.pop_back();
        return slot;
    }

    return arrays.size();
}

void VMHeap::freeSlot(size_t index) {
    if (index < arrays.size()) {
        freeSlots.push_back(index);
    }
}

void VMHeap::validateReference(int32_t ref) const {
    if (!isValidReference(ref)) {
        throw InvalidReferenceException(ref);
    }
}

void VMHeap::validateArrayIndex(int32_t ref, size_t index) const {
    if (index >= arrays[ref]->size) {
        throw ArrayIndexOutOfBoundsException(index, arrays[ref]->size);
    }
}

void VMHeap::updateAllocationStats(size_t size) {
    totalAllocated += size;
    objectsAllocated++;
}

void VMHeap::updateDeallocationStats(size_t size) {
    totalAllocated -= size;
    objectsFreed++;
}

} // namespace elder
