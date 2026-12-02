mode = ARGV.fetch(0)
linker = '@LLVM_BIN@/lld-link'
flags = %w[/lldmingw /machine:x86 /subsystem:console,4.0 /osversion:4.0 /nodefaultlib /opt:ref /safeseh:no /errorlimit:0]
if mode == 'exe'
  exec linker, *flags, '/entry:entry', '/out:full/RUBY.EXE',
       'fullobj/runner.o', 'full/libmsvcrt-ruby400.a'
end

objects = File.readlines('full/objects.ninja').find { |line| line.start_with?('build full/runtime.def: ruby_exports ') }.split.drop(3).take_while { |word| word != '|' }
require_relative 'sdk-link-inputs'
runtime, imports, aliases = bootstrap_link_inputs
exec linker, *flags, '/dll', '/base:0x11000000', '/entry:DllMain@12',
     '/def:full/runtime.def', '/out:full/MSVCRT-RUBY400.DLL',
     '/implib:full/libmsvcrt-ruby400.a', "@#{aliases}", '@pinned-crt-aliases.rsp',
     *objects, *runtime, *imports, '@ROOT@/inputs/libimagehlp.a'
