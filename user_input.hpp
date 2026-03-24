#ifndef EVOCATION_ENGINE_USER_INPUT_HPP
#define EVOCATION_ENGINE_USER_INPUT_HPP

#include "core/object/ref_counted.h"
#include "core/variant/variant.h"
#include "scene/main/node.h"
#include "macro.hpp"

class UserInput : public RefCounted
{
	GDCLASS(UserInput, RefCounted);
protected:
	static void _bind_methods();
public:
	virtual void handle(int peer_id);
	GDVIRTUAL1(_handle, int);

	virtual Variant serialize();
	GDVIRTUAL0R(Variant, _serialize);

	virtual void deserialize(Variant const& data);
	GDVIRTUAL1(_deserialize, Variant);
};

#endif // EVOCATION_ENGINE_USER_INPUT_HPP