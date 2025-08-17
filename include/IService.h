#pragma once

#include <string>

namespace hft {

/**
 * @brief Service interface for HFT components
 */
class IService {
public:
    virtual ~IService() = default;
    
    virtual bool initialize() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual bool isRunning() const = 0;
    virtual std::string getName() const = 0;
};

} // namespace hft 