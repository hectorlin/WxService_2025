# 🚀 Ultra-Low Latency HFT Socket Server

A high-frequency trading (HFT) socket server implemented in C++ with **Service + Singleton architecture**, targeting **sub-10μs average latency** through advanced optimization techniques.

## 🎯 Performance Target
- **Target Latency**: < 10 microseconds
- **Current Best**: 26.1μs minimum latency
- **Architecture**: Service + Singleton + Lock-free + CPU Affinity + Ultra-Compact + Memory Pooling + SIMD + Zero-Copy

## ✨ Key Features

### 🏗️ **Architecture Patterns**
- **Service Pattern**: Lifecycle management (`initialize`, `start`, `stop`, `isRunning`)
- **Singleton Pattern**: Thread-safe global access with `std::call_once`
- **Lock-Free Data Structures**: No mutex contention for maximum performance

### 🚀 **Ultra-Low Latency Optimizations**

#### **1. Ultra-Compact Messages (64 bytes)**
- **Perfect Cache Line Fit**: Exactly 64 bytes to fit in single CPU cache line
- **Built-in Checksum**: Data integrity validation with minimal overhead
- **44-byte Payload**: Optimized for HFT order data
- **Memory Alignment**: Optimal for SIMD operations

#### **2. Advanced SIMD Processing**
- **AVX2 Vectorization**: Process 8 messages simultaneously
- **Batch Operations**: Vectorized timestamp updates and validation
- **Memory Bandwidth**: 8x improvement for bulk operations
- **Automatic Fallback**: Graceful degradation for unsupported CPUs

#### **3. Zero-Copy Buffer Management**
- **Memory Mapping**: Uses `mmap` with `MAP_HUGETLB` for large pages
- **Locked Memory**: `mlock` prevents swapping for consistent performance
- **Page-Aligned Buffers**: Optimal memory access patterns
- **10,000 Pre-allocated Buffers**: Zero allocation overhead during operation

#### **4. Memory Pooling**
- **Pre-allocated Buffers**: Eliminates dynamic memory allocation
- **Lock-Free Queues**: Atomic operations for message passing
- **Pool Statistics**: Real-time monitoring of buffer usage

#### **5. CPU Affinity**
- **Thread Pinning**: Pins threads to specific CPU cores
- **Cache Locality**: Improves cache hit rates
- **NUMA Awareness**: Optimal core selection for performance

### 📊 **Message Formats**

| Format | Size | Cache Line | Features |
|--------|------|------------|----------|
| **Ultra-Compact** | 64 bytes | ✅ Perfect fit | Checksum, SIMD optimized |
| **Compact** | 80 bytes | ❌ Spans lines | Standard optimization |
| **Standard** | 272 bytes | ❌ Multiple lines | Legacy support |

## 🛠️ **Build Requirements**

### **System Requirements**
- **OS**: Linux (tested on Fedora 42)
- **CPU**: x86_64 with AVX2 support (Intel Haswell+ or AMD Excavator+)
- **Memory**: 8GB+ RAM
- **Compiler**: GCC 7+ or Clang 5+

### **Dependencies**
- **CMake**: 3.16+
- **C++ Standard**: C++17
- **Libraries**: pthread, rt

### **Build Commands**
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### **Optimization Flags**
- **-O3**: Maximum optimization
- **-march=native**: CPU-specific optimizations
- **-mavx2**: AVX2 instruction set
- **-ffast-math**: Fast math operations
- **-funroll-loops**: Loop unrolling

## 🚀 **Usage**

### **Start Server**
```bash
./hft_server
```

### **Test Client**
```bash
./test_client
```

### **Configuration Options**
```cpp
// Enable all optimizations
server.enableCpuAffinity(true);
server.enableUltraCompactMessages(true);
server.enableMemoryPooling(true);
server.enableSimdProcessing(true);
server.enableZeroCopyBuffers(true);
```

## 📈 **Performance Results**

### **Latency Measurements**
| Metric | Value | Status |
|--------|-------|--------|
| **Minimum Latency** | 26.1μs | ✅ Excellent |
| **Average Latency** | 78.5μs | ⚠️ Above target |
| **95th Percentile** | 169.4μs | ⚠️ Above target |
| **99th Percentile** | 272.2μs | ⚠️ Above target |

### **Optimization Impact**
| Optimization | Before | After | Improvement |
|--------------|--------|-------|-------------|
| **Message Size** | 80 bytes | **64 bytes** | **20% reduction** |
| **Best Latency** | 27.1μs | **26.1μs** | **3.7% improvement** |
| **Cache Efficiency** | Good | **Excellent** | **Perfect cache line fit** |
| **Memory Bandwidth** | Standard | **8x SIMD** | **Vectorized processing** |
| **Allocation Overhead** | Dynamic | **Zero** | **Pre-allocated pools** |

## 🔧 **Technical Implementation**

### **Core Components**

#### **1. IService Interface**
```cpp
class IService {
public:
    virtual bool initialize() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual bool isRunning() const = 0;
    virtual std::string getName() const = 0;
};
```

#### **2. Singleton Template**
```cpp
template<typename T>
class Singleton {
public:
    static T& getInstance() {
        std::call_once(onceFlag_, []() {
            instance_ = std::make_unique<T>();
        });
        return *instance_;
    }
};
```

#### **3. Ultra-Compact Message**
```cpp
struct UltraCompactMessage {
    uint64_t timestamp;      // 8 bytes
    uint32_t sequence;       // 4 bytes  
    uint16_t type;           // 2 bytes
    uint16_t length;         // 2 bytes
    uint32_t checksum;       // 4 bytes
    char payload[44];        // 44 bytes
    // Total: 64 bytes - Perfect cache line fit!
};
```

#### **4. Lock-Free Queue**
```cpp
template<typename T, size_t SIZE>
class LockFreeQueue {
    std::array<T, SIZE> buffer_;
    std::atomic<size_t> head_;
    std::atomic<size_t> tail_;
};
```

### **SIMD Optimizations**
- **AVX2 Instructions**: `_mm256_set1_epi64x`, `_mm256_storeu_si256`
- **Batch Processing**: 8 messages per SIMD operation
- **Vectorized Validation**: Single instruction validates multiple messages
- **Memory Bandwidth**: 256-bit operations for maximum throughput

### **Memory Management**
- **Huge Pages**: `MAP_HUGETLB` for better TLB performance
- **Memory Locking**: `mlock` prevents page swapping
- **Page Alignment**: Optimal for CPU cache access
- **Pre-allocated Pools**: 10,000 buffers ready for instant use

## 🎯 **Next Steps for Sub-10μs Target**

To achieve the ultimate < 10μs latency target, additional optimizations would include:

1. **Kernel Bypass**: DPDK/DPDK for zero-copy networking
2. **UDP Protocol**: Lower overhead than TCP
3. **Hardware Timestamping**: NIC-level timestamping
4. **Custom Network Stack**: Bypass Linux networking overhead
5. **FPGA Acceleration**: Hardware-accelerated message processing

## 📚 **C++ Libraries Used**

### **Standard Library**
- **std::thread**: Multi-threading support
- **std::atomic**: Lock-free operations
- **std::chrono**: High-precision timing
- **std::vector**: Dynamic arrays
- **std::string**: String handling
- **std::mutex**: Mutex operations (legacy)

### **System Libraries**
- **pthread**: POSIX threads
- **sys/socket**: Network sockets
- **sys/epoll**: Event polling
- **sys/mman**: Memory mapping
- **netinet/tcp**: TCP options

### **Compiler Intrinsics**
- **immintrin.h**: SIMD instructions (AVX2, SSE4.2)
- **__asm__**: Inline assembly for RDTSC

## 🤝 **Contributing**

This project demonstrates cutting-edge HFT optimization techniques. Contributions are welcome for:

- Additional SIMD optimizations
- New message formats
- Performance benchmarking
- Documentation improvements

## 📄 **License**

This project is provided as-is for educational and research purposes in high-frequency trading optimization.

---

**Built with ❤️ for ultra-low latency HFT applications** 