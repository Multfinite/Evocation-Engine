#include "effect_conflict_solver.hpp"
#include "effect_conflict.hpp"
#include "effect.hpp"

std::list<Ref<EffectConflictSolver>> EffectConflictSolver::Instances;

void EffectConflictSolver::_bind_methods()
{
    ClassDB::bind_method(D_METHOD(nameof(register_instance)), &EffectConflictSolver::register_instance);

    GDVIRTUAL_BIND(_priority)
    ClassDB::bind_method(D_METHOD(nameof(priority)), &EffectConflictSolver::priority);

    GDVIRTUAL_BIND(_detect_conflicts, "effects")
    ClassDB::bind_method(D_METHOD(nameof(detect_conflicts), "effects"), &EffectConflictSolver::detect_conflicts);
    
    GDVIRTUAL_BIND(_resolve, "conflict")
    ClassDB::bind_method(D_METHOD(nameof(resolve), "conflict"), &EffectConflictSolver::resolve);
}

int EffectConflictSolver::priority()
{
    GDVIRTUAL0R_INVOKE_OVERRIDEN(_priority, int);
}

TypedArray<Ref<EffectConflict>> EffectConflictSolver::detect_conflicts(TypedArray<Ref<Effect>> effects)
{
    GDVIRTUALNR_INVOKE_OVERRIDEN(_detect_conflicts, TypedArray<Ref<EffectConflict>>, effects);
}

TypedArray<Ref<Effect>> EffectConflictSolver::resolve(Ref<EffectConflict> conflict)
{
    GDVIRTUALNR_INVOKE_OVERRIDEN(_resolve, TypedArray<Ref<Effect>>, conflict);
}

void EffectConflictSolver::register_instance()
{
    Instances.push_back(Ref<EffectConflictSolver>(this));
}