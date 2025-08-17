#pragma once

#include <memory>
#include <mutex>

namespace hft {

/**
 * @brief Thread-safe singleton template
 */
template<typename T>
class Singleton {
public:
    static T& getInstance() {
        std::call_once(onceFlag_, []() {
            instance_ = std::make_unique<T>();
        });
        return *instance_;
    }
    
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
    
protected:
    Singleton() = default;
    virtual ~Singleton() = default;
    
private:
    static std::unique_ptr<T> instance_;
    static std::once_flag onceFlag_;
};

template<typename T>
std::unique_ptr<T> Singleton<T>::instance_ = nullptr;

template<typename T>
std::once_flag Singleton<T>::onceFlag_;

} // namespace hft 