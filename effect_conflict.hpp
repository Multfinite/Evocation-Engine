#ifndef EVOCATION_ENGINE_EFFECT_CONFLICT_HPP
#define EVOCATION_ENGINE_EFFECT_CONFLICT_HPP

#include "core/object/ref_counted.h"
#include "core/variant/variant.h"
#include "scene/main/node.h"

#include "3rd/concurrentqueue.h"
#include "effect.hpp"

/*!
 * @author mulfinite
 * @brief Может быть так, что эффекты противоречат друг другу или оказывают комуллятивный эффект. Для разрешения таких конфликтов вводиться разрешатель конфликтов EffectConflictSolver и класс конфликта EffectConflict. Конфликт аггрегирует все эффекты, что вошли в конфликт. Отслеживание конфликта производится при регистрации эффекта в системе  из задачи. Это операция защищена мьютексом. Разрешатель конфликтов наследуем (в т.ч. из gdscript). Каждый разрешатель конфликта имеет приоритет его вызова по сравнению со остальными, а так же два метода: can_resolve и resolve. Разрешатель конфликтов не имеет состояния и является синглтоном и регистрируется в классе движка при инициализации. Класс конфликта так же доступен из gdscript.
*/
class EffectConflict : public RefCounted
{
	GDCLASS(EffectConflict, RefCounted);
public:
	friend class Effect;
	friend class ConflictJob;
protected:
	static void _bind_methods();

	TypedArray<Ref<Effect>> _effects;
public:	
	TypedArray<Ref<Effect>> get_effects() { return _effects; }
	void set_effects(TypedArray<Ref<Effect>> value) { _effects = value; };
};

#endif // EVOCATION_ENGINE_EFFECT_CONFLICT_HPP
