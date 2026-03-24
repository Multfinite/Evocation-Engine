#include "referenced_mutex.hpp"

void ReferencedMutex::_bind_methods()
{
	ClassDB::bind_method(D_METHOD(nameof(try_lock)), &ReferencedMutex::try_lock);
	ClassDB::bind_method(D_METHOD(nameof(lock)), &ReferencedMutex::lock);
	ClassDB::bind_method(D_METHOD(nameof(unlock)), &ReferencedMutex::unlock);
}

bool ReferencedMutex::try_lock()
{
    return _mutex.try_lock();
}

void ReferencedMutex::lock()
{
    _mutex.lock();
}

void ReferencedMutex::unlock()
{
    _mutex.unlock();
}
