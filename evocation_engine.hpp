#ifndef EVOCATION_ENGINE_EVOCATION_ENGINE_HPP
#define EVOCATION_ENGINE_EVOCATION_ENGINE_HPP

#include "task.hpp"
#include "effect.hpp"
#include "user_input.hpp"
#include "effect_conflict.hpp"
#include "thread_pool.hpp"
#include "3rd/concurrentqueue.h"

#include <map>

class UserInputJob : public IJob
{
public:
	void operator()() override;
};

class TaskJob : public IJob
{
public:
	void operator()() override;
};

class ConflictJob : public IJob
{
public:
	void operator()() override;
};

class EffectJob : public IJob
{
public:
	void operator()() override;
};

/*!
 * @author multfinite
 * @brief A event processor node. Incapsulates algorithm for event handling.
 */
class EvocationEngineServer : public Object
{
	GDCLASS(EvocationEngineServer, Object);
public:
	friend class UserInputJob;
	friend class TaskJob;
	friend class ConflictJob;
	friend class EffectJob;
	friend class ComponentLock;
protected:
	static EvocationEngineServer* Instance;	

	static void _bind_methods();

	Mutex _componentsMutex;
	int _componentIdGenerator = 0;
	float _deltaTime;

	size_t _requiredThreads = 1;
	std::list<UserInputJob> _userInputJobs;
	std::list<TaskJob> _taskJobs;
	std::list<ConflictJob> _conflictJobs;
	EffectJob _effectJob;

	moodycamel::ConcurrentQueue<IJob*> _jobBuffer;
	moodycamel::ConcurrentQueue<Ref<ComponentLock>> _componentsQueue;
protected:
	Mutex _workerCountMutex;
	ThreadPool _pool;
	bool _effectsInFuture;
	bool _tasksInFuture;

	struct user_input_entry
	{
		Ref<UserInput> Value;
		Mutex Mutex;
		bool Handled;
	};

	struct frame_state_t
	{
		Mutex UserInputsMutex, ComponentsMutex;
		
		std::map<int /* peer_id */, std::shared_ptr<user_input_entry>> UserInputs;	
		std::map<int /*id*/, Ref<ComponentLock>> Components;
		
		moodycamel::ConcurrentQueue<Ref<Task>> Tasks;

		__forceinline void reset()
		{
			UserInputs.clear();
			Components.clear(); // хуйня! надо хранить список отдельно и иметь состояние у лока на каждый кадр. И отдельно знать, когда он появился.
			Ref<Task> buf; while(Tasks.try_dequeue(buf)) {}
		}
	} _first, _second, *_present { nullptr }, *_future { nullptr };
public:
	static EvocationEngineServer* get_singleton();
	static void static_init()
	{
		if(!Instance)
		{
			Instance = memnew(EvocationEngineServer);
			Engine::get_singleton()->add_singleton(Engine::Singleton("EvocationEngineServer", Instance));
			print_verbose("EvocationEngineServer singleton instantiated.")
		}
	}
	static void static_uninit()
	{
		if(Instance)
		{
			memdelete(Instance);
			Instance = nullptr;
			print_verbose("EvocationEngineServer singleton disposed.")
		}
	}


	float get_delta_time() { return _deltaTime; }

	EvocationEngineServer();

	/*!
	* @brief Find component lock by it's id
	*/
	Ref<ComponentLock> find_component(int id);
	/*!
	* @brief Push effect to queue. Present/Future queue selects due to current processing stage.
	*/
	EffectStatus push_effect(Ref<Effect> effect);
	/*!
	* @brief Push task to queue. Present/Future queue selects due to current processing stage.
	*/
	void push_task(Ref<Task> task);

	void push_component(Ref<ComponentLock> component);
	void init_component(Ref<ComponentLock> component);

	/*!
	* @brief Server-side process.
	*/
	void physics_process(float dt);

	int get_worker_count();
	void set_worker_count(int value);

	//Ref<UserInput> get_user_input(int peer_id);
	void set_user_input(int peer_id, Ref<UserInput> value);
};

#endif // !EVOCATION_ENGINE_EVOCATION_ENGINE_HPP
