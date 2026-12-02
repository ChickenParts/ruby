#include <ruby.h>

static VALUE
chiprobe_value(VALUE self)
{
    (void)self;
    return rb_str_new_cstr("CHICAGO_NATIVE_EXTENSION_OK");
}

__declspec(dllexport) void
Init_chiprobe(void)
{
    VALUE module = rb_define_module("ChiProbe");
    rb_define_singleton_method(module, "value", chiprobe_value, 0);
}
