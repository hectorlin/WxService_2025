#pragma once

#include <cstdint>
#include <cstring>
#include <algorithm>

namespace hft {

// Ultra-compact message that fits in single cache line (64 bytes)
struct UltraCompactMessage {
    uint64_t timestamp;      // 8 bytes
    uint32_t sequence;       // 4 bytes
    uint16_t type;           // 2 bytes
    uint16_t length;         // 2 bytes
    uint32_t checksum;       // 4 bytes
    char payload[44];        // 44 bytes (44 + 20 = 64 bytes total)
    
    UltraCompactMessage() : timestamp(0), sequence(0), type(0), length(0), checksum(0) {
        std::memset(payload, 0, sizeof(payload));
    }
    
    UltraCompactMessage(uint16_t msgType, uint32_t seq, const char* data = nullptr, uint16_t dataLen = 0)
        : timestamp(0), sequence(seq), type(msgType), length(dataLen), checksum(0) {
        std::memset(payload, 0, sizeof(payload));
        if (data && dataLen > 0) {
            std::memcpy(payload, data, std::min(dataLen, static_cast<uint16_t>(sizeof(payload))));
        }
        updateChecksum();
    }
    
    void updateChecksum() {
        checksum = 0;
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(this);
        for (size_t i = 0; i < sizeof(UltraCompactMessage) - sizeof(checksum); ++i) {
            checksum += bytes[i];
        }
    }
    
    bool isValid() const {
        uint32_t expectedChecksum = 0;
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(this);
        for (size_t i = 0; i < sizeof(UltraCompactMessage) - sizeof(checksum); ++i) {
            expectedChecksum += bytes[i];
        }
        return checksum == expectedChecksum;
    }
    
    static constexpr size_t size() { return sizeof(UltraCompactMessage); }
    static constexpr bool fitsInCacheLine() { return sizeof(UltraCompactMessage) <= 64; }
    static constexpr size_t payloadCapacity() { return sizeof(payload); }
};

// Message batch for vectorized processing
struct MessageBatch {
    static constexpr size_t BATCH_SIZE = 8; // Process 8 messages at once
    
    UltraCompactMessage messages[BATCH_SIZE];
    size_t count;
    
    MessageBatch() : count(0) {
        std::memset(messages, 0, sizeof(messages));
    }
    
    void add(const UltraCompactMessage& msg) {
        if (count < BATCH_SIZE) {
            messages[count++] = msg;
        }
    }
    
    void clear() {
        count = 0;
        std::memset(messages, 0, sizeof(messages));
    }
    
    bool isFull() const { return count == BATCH_SIZE; }
    bool isEmpty() const { return count == 0; }
};

// Legacy message structures for backward compatibility
struct Message {
    uint64_t timestamp;
    uint32_t sequence;
    uint16_t type;
    uint16_t length;
    char payload[256]; // Reduced from 1024
    
    Message() : timestamp(0), sequence(0), type(0), length(0) {
        std::memset(payload, 0, sizeof(payload));
    }
    
    Message(uint16_t msgType, uint32_t seq, const char* data = nullptr, uint16_t dataLen = 0)
        : timestamp(0), sequence(seq), type(msgType), length(dataLen) {
        std::memset(payload, 0, sizeof(payload));
        if (data && dataLen > 0) {
            std::memcpy(payload, data, std::min(dataLen, static_cast<uint16_t>(sizeof(payload))));
        }
    }
    
    static constexpr size_t size() { return sizeof(Message); }
    static constexpr bool fitsInCacheLine() { return sizeof(Message) <= 64; }
    static constexpr size_t payloadCapacity() { return sizeof(payload); }
};

struct CompactMessage {
    uint64_t timestamp;
    uint32_t sequence;
    uint16_t type;
    uint16_t length;
    char payload[64]; // New compact payload
    
    CompactMessage() : timestamp(0), sequence(0), type(0), length(0) {
        std::memset(payload, 0, sizeof(payload));
    }
    
    CompactMessage(uint16_t msgType, uint32_t seq, const char* data = nullptr, uint16_t dataLen = 0)
        : timestamp(0), sequence(seq), type(msgType), length(dataLen) {
        std::memset(payload, 0, sizeof(payload));
        if (data && dataLen > 0) {
            std::memcpy(payload, data, std::min(dataLen, static_cast<uint16_t>(sizeof(payload))));
        }
    }
    
    static constexpr size_t size() { return sizeof(CompactMessage); }
    static constexpr bool fitsInCacheLine() { return sizeof(CompactMessage) <= 64; }
    static constexpr size_t payloadCapacity() { return sizeof(payload); }
};

} // namespace hft 