#include "effect.hpp"
#include "effect_conflict.hpp"
#include "component_lock.hpp"
#include "evocation_engine.hpp"

StringName Effect::Successed;
StringName Effect::Suppressed;
StringName Effect::Merged;
StringName Effect::Accomulated;
StringName Effect::ConflictUnresolved;

void Effect::_bind_methods()
{
	BIND_ENUM_CONSTANT(EFFECT_STATUS_MISSING_COMPONENT);
	BIND_ENUM_CONSTANT(EFFECT_STATUS_UNRESOLVED_CONFLICT);
	BIND_ENUM_CONSTANT(EFFECT_STATUS_ABSTRACT);
	BIND_ENUM_CONSTANT(EFFECT_STATUS_SUCCESS);
	BIND_ENUM_CONSTANT(EFFECT_STATUS_SUPPRESSED);
	BIND_ENUM_CONSTANT(EFFECT_STATUS_MERGED);
	BIND_ENUM_CONSTANT(EFFECT_STATUS_ACCOMULATED);
	
	BIND_GETSET(conflict, Effect, Variant::OBJECT);
	BIND_GETSET(merged_into, Effect, Variant::OBJECT);
	BIND_GETSET(suppressed_by, Effect, Variant::OBJECT);
	BIND_GETSET(accomulated_into, Effect, Variant::OBJECT);
	BIND_GETSET(target_id, Effect, Variant::INT);
	BIND_GETSET(priority, Effect, Variant::INT);
	BIND_GETSET(unhandled, Effect, Variant::BOOL);

	GDVIRTUAL_BIND(_register_instance);
	ClassDB::bind_method(D_METHOD(nameof(register_instance)), &Effect::register_instance);
	
	GDVIRTUAL_BIND(_realize, "dt");
	ClassDB::bind_method(D_METHOD(nameof(realize), "dt"), &Effect::realize);

	Successed = SNAME("successed");
	Suppressed = SNAME("suppressed");
	Merged = SNAME("merged");
	Accomulated = SNAME("accomulated");
	ConflictUnresolved = SNAME("conflict_unresolved");

	ADD_SIGNAL(MethodInfo(Successed, PropertyInfo(Variant::OBJECT, "this")));
	ADD_SIGNAL(MethodInfo(Suppressed, PropertyInfo(Variant::OBJECT, "this")));
	ADD_SIGNAL(MethodInfo(Merged, PropertyInfo(Variant::OBJECT, "this")));
	ADD_SIGNAL(MethodInfo(Accomulated, PropertyInfo(Variant::OBJECT, "this")));
	ADD_SIGNAL(MethodInfo(ConflictUnresolved, PropertyInfo(Variant::OBJECT, "this")));

	ClassDB::bind_static_method(nameof(Effect), D_METHOD(nameof(__register_independent), "effect"), &Effect::__register_independent);
	//ClassDB::bind_static_method(nameof(Effect), D_METHOD(nameof(__register_conflictable)), &Effect::__register_conflictable);
	//ClassDB::bind_static_method(nameof(Effect), D_METHOD(nameof(__register_accomulatable)), &Effect::__register_accomulatable);	
	//ClassDB::bind_static_method(nameof(Effect), D_METHOD(nameof(__accomulate)), &Effect::__accomulate);
}

int Effect::register_instance()
{
	GDVIRTUAL0R_INVOKE_OVERRIDEN(_register_instance, int);
}

void Effect::realize(float dt)
{
	GDVIRTUALN_INVOKE_OVERRIDEN(_realize, dt);
}

Ref<EffectConflict> Effect::get_conflict() { return _conflict; }
void Effect::set_conflict(Ref<EffectConflict> value) { _conflict = value; }

Ref<Effect> Effect::get_merged_into() { return _merged_into; }
void Effect::set_merged_into(Ref<Effect> value) { _merged_into = value; }

Ref<Effect> Effect::get_suppressed_by() { return _suppressed_by; }
void Effect::set_suppressed_by(Ref<Effect> value) { _suppressed_by = value; }

Ref<Effect> Effect::get_accomulated_into() { return _accomulated_into; }
void Effect::set_accomulated_into(Ref<Effect> value) { _accomulated_into = value; }

int Effect::get_target_id() { return _target_id; }
void Effect::set_target_id(int value) { _target_id = value; }

int Effect::get_priority() { return _priority; }
void Effect::set_priority(int value) { _priority = value; }

bool Effect::get_unhandled() { return _unhandled; }
void Effect::set_unhandled(bool value) { _unhandled = value; }

int Effect::__register_independent(Ref<Effect> effect)
{
	auto& engine = *EvocationEngineServer::get_singleton();
	Ref<ComponentLock> component = engine.find_component(effect->_target_id);
	if(component.is_null())
		return EffectStatus::EFFECT_STATUS_MISSING_COMPONENT;
	if(engine.push_effect(effect))
		return EffectStatus::EFFECT_STATUS_SUCCESS;
	else return EffectStatus::EFFECT_STATUS_QUEUE_PUSH_FAILED;
}
/*
EffectStatus Effect::__register_conflictable(Ref<Effect> effect, Ref<EffectStatic> s, Ref<ComponentLock> lock)
{
	auto shared = effect->get_shared();
	auto current = shared->get_effect(lock);
	if (!current.is_null())
	{
		if (current->_priority > effect->_priority)
		{
			effect->_suppressed_by = current;
			return EffectStatus::EFFECT_STATUS_SUPPRESSED;
		}
		else if (current->_priority < effect->_priority)
		{
			shared->unregister_effect(current);
			current->_suppressed_by = effect;
			current->emit_signal(Effect::Suppressed, current);
		}
		else
		{
			shared->unregister_effect(current);
			Ref<EffectConflict> conflict; conflict.instantiate();
			conflict->_effects.append(current);
			conflict->_effects.append(effect);
			for (int i = 0; i < conflict->_effects.size(); i++)
			{
				Ref<Effect> e = conflict->_effects.get(i);
				e->_conflict = conflict;
			}
			shared->set_effect(lock, nullptr);
			shared->register_conflict(conflict);
			return EffectStatus::EFFECT_STATUS_UNRESOLVED_CONFLICT;
		}
	}
	shared->set_effect(lock, effect);
	shared->register_effect(effect);
	return EffectStatus::EFFECT_STATUS_SUCCESS;
}

EffectStatus Effect::__register_accomulatable(Ref<Effect> effect, Ref<EffectStatic> s, Ref<ComponentLock> lock)
{
	auto shared = effect->get_shared();
	auto current = shared->get_effect(lock);
	if (current.is_null())
	{
		shared->set_effect(lock, effect);
		shared->register_effect(effect);
		return EffectStatus::EFFECT_STATUS_SUCCESS;
	}
	TypedArray<Ref<Effect>> effects;
	effects.append(effect);
	__accomulate(current, effects);
	effect->emit_signal(Accomulated, effect);
	return EffectStatus::EFFECT_STATUS_ACCOMULATED;
}
Ref<Effect> Effect::__accomulate(Ref<Effect> into, TypedArray<Ref<Effect>>& effects)
{
	ERR_FAIL_NULL_V_MSG(into, nullptr, "into was NULL");

	for (int i = 0; i < effects.size(); i++)
	{
		Ref<Effect> e = effects.get(i);
		Variant src;

		e->_accomulated_into = into;
		switch (e->_source.get_type())
		{
			case (Variant::Type::NIL):
				continue;
			case (Variant::Type::ARRAY):
				src = e->_source;
				break;
			default:
				src = Array();
				((Array &) src).append(e->_source);
				break;
		}
		switch (into->_source.get_type())
		{
			case (Variant::Type::NIL):
				into->_source = src;
				break;
			case (Variant::Type::ARRAY):
				((Array& )into->_source).assign(((Array&) src));
				break;
			default:
				((Array &)src).append(into->_source);
				into->_source = src;
				break;
		}
		return into;
	}
}
*/