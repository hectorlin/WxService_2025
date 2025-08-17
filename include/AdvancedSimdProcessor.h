#pragma once

#include "Message.h"
#include <immintrin.h>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace hft {

/**
 * @brief Advanced SIMD processor for ultra-low latency HFT
 * Optimized for ultra-compact messages and batch processing
 */
class AdvancedSimdProcessor {
public:
    AdvancedSimdProcessor() = default;
    
    /**
     * @brief Process message batch using SIMD for maximum throughput
     */
    static void processBatch(MessageBatch& batch, uint64_t timestamp) {
        if (batch.isEmpty()) return;
        
        #if defined(__AVX2__)
            processBatchAvx2(batch, timestamp);
        #elif defined(__SSE4_2__)
            processBatchSse42(batch, timestamp);
        #else
            processBatchScalar(batch, timestamp);
        #endif
    }
    
    /**
     * @brief Validate multiple ultra-compact messages simultaneously
     */
    static size_t validateUltraCompactMessages(const UltraCompactMessage* messages, size_t count) {
        if (!messages || count == 0) return 0;
        
        size_t validCount = 0;
        
        #if defined(__AVX2__)
            // Process 8 messages at a time using AVX2
            size_t vectorizedCount = count & ~7;
            
            for (size_t i = 0; i < vectorizedCount; i += 8) {
                validCount += validateUltraCompactBatchAvx2(&messages[i]);
            }
            
            // Process remaining messages
            for (size_t i = vectorizedCount; i < count; ++i) {
                if (messages[i].isValid()) {
                    validCount++;
                }
            }
        #else
            // Fallback to scalar processing
            for (size_t i = 0; i < count; ++i) {
                if (messages[i].isValid()) {
                    validCount++;
                }
            }
        #endif
        
        return validCount;
    }
    
    /**
     * @brief Update timestamps for multiple messages using SIMD
     */
    static void updateTimestampsBatch(UltraCompactMessage* messages, size_t count, uint64_t timestamp) {
        if (!messages || count == 0) return;
        
        #if defined(__AVX2__)
            // Process 8 messages at a time using AVX2
            size_t vectorizedCount = count & ~7;
            
            for (size_t i = 0; i < vectorizedCount; i += 8) {
                updateTimestampBatchAvx2(&messages[i], timestamp);
            }
            
            // Process remaining messages
            for (size_t i = vectorizedCount; i < count; ++i) {
                messages[i].timestamp = timestamp;
                messages[i].updateChecksum();
            }
        #else
            // Fallback to scalar processing
            for (size_t i = 0; i < count; ++i) {
                messages[i].timestamp = timestamp;
                messages[i].updateChecksum();
            }
        #endif
    }
    
    /**
     * @brief Zero multiple message payloads using SIMD
     */
    static void zeroPayloadsBatch(UltraCompactMessage* messages, size_t count) {
        if (!messages || count == 0) return;
        
        #if defined(__AVX2__)
            // Process 8 messages at a time using AVX2
            size_t vectorizedCount = count & ~7;
            
            for (size_t i = 0; i < vectorizedCount; i += 8) {
                zeroPayloadBatchAvx2(&messages[i]);
            }
            
            // Process remaining messages
            for (size_t i = vectorizedCount; i < count; ++i) {
                std::memset(messages[i].payload, 0, sizeof(messages[i].payload));
            }
        #else
            // Fallback to scalar processing
            for (size_t i = 0; i < count; ++i) {
                std::memset(messages[i].payload, 0, sizeof(messages[i].payload));
            }
        #endif
    }

private:
    // Scalar batch processing fallback
    static void processBatchScalar(MessageBatch& batch, uint64_t timestamp) {
        for (size_t i = 0; i < batch.count; ++i) {
            batch.messages[i].timestamp = timestamp;
            batch.messages[i].updateChecksum();
        }
    }
    
    #if defined(__AVX2__)
        // AVX2-optimized batch processing
        static void processBatchAvx2(MessageBatch& batch, uint64_t timestamp) {
            // Load 8 timestamps into AVX2 register
            __m256i timestamps = _mm256_set1_epi64x(timestamp);
            
            // Store timestamps to first 4 messages
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[0].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[1].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[2].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[3].timestamp), timestamps);
            
            // Store timestamps to next 4 messages
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[4].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[5].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[6].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&batch.messages[7].timestamp), timestamps);
            
            // Update checksums for all messages
            for (size_t i = 0; i < batch.count; ++i) {
                batch.messages[i].updateChecksum();
            }
        }
        
        // AVX2-optimized ultra-compact message validation
        static size_t validateUltraCompactBatchAvx2(const UltraCompactMessage* messages) {
            // Load 8 message types into AVX2 register
            __m128i types = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&messages[0].type));
            
            // Check if all types are > 0
            __m128i zero = _mm_setzero_si128();
            __m128i validTypes = _mm_cmpgt_epi16(types, zero);
            
            // Check if all types are valid
            int mask = _mm_movemask_epi8(validTypes);
            bool typesValid = (mask & 0xFFFF) == 0xFFFF;
            
            if (!typesValid) return 0;
            
            // Validate checksums for all messages
            size_t validCount = 0;
            for (size_t i = 0; i < 8; ++i) {
                if (messages[i].isValid()) {
                    validCount++;
                }
            }
            
            return validCount;
        }
        
        // AVX2-optimized timestamp update
        static void updateTimestampBatchAvx2(UltraCompactMessage* messages, uint64_t timestamp) {
            // Load 8 timestamps into AVX2 register
            __m256i timestamps = _mm256_set1_epi64x(timestamp);
            
            // Store timestamps to messages
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[0].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[1].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[2].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[3].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[4].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[5].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[6].timestamp), timestamps);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(&messages[7].timestamp), timestamps);
        }
        
        // AVX2-optimized payload zeroing
        static void zeroPayloadBatchAvx2(UltraCompactMessage* messages) {
            // Zero 8 payloads using AVX2
            __m256i zero = _mm256_setzero_si256();
            
            for (int i = 0; i < 8; ++i) {
                // Zero each payload (44 bytes = 2 AVX2 operations)
                _mm256_storeu_si256(
                    reinterpret_cast<__m256i*>(messages[i].payload), 
                    zero
                );
                _mm256_storeu_si256(
                    reinterpret_cast<__m256i*>(messages[i].payload + 32), 
                    zero
                );
            }
        }
    #endif
    
    #if defined(__SSE4_2__)
        // SSE4.2-optimized batch processing
        static void processBatchSse42(MessageBatch& batch, uint64_t timestamp) {
            // Process 4 messages at a time using SSE
            size_t vectorizedCount = batch.count & ~3;
            
            for (size_t i = 0; i < vectorizedCount; i += 4) {
                updateTimestampBatchSse42(&batch.messages[i], timestamp);
            }
            
            // Process remaining messages
            for (size_t i = vectorizedCount; i < batch.count; ++i) {
                batch.messages[i].timestamp = timestamp;
                batch.messages[i].updateChecksum();
            }
        }
        
        // SSE4.2-optimized timestamp update
        static void updateTimestampBatchSse42(UltraCompactMessage* messages, uint64_t timestamp) {
            // Load 4 timestamps into SSE register
            __m128i timestamps = _mm_set1_epi64x(timestamp);
            
            // Store timestamps to messages
            _mm_storeu_si128(reinterpret_cast<__m128i*>(&messages[0].timestamp), timestamps);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(&messages[1].timestamp), timestamps);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(&messages[2].timestamp), timestamps);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(&messages[3].timestamp), timestamps);
        }
    #endif
};

} // namespace hft 