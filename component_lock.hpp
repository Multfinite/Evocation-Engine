#ifndef EVOCATION_ENGINE_COMPONENT_LOCK_HPP
#define EVOCATION_ENGINE_COMPONENT_LOCK_HPP

#include "core/object/gdvirtual.gen.inc"
#include "core/object/ref_counted.h"
#include "core/variant/variant.h"
#include "referenced_mutex.hpp"

#include "3rd/concurrentqueue.h"

#include <map>

class Effect;

/*!
* @author multfinite
* @brief An attachment to GameObject which stores effect information.
*/
class ComponentLock : public RefCounted
{
	GDCLASS(ComponentLock, RefCounted);
public:
	friend class EvocationEngineServer;
	friend class ConflictJob;
	friend class EffectJob;
protected:
	static void _bind_methods();

private:
	int _id;
public:
	int get_id() const { return _id; }
	void set_id(int value) { _id = value; }

private:
	Ref<RefCounted> _object;
public:
	Ref<RefCounted> get_object() { return _object; }
	void set_object(Ref<RefCounted> value) { _object = value; }

private:
	bool _isGone = false;
public:
	bool get_is_gone() { return _isGone; }
	void set_is_gone(bool value) { _isGone = value; }

private:
	Ref<ReferencedMutex> _mutex;
public:
	Ref<ReferencedMutex> mutex();
private:
	struct frame_data_t
	{
		moodycamel::ConcurrentQueue<Ref<Effect>> Effects;

		__forceinline void reset()
		{
			Ref<Effect> buf; while(Effects.try_dequeue(buf)) {}
		}
	} _first, _second, *_present, *_future;

public:
	auto effects_present_size_approx() { return _present->Effects.size_approx(); }

	/*!
	* @brief Register this component into component queue (to future).
	* @return Is register successed?
	*/
	virtual bool register_instance();
	GDVIRTUAL0R(bool, _register_instance);
	/*!
	* @brief Initialize this component into component queue now.
	* @return Is register successed?
	*/
	virtual bool init_instance();
	GDVIRTUAL0R(bool, _init_instance);
	/*!
	* @brief Unregister this component.
	*/
	virtual void unregister_instance();
	GDVIRTUAL0(_unregister_instance);

	ComponentLock();
};


#endif // EVOCATION_ENGINE_COMPONENT_LOCK_HPP