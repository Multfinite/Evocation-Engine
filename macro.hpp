#ifndef EVOCATION_ENGINE_MACRO_HPP
#define EVOCATION_ENGINE_MACRO_HPP

#include "core/object/class_db.h"

#define nameof(s) #s

#define concat_(s1, s2) s1##s2
#define concat(s1, s2) concat_(s1, s2)
#define string__(s) #s
#define string_(s) string__(s)

#define GETSET_IMPL(name, class_name, return_type) \
return_type class_name::get_##name() { return _##name; } \
void class_name::set_##name(return_type value) { _##name = value; } \

#define getset(name, class_name, return_type) \
protected:\
	return_type _##name;\
\
public:\
	virtual return_type get_##name();\
	virtual void set_##name(return_type value);\

#define GETSET_DECL(name, class_name, return_type) \
public:\
	virtual return_type get_##name();\
	virtual void set_##name(return_type value);\

#define BIND_GETSET_METHODS(name, class_name) \
    ClassDB::bind_method(D_METHOD(nameof(get_##name)), &class_name::get_##name);\
    ClassDB::bind_method(D_METHOD(nameof(set_##name), "value"), &class_name::set_##name);

#define ADD_GETSET_PROPERTY(name, variant_type) \
    ADD_PROPERTY(PropertyInfo(variant_type, #name), string_(concat(set_, name)), string_(concat(get_, name)));
	
#define BIND_GETSET(name, class_name, variant_type) \
	BIND_GETSET_METHODS(name, class_name) \
	ADD_GETSET_PROPERTY(name, variant_type)

#define GDVIRTUAL0R_INVOKE_OVERRIDEN(m_name, m_type) \
m_type r;                                            \
if (!GDVIRTUAL_CALL(m_name, r))\
{\
	ERR_FAIL_V_MSG(r, vformat("[%s::%s] should be overriden!",\
			get_class_name(),\
			nameof(m_name)\
	));\
}\
return r;\

#define GDVIRTUALNR_INVOKE_OVERRIDEN(m_name, m_type, ...) \
m_type r;                                            \
if (!GDVIRTUAL_CALL(m_name, __VA_ARGS__, r))\
{\
	ERR_FAIL_V_MSG(r, vformat("[%s::%s] should be overriden!",\
			get_class_name(),\
			nameof(m_name)\
	));\
}\
return r;\

#define GDVIRTUAL0_INVOKE_OVERRIDEN(m_name) \
if (!GDVIRTUAL_CALL(m_name))\
{\
	ERR_FAIL_MSG(vformat("[%s::%s] should be overriden!",\
			get_class_name(),\
			nameof(m_name)\
	));\
}\

#define GDVIRTUALN_INVOKE_OVERRIDEN(m_name, ...) \
if (!GDVIRTUAL_CALL(m_name, __VA_ARGS__))\
{\
	ERR_FAIL_MSG(vformat("[%s::%s] should be overriden!",\
			get_class_name(),\
			nameof(m_name)\
	));\
}\


#endif // !EVOCATION_ENGINE_MACRO_HPP
