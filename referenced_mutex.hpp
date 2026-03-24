#ifndef EVOCATION_ENGINE_REFERENCED_MUTEX
#define EVOCATION_ENGINE_REFERENCED_MUTEX

#include "core/object/ref_counted.h"
#include "macro.hpp"

class ReferencedMutex : public RefCounted
{
	GDCLASS(ReferencedMutex, RefCounted);
protected:
	static void _bind_methods();

	Mutex _mutex;
public:	
	bool try_lock();
	void lock();
	void unlock();
};

#endif // EVOCATION_ENGINE_REFERENCED_MUTEX