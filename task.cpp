#include "task.hpp"
#include "evocation_engine.hpp"

void Task::_bind_methods()
{
    GDVIRTUAL_BIND(_register_instance)
    ClassDB::bind_method(D_METHOD(nameof(register_instance)), &Task::register_instance);
    
    GDVIRTUAL_BIND(_execute, "dt")
    ClassDB::bind_method(D_METHOD(nameof(execute), "dt"), &Task::execute);
}

bool Task::register_instance()
{
    bool r;
    if (!GDVIRTUAL_CALL(_register_instance, r))
    {
        EvocationEngineServer::get_singleton()->push_task(this);        
        return true;
    }
    return r;
}

bool Task::execute(float dt)
{
    GDVIRTUALNR_INVOKE_OVERRIDEN(_execute, bool, dt)
}
