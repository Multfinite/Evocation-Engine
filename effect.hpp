#ifndef EVOCATION_ENGINE_EFFECT_HPP
#define EVOCATION_ENGINE_EFFECT_HPP

#include "core/object/ref_counted.h"
#include "core/variant/variant.h"
#include "scene/main/node.h"
#include "macro.hpp"

class EffectConflict;
class ComponentLock;

enum EffectStatus : int
{
	/* CRITICAL ISSUES */

	  EFFECT_STATUS_QUEUE_PUSH_FAILED = -4
	, EFFECT_STATUS_MISSING_COMPONENT = -3
	, EFFECT_STATUS_UNRESOLVED_CONFLICT = -2
	, EFFECT_STATUS_ABSTRACT = -1

	/* COMMON CODES */

	, EFFECT_STATUS_SUCCESS = 0
	, EFFECT_STATUS_SUPPRESSED = 1
	, EFFECT_STATUS_MERGED = 2
	, EFFECT_STATUS_ACCOMULATED = 3
};

VARIANT_ENUM_CAST(EffectStatus);

/*!
* @author multfinite
* @brief Есть класс эффекта (Effect). Эффект это нечто, что изменяет состояние игрового мира, воздействуя на компоненты - т.е. у эффекта всегда есть цель. Эффект существует только между кадрами.  Все эффекты инвариантны (независимы между собой), что позволяет их обрабатывать в разных потоках. Эффекты должны иметь возможность наследоваться из gdscript. Эффект может порождать другие эффекты или задачи, но тогда они откладываются на следующий кадр.
*/
class Effect : public RefCounted
{
	GDCLASS(Effect, RefCounted);
protected:
	static void _bind_methods();
	/*!
	 * @brief Current conflict. Present if not null.
	 */
	Ref<EffectConflict> _conflict;
	/*!
	 * @brief This effect merged into other. Present if not null.
	 */
	Ref<Effect> _merged_into;
	/*!
	 * @brief This effect suppressed by other effect. Present if not null.
	 */
	Ref<Effect> _suppressed_by;
	/*!
	 * @brief This effect accomulated into other effect. Present if not null.
	 */
	Ref<Effect> _accomulated_into;
	/*!
	* @brief Which ComponentLock's is target?
	*/
	int _target_id;
	/*!
	 * @brief Is it unhandled by effectEngine at current iteration?
	 */
	int _priority = 0;
	/*!
	 * @brief Is it unhandled by effectEngine at current iteration?
	 */
	bool _unhandled = true;
public:
	Ref<EffectConflict> get_conflict();
	void set_conflict(Ref<EffectConflict> value);

	Ref<Effect> get_merged_into();
	void set_merged_into(Ref<Effect> value);

	Ref<Effect> get_suppressed_by();
	void set_suppressed_by(Ref<Effect> value);

	Ref<Effect> get_accomulated_into();
	void set_accomulated_into(Ref<Effect> value);

	int get_target_id();
	void set_target_id(int value);

	int get_priority();
	void set_priority(int value);

	bool get_unhandled();
	void set_unhandled(bool value);
public:
	/*
	* @brief signal successed(this : Effect);
	*/
	static StringName Successed;
	/*
	 * @brief signal suppressed(this : Effect);
	 */
	static StringName Suppressed;
	/*
	 * @brief signal merged(this : Effect);
	 */
	static StringName Merged;
	/*
	 * @brief signal accomulated(this : Effect);
	 */
	static StringName Accomulated;
	/*
	 * @brief signal conflict_unresolved(this : Effect);
	 */
	static StringName ConflictUnresolved;
	
	/*!
	* @brief Register this effect into effect queue.
	* @return EvocationStatus - see enum
	*/
	virtual int register_instance();
	GDVIRTUAL0R(int, _register_instance);
	/*!
	* @brief Apply effect changes into world. NOTE: MUST EMIT SUCCESSED SIGNAL.
	*/
	virtual void realize(float dt);
	GDVIRTUAL1C(_realize, float);

	/* DEFAULT IMPLEMENTATIONS */
	/*!
	* @brief Use, when effect conflict-free.
	*/
	static int __register_independent(Ref<Effect> effect);
	/*!
	* @brief Use, when only one effect should be left on object
	*/
	//static EffectStatus __register_conflictable(Ref<Effect> effect, Ref<ComponentLock> lock);
	/*!
	* @brief Use, when effect effects is accomulatable
	*/
	//static EffectStatus __register_accomulatable(Ref<Effect> effect, Ref<EffectStatic> s, Ref<ComponentLock> lock);
	//static Ref<Effect> __accomulate(Ref<Effect> into, TypedArray<Ref<Effect>>& effects);
};

#endif // EVOCATION_ENGINE_EFFECT_HPP