#include "evocation_engine.hpp"
#include "component_lock.hpp"
#include "effect_conflict_solver.hpp"

#include "core/object/worker_thread_pool.h"

#include <sstream>

EvocationEngineServer* EvocationEngineServer::Instance = nullptr;

void EvocationEngineServer::_bind_methods()
{
	ClassDB::bind_static_method(nameof(EvocationEngineServer), D_METHOD("get_singleton"), &EvocationEngineServer::get_singleton);

	BIND_GETSET_METHODS(worker_count, EvocationEngineServer)//, Variant::Type::INT)
	
	ClassDB::bind_method(D_METHOD(nameof(get_delta_time)), &EvocationEngineServer::get_delta_time);
	ClassDB::bind_method(D_METHOD(nameof(physics_process), "dt"), &EvocationEngineServer::physics_process);
	ClassDB::bind_method(D_METHOD(nameof(find_component), "id"), &EvocationEngineServer::find_component);
	ClassDB::bind_method(D_METHOD(nameof(push_effect), "effect"), &EvocationEngineServer::push_effect);
	ClassDB::bind_method(D_METHOD(nameof(push_task), "task"), &EvocationEngineServer::push_task);
	ClassDB::bind_method(D_METHOD(nameof(push_component), "component"), &EvocationEngineServer::push_component);
	ClassDB::bind_method(D_METHOD(nameof(init_component), "component"), &EvocationEngineServer::init_component);

	//ClassDB::bind_method(D_METHOD(nameof(get_user_input) "peer_id"), &EvocationEngineServer::get_user_input);
	ClassDB::bind_method(D_METHOD(nameof(set_user_input) "peer_id", "value"), &EvocationEngineServer::set_user_input);
}

EvocationEngineServer* EvocationEngineServer::get_singleton()
{
	return Instance;
}

EvocationEngineServer::EvocationEngineServer()
{
	_present = &_first;
	_future = &_second;
	_effectsInFuture = false;
	_tasksInFuture = false;
}

Ref<ComponentLock> EvocationEngineServer::find_component(int id)
{
	_present->ComponentsMutex.lock();

	auto it = _present->Components.find(id);
	auto component = it != _present->Components.end() ? it->second : nullptr;

	_present->ComponentsMutex.unlock();

	return component;
}
EffectStatus EvocationEngineServer::push_effect(Ref<Effect> effect)
{
	auto it = _present->Components.find(effect->get_target_id());
	if(it == _present->Components.end())
		return EffectStatus::EFFECT_STATUS_MISSING_COMPONENT;
	
	Ref<ComponentLock> component = it->second;
	(_effectsInFuture ? component->_future : component->_present)->Effects.enqueue(effect);
	return EffectStatus::EFFECT_STATUS_SUCCESS;
}

void EvocationEngineServer::push_task(Ref<Task> task)
{
	(_tasksInFuture ? _future : _present)->Tasks.enqueue(task);
}

void EvocationEngineServer::push_component(Ref<ComponentLock> component)
{
	_future->ComponentsMutex.lock();

	auto const id = _componentIdGenerator++;
	_future->Components[id] = component;
	component->_id = id;

	_future->ComponentsMutex.unlock();
}

void EvocationEngineServer::init_component(Ref<ComponentLock> component)
{
	_present->ComponentsMutex.lock();
	
	auto const id = _componentIdGenerator++;
	_present->Components[id] = component;
	component->_id = id;

	_present->ComponentsMutex.unlock();
}

void UserInputJob::operator()()
{
	auto& engine = *EvocationEngineServer::get_singleton();
	for(auto& p : engine._present->UserInputs)
	{
		if(p.second->Mutex.try_lock())
		{
			if(!p.second->Handled)
			{
				p.second->Handled = true;
				p.second->Value->handle(p.first);
				engine._future->UserInputs[p.first] = p.second;
			}
			p.second->Mutex.unlock();
		}
	}
}

void TaskJob::operator()()
{
	auto& engine = *EvocationEngineServer::get_singleton();
	auto& tasks = engine._present->Tasks;

	Ref<Task> task;
	while(tasks.try_dequeue(task))
	{
		if(task->execute(engine._deltaTime))		
			engine._future->Tasks.enqueue(task);
	}
}

void ConflictJob::operator()()
{
	auto& engine = *EvocationEngineServer::get_singleton();
	auto& components = engine._componentsQueue;
	Ref<ComponentLock> component;
	while(components.try_dequeue(component))
	{
		TypedArray<Ref<Effect>> effects; Ref<Effect> eBuf;
		while(component->_present->Effects.try_dequeue(eBuf))
			effects.push_back(eBuf);

		for(auto solver : EffectConflictSolver::Instances)
		{
			auto conflicts = solver->detect_conflicts(effects);
			for(Ref<EffectConflict> conflict : conflicts)
			{
				for(Ref<Effect> effect : conflict->_effects)
					effects.erase(effect);
				
				auto newEffects = solver->resolve(conflict);
				for(Ref<Effect> effect : newEffects)
					effects.push_back(effect);
			}
		}
		
		for(Ref<Effect> effect : effects)
			component->_present->Effects.enqueue(effect);
	}
}

void EffectJob::operator()()
{
	auto& engine = *EvocationEngineServer::get_singleton();
	auto& components = engine._componentsQueue;
	Ref<ComponentLock> component;
	while(components.try_dequeue(component))
	{
		Ref<Effect> effect;
		while(component->_present->Effects.try_dequeue(effect))
			effect->realize(engine._deltaTime);
	}
}

void EvocationEngineServer::physics_process(float dt)
{
	// present frame must be locked
	_present->UserInputsMutex.lock();

	// update count of workers
	_workerCountMutex.lock();
	if(_requiredThreads > _pool.Workers.size())
	{
		{
			std::stringstream ss; ss << "[" << std::this_thread::get_id() << "] " << "EvocationEngineServer::physics_process -- change thread count: " << _pool.Workers.size() << " -> " << _requiredThreads << "\n";
			print_verbose(ss.str().c_str());
		}
		for(size_t i = _pool.Workers.size(); i < _requiredThreads; ++i)
		{
			_pool.create_worker();
			_userInputJobs.emplace_back();
			_taskJobs.emplace_back();
			_conflictJobs.emplace_back();
		}
	}
	else if(_requiredThreads < _pool.Workers.size())
	{
		{
			std::stringstream ss; ss << "[" << std::this_thread::get_id() << "] " << "EvocationEngineServer::physics_process -- change thread count: " << _pool.Workers.size() << " -> " << _requiredThreads << "\n";
			print_verbose(ss.str().c_str());
		}
		while(_requiredThreads < _pool.Workers.size())
		{
			auto& w = *_pool.Workers.begin();
			w->shutdown();
			w->join();			
			_pool.Workers.erase(_pool.Workers.begin());

			_userInputJobs.erase(_userInputJobs.begin());
			_taskJobs.erase(_taskJobs.begin());
			_conflictJobs.erase(_conflictJobs.begin());
		}
	}
	_workerCountMutex.unlock();

	// take new delta time	
	_deltaTime = dt;

	// control flag for push_effect
	_effectsInFuture = false;
	_tasksInFuture = false;

	// Process input. Future input must be locked too.
	_future->UserInputsMutex.lock();

	for(IJob& j : _userInputJobs) _jobBuffer.enqueue(&j);
	_pool.set_queue(&_jobBuffer);	
	_pool.wait_all();

	_future->UserInputsMutex.unlock();

	// 
	_tasksInFuture = true;

	// Process tasks
;
	for(IJob& j : _taskJobs) _jobBuffer.enqueue(&j);
	_pool.set_queue(&_jobBuffer);	
	_pool.wait_all();

	// After task any push_effect must be in the future frame
	_effectsInFuture = true;

	// Find & solve conflicts

	for(auto& p : _present->Components) _componentsQueue.enqueue(p.second);
	for(IJob& j : _conflictJobs) _jobBuffer.enqueue(&j);
	_pool.set_queue(&_jobBuffer);	
	_pool.wait_all();
	// Apply effects in main thread. Effects calls RPC's to sync.

	for(auto& p : _present->Components) _componentsQueue.enqueue(p.second);
	_effectJob();

	// Swap frame state
	_future->UserInputsMutex.lock();

	std::swap(_present, _future);
	for(auto& p : _present->Components)
	{
		std::swap(p.second->_present, p.second->_future);
	}

	// remove component if it's gone
	for (auto it = _present->Components.begin(); it != _present->Components.end();)
	{
		if(it->second->_isGone)
		{
			it->second->unregister_instance();
			it = _present->Components.erase(it);
		}
		else ++it;
	}

	_future->UserInputsMutex.unlock();
	_present->UserInputsMutex.unlock();
}

int EvocationEngineServer::get_worker_count()
{
	return _requiredThreads;
}
void EvocationEngineServer::set_worker_count(int value)
{
	_workerCountMutex.lock();
	_requiredThreads = value > 0 ? value : 1;
	_workerCountMutex.unlock();
}

void EvocationEngineServer::set_user_input(int peer_id, Ref<UserInput> value)
{
	if(_present->UserInputsMutex.try_lock())
	{
		auto& e = _present->UserInputs[peer_id];
		if(!e) e = std::make_shared<user_input_entry>();

		e->Value = value;
		e->Handled = false;

		_present->UserInputsMutex.unlock();
	}
	else
	{
		_future->UserInputsMutex.lock();

		auto& e = _future->UserInputs[peer_id];
		if(!e) e = std::make_shared<user_input_entry>();

		e->Value = value;
		e->Handled = false;

		_future->UserInputsMutex.unlock();
	}
}