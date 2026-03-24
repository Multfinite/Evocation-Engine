#include "component_lock.hpp"
#include "evocation_engine.hpp"

void ComponentLock::_bind_methods()
{
	ClassDB::bind_method(D_METHOD(nameof(mutex)), &ComponentLock::mutex);

    BIND_GETSET(id, ComponentLock, Variant::INT);
    BIND_GETSET(object, ComponentLock, Variant::OBJECT);
    BIND_GETSET(is_gone, ComponentLock, Variant::BOOL);

    GDVIRTUAL_BIND(_register_instance);
    ClassDB::bind_method(D_METHOD(nameof(register_instance)), &ComponentLock::register_instance);

    GDVIRTUAL_BIND(_init_instance);
    ClassDB::bind_method(D_METHOD(nameof(init_instance)), &ComponentLock::init_instance);
}

Ref<ReferencedMutex> ComponentLock::mutex()
{
    if(_mutex.is_null())
        _mutex.instantiate();
    return _mutex;
}

bool ComponentLock::register_instance()
{
    bool r;
    if (!GDVIRTUAL_CALL(_register_instance, r))
    {
        EvocationEngineServer::get_singleton()->push_component(this);
        return true;
    }
    return r;
}

bool ComponentLock::init_instance()
{
    bool r;
    if (!GDVIRTUAL_CALL(_init_instance, r))
    {
        EvocationEngineServer::get_singleton()->init_component(this);
        return true;
    }
    return r;
}

void ComponentLock::unregister_instance()
{
    GDVIRTUAL_CALL(_unregister_instance);
}

ComponentLock::ComponentLock()
{
	_present = &_first;
	_future = &_second;
}