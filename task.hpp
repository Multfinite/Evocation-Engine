#ifndef EVOCATION_ENGINE_TASK_HPP
#define EVOCATION_ENGINE_TASK_HPP

#include "core/object/ref_counted.h"
#include "core/variant/variant.h"
#include "scene/main/node.h"
#include "macro.hpp"

/*!
* @author mulfinite
* @brief Represent independent (invariant) task which do some logic and as result creates effects.
*/
class Task : public RefCounted
{
    GDCLASS(Task, RefCounted);
protected:
	static void _bind_methods();
public:
	/*!
	* @brief Register this task into task queue.
	* @return Is register successed?
	*/
	virtual bool register_instance();
	GDVIRTUAL0R(bool, _register_instance);
    /*!
    * @brief Process current frame
    * @return bool Is should this task travel to next frame?
    */
    virtual bool execute(float dt);
    GDVIRTUAL1R(bool, _execute, float);
};

#endif // EVOCATION_ENGINE_TASK_HPP
