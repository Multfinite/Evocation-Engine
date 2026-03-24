#include "user_input.hpp"

void UserInput::_bind_methods()
{
	GDVIRTUAL_BIND(_handle, "peer_id");
	ClassDB::bind_method(D_METHOD(nameof(execute), "peer_id"), &UserInput::handle);

	GDVIRTUAL_BIND(_serialize);
	ClassDB::bind_method(D_METHOD(nameof(serialize)), &UserInput::serialize);
	
	GDVIRTUAL_BIND(_deserialize, "data");
	ClassDB::bind_method(D_METHOD(nameof(deserialize), "data"), &UserInput::deserialize);
}

void UserInput::handle(int peer_id)
{
	GDVIRTUALN_INVOKE_OVERRIDEN(_handle, peer_id);
}

Variant UserInput::serialize()
{
	GDVIRTUAL0R_INVOKE_OVERRIDEN(_serialize, Variant);
}

void UserInput::deserialize(Variant const& data)
{
	GDVIRTUALN_INVOKE_OVERRIDEN(_deserialize, data);
}
