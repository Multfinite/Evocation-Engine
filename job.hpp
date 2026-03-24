#ifndef EVOCATION_ENGINE_JOB_HPP
#define EVOCATION_ENGINE_JOB_HPP

struct IJob
{
    virtual ~IJob() = default;
    virtual void operator()()
    {
        ERR_FAIL_MSG("IJob::operator() must be implemented!");
    };
};

#endif EVOCATION_ENGINE_JOB_HPP