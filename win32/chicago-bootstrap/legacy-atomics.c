typedef unsigned long word;
__attribute__((dllimport, stdcall))
long kernel_compare_exchange(volatile long *, long, long)
    __asm__("InterlockedCompareExchange@12");

word ruby_sync_compare_exchange(volatile word *ptr, word expected, word value)
    __asm__("___sync_val_compare_and_swap_4");
word ruby_sync_fetch_add(volatile word *ptr, word increment)
    __asm__("___sync_fetch_and_add_4");
word ruby_sync_add_fetch(volatile word *ptr, word increment)
    __asm__("___sync_add_and_fetch_4");

word ruby_sync_compare_exchange(volatile word *ptr, word expected, word value)
{
    return (word)kernel_compare_exchange((volatile long *)ptr, (long)value, (long)expected);
}

word ruby_sync_fetch_add(volatile word *ptr, word increment)
{
    word expected = *ptr;
    for (;;) {
        word previous = ruby_sync_compare_exchange(ptr, expected, expected + increment);
        if (previous == expected)
            return expected;
        expected = previous;
    }
}

word ruby_sync_add_fetch(volatile word *ptr, word increment)
{
    return ruby_sync_fetch_add(ptr, increment) + increment;
}
