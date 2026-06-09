#pragma once

/// @brief Pool de jobs (enkiTS) para física, animação e culling paralelos.

#include <TaskScheduler.h>
#include <functional>

namespace engine::core::jobs {

class JobSystem {
public:
    JobSystem();
    ~JobSystem();

    void schedule(const std::function<void()>& task);
    void wait();

private:
    enki::TaskScheduler m_scheduler;
};

} // namespace engine::core::jobs
