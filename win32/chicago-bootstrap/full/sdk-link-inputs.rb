def bootstrap_link_inputs
  imports = %w[libadvapi32.a libkernel32.a libmsvcrt.a].map { |name| "inputs/#{name}" }
  imports.concat(%w[ADVAPI32.lib SHELL32.lib USER32.lib WS2_32.lib])
  runtime = %w[
    libchicago-msvcrt.a libllvmlibc.a libclang_rt.builtins-i386.a
    libchicago-math386.a mingw-snprintf.obj libchicago-clang-libc386.a
  ].map { |name| "inputs/#{name}" }
  runtime.concat(%w[
    math-diagnostic/libchicago-math386.a math-bundled/build/libchicago-ruby-math386.a
    runtime-abi/alloc.obj runtime-abi/time_abi.obj runtime-abi/time_utc.obj
  ])
  [runtime, imports, 'inputs/legacy-symbols.rsp']
end
