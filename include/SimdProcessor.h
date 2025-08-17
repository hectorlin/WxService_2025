#pragma once

#include "Message.h"
#include <immintrin.h>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace hft {

/**
 * @brief SIMD-optimized message processor for HFT applications
 * Uses AVX2/SSE4.2 instructions for vectorized processing
 */
class SimdProcessor {
public:
    SimdProcessor() = default;
    
    /**
     * @brief Vectorized message validation using SIMD
     */
    static size_t validateMessages(const Message* messages, size_t count) {
        if (!messages || count == 0) return 0;
        
        size_t validCount = 0;
        
        #if defined(__AVX2__)
            // Process 4 messages at a time using AVX2
            size_t vectorizedCount = count & ~3;
            
            for (size_t i = 0; i < vectorizedCount; i += 4) {
                if (validateMessageBatchAvx2(&messages[i])) {
                    validCount += 4;
                }
            }
            
            // Process remaining messages
            for (size_t i = vectorizedCount; i < count; ++i) {
                if (validateMessage(messages[i])) {
                    validCount++;
                }
            }
        #else
            // Fallback to scalar processing
            for (size_t i = 0; i < count; ++i) {
                if (validateMessage(messages[i])) {
                    validCount++;
                }
            }
        #endif
        
        return validCount;
    }
    
    /**
     * @brief Vectorized message timestamp update using SIMD
     */
    static void updateTimestamps(Message* messages, size_t count, uint64_t timestamp) {
        if (!messages || count == 0) return;
        
        #if defined(__AVX2__)
            // Process 4 messages at a time using AVX2
            size_t vectorizedCount = count & ~3;
            
            for (size_t i = 0; i < vectorizedCount; i += 4) {
                updateTimestampBatchAvx2(&messages[i], timestamp);
            }
            
            // Process remaining messages
            for (size_t i = vectorizedCount; i < count; ++i) {
                messages[i].timestamp = timestamp;
            }
        #else
            // Fallback to scalar processing
            for (size_t i = 0; i < count; ++i) {
                messages[i].timestamp = timestamp;
            }
        #endif
    }

private:
    // Scalar validation fallback
    static bool validateMessage(const Message& msg) {
        return msg.type > 0 && msg.length <= sizeof(msg.payload);
    }
    
    #if defined(__AVX2__)
        // AVX2-optimized batch validation
        static bool validateMessageBatchAvx2(const Message* messages) {
            // Load 4 message types into AVX2 register
            __m128i types = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&messages[0].type));
            
            // Check if all types are > 0
            __m128i zero = _mm_setzero_si128();
            __m128i validTypes = _mm_cmpgt_epi16(types, zero);
            
            // Check if all types are valid
            int mask = _mm_movemask_epi8(validTypes);
            return (mask & 0xFFFF) == 0xFFFF;
        }
        
        // AVX2-optimized timestamp update
        static void updateTimestampBatchAvx2(Message* messages, uint64_t timestamp) {
            // Load 4 timestamps into AVX2 register
            __m256i timestamps = _mm256_set1_epi64x(timestamp);
            
            // Store timestamps to messages
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[0].timestamp), timestamps);
        }
    #endif
};

} // namespace hft 