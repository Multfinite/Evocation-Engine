/* register_types.cpp */

#include "register_types.h"
#include "core/object/class_db.h"

#include "task.hpp"
#include "effect.hpp"
#include "effect_conflict.hpp"
#include "effect_conflict_solver.hpp"
#include "component_lock.hpp"
#include "evocation_engine.hpp"

void initialize_evocation_engine_module(ModuleInitializationLevel p_level)
{
	switch (p_level)
	{
		case MODULE_INITIALIZATION_LEVEL_CORE:
		{
			GDREGISTER_CLASS(Task)
			GDREGISTER_CLASS(Effect)
			GDREGISTER_CLASS(EffectConflict)
			GDREGISTER_CLASS(EffectConflictSolver)
			GDREGISTER_CLASS(ComponentLock)
			GDREGISTER_CLASS(EvocationEngineServer)
		} break;
		case MODULE_INITIALIZATION_LEVEL_SERVERS:
		{
			EvocationEngineServer::static_init();	
		} break;
	}
}

void uninitialize_evocation_engine_module(ModuleInitializationLevel p_level)
{
	switch (p_level)
	{
		case MODULE_INITIALIZATION_LEVEL_SERVERS:
		{
			EvocationEngineServer::static_uninit();
		} break;
	}
}
