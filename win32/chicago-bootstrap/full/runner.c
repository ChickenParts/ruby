/* Run the program and its CRT in the same module as the Ruby runtime. */
__declspec(dllimport) void ruby_chicago_start(void);

void entry(void)
{
    ruby_chicago_start();
}
