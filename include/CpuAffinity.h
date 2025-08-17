#pragma once

#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include <vector>
#include <iostream>
#include <thread>

namespace hft {

/**
 * @brief CPU affinity manager for HFT performance optimization
 * Pins threads to specific CPU cores to improve cache locality
 */
class CpuAffinity {
public:
    CpuAffinity() {
        getCpuInfo();
    }
    
    /**
     * @brief Set CPU affinity for current thread
     * @param cpuId CPU core ID to pin to
     * @return true if successful, false otherwise
     */
    static bool setCurrentThreadAffinity(int cpuId) {
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(cpuId, &cpuset);
        
        pthread_t currentThread = pthread_self();
        int result = pthread_setaffinity_np(currentThread, sizeof(cpu_set_t), &cpuset);
        
        if (result == 0) {
            std::cout << "Thread pinned to CPU " << cpuId << std::endl;
            return true;
        } else {
            std::cerr << "Failed to set CPU affinity to " << cpuId << std::endl;
            return false;
        }
    }
    
    /**
     * @brief Set CPU affinity for a specific thread
     * @param thread Reference to the thread
     * @param cpuId CPU core ID to pin to
     * @return true if successful, false otherwise
     */
    static bool setThreadAffinity(std::thread& thread, int cpuId) {
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(cpuId, &cpuset);
        
        int result = pthread_setaffinity_np(thread.native_handle(), sizeof(cpu_set_t), &cpuset);
        
        if (result == 0) {
            std::cout << "Thread pinned to CPU " << cpuId << std::endl;
            return true;
        } else {
            std::cerr << "Failed to set CPU affinity to " << cpuId << std::endl;
            return false;
        }
    }
    
    /**
     * @brief Get number of available CPU cores
     * @return number of CPU cores
     */
    int getCpuCount() const {
        return cpuCount_;
    }
    
    /**
     * @brief Get CPU core IDs for optimal HFT performance
     * @return vector of CPU core IDs
     */
    std::vector<int> getOptimalCpuCores() const {
        std::vector<int> cores;
        
        // For HFT, prefer cores on the same NUMA node
        // Start with even-numbered cores for better cache distribution
        for (int i = 0; i < cpuCount_; i += 2) {
            cores.push_back(i);
        }
        
        return cores;
    }
    
    /**
     * @brief Set optimal CPU affinity for HFT server
     * @param serverThread Server thread to pin
     * @param clientThreads Vector of client threads to pin
     */
    void setOptimalAffinity(std::thread& serverThread, std::vector<std::thread>& clientThreads) {
        auto optimalCores = getOptimalCpuCores();
        
        if (optimalCores.size() > 0) {
            // Pin server thread to first optimal core
            setThreadAffinity(serverThread, optimalCores[0]);
            
            // Pin client threads to remaining optimal cores
            for (size_t i = 0; i < clientThreads.size() && i + 1 < optimalCores.size(); ++i) {
                setThreadAffinity(clientThreads[i], optimalCores[i + 1]);
            }
        }
    }
    
    /**
     * @brief Print CPU topology information
     */
    void printCpuInfo() const {
        std::cout << "CPU Information:" << std::endl;
        std::cout << "  Total Cores: " << cpuCount_ << std::endl;
        std::cout << "  Optimal Cores: ";
        auto optimalCores = getOptimalCpuCores();
        for (int core : optimalCores) {
            std::cout << core << " ";
        }
        std::cout << std::endl;
    }

private:
    void getCpuInfo() {
        cpuCount_ = sysconf(_SC_NPROCESSORS_ONLN);
    }
    
    int cpuCount_;
};

} // namespace hft 