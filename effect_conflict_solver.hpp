#ifndef EVOCATION_ENGINE_EFFECT_CONFLICT_SOLVER_HPP
#define EVOCATION_ENGINE_EFFECT_CONFLICT_SOLVER_HPP

#include "core/object/ref_counted.h"
#include "core/variant/variant.h"
#include "scene/main/node.h"
#include "macro.hpp"

#include <list>
#include "effect.hpp"
#include "effect_conflict.hpp"

/*!
 * @author mulfinite
 * @brief Conflict solver interface. Hightly recommended to keep solver stateless.
 */
class EffectConflictSolver : public RefCounted
{
	GDCLASS(EffectConflictSolver, RefCounted);
protected:
	static void _bind_methods();
public:
	static std::list<Ref<EffectConflictSolver>> Instances;
	void register_instance();

	virtual int priority();
	GDVIRTUAL0R(int, _priority);

	virtual TypedArray<Ref<EffectConflict>> detect_conflicts(TypedArray<Ref<Effect>> effects);
	GDVIRTUAL1R(TypedArray<Ref<EffectConflict>>, _detect_conflicts, TypedArray<Ref<Effect>>);

	virtual TypedArray<Ref<Effect>> resolve(Ref<EffectConflict> conflict);
	GDVIRTUAL1R(TypedArray<Ref<Effect>>, _resolve, Ref<EffectConflict>);
};

#endif // EVOCATION_ENGINE_EFFECT_CONFLICT_SOLVER_HPP