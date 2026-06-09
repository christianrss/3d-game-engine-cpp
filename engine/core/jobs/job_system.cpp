#include "job_system.hpp"

namespace engine::core::jobs {

JobSystem::JobSystem() {
    m_scheduler.Initialize();
}

JobSystem::~JobSystem() {
    wait();
}

void JobSystem::schedule(const std::function<void()>& task) {
    auto* fn = new std::function<void()>(task);
    enki::TaskSet taskSet(1, [fn](enki::TaskSetPartition range, uint32_t threadNum) {
        (void)range;
        (void)threadNum;
        (*fn)();
        delete fn;
    });
    m_scheduler.AddTaskSetToPipe(&taskSet);
    m_scheduler.WaitforTaskSet(&taskSet);
}

void JobSystem::wait() {
    m_scheduler.WaitforAll();
}

} // namespace engine::core::jobs
