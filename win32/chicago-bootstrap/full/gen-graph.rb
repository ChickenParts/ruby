require 'fileutils'

graph = File.readlines('objects.ninja')
cc = graph.fetch(1).strip.delete_prefix('command = ').sub(' -DDISABLE_RUBYGEMS=1','').sub(' -Iconfig ', ' -Ifull -Iconfig ')
sources = graph.filter_map do |line|
  match = line.match(%r{^build obj/(\S+): cc (\S+) \| config/verconf.h$})
  [match[1],match[2]] if match
end.to_h
%w[dmydln.o miniinit.o].each { |obj| sources.delete(obj) }
%w[builtin dln dmyext loadpath localeinit enc/encdb enc/trans/transdb enc/windows_1252 enc/utf_16le enc/utf_16be enc/utf_32le enc/utf_32be enc/trans/single_byte enc/trans/utf_16_32].each do |base|
  sources["#{base}.o"] = "src/#{base}.c"
end
sources['encinit.o'] = 'full/encinit.c'
core = sources.keys.map { |name| "fullobj/#{name}" }.join(' ')
File.write('full/objects.ninja', <<~NINJA)
  rule full_cc
    command = #{cc.sub(' -MMD', ' $extra -MMD')}
    depfile = $out.d
    deps = gcc
  rule probes_header
    command = ruby src/tool/gen_dummy_probes.rb $in > $out
  build config/probes.h: probes_header src/probes.d | src/tool/gen_dummy_probes.rb
  rule full_config
    command = ruby full/gen-config.rb $in $out
  build full/ruby/config.h: full_config config/.ext/include/i386-mingw32/ruby/config.h | full/gen-config.rb
  rule erb
    command = ruby src/tool/generic_erb.rb -c -o $out $in $scan
  build full/encdb.h: erb src/template/encdb.h.tmpl
    scan = src/enc
  build full/transdb.h: erb src/template/transdb.h.tmpl
    scan = src/enc/trans
  rule encinit_gen
    command = ruby full/gen-encinit.rb $out
  build full/encinit.c: encinit_gen src/enc/encinit.c.erb full/gen-encinit.rb
  rule empty_header
    command = ruby -e 'File.write(ARGV.fetch(0), "/* Builtins are compiled at startup. */")' $out
  build full/builtin_binary.rbbin: empty_header
  rule ruby_exports
    command = ruby full/exports.rb $out $in
  build full/runtime.def: ruby_exports #{core} | full/exports.rb
  rule ruby_dll
    command = ruby full/link.rb dll $out
  build full/MSVCRT-RUBY400.DLL full/libmsvcrt-ruby400.a: ruby_dll #{core} | full/runtime.def full/link.rb full/sdk-link-inputs.rb pinned-crt-aliases.rsp @ROOT@/inputs/libimagehlp.a ADVAPI32.lib SHELL32.lib USER32.lib WS2_32.lib math-bundled/build/libchicago-ruby-math386.a math-diagnostic/libchicago-math386.a runtime-abi/alloc.obj runtime-abi/time_abi.obj runtime-abi/time_utc.obj
  rule ruby_exe
    command = ruby full/link.rb exe $out
  build full/RUBY.EXE: ruby_exe fullobj/runner.o full/libmsvcrt-ruby400.a | full/link.rb
  build full-interpreter: phony full/RUBY.EXE full/MSVCRT-RUBY400.DLL
NINJA
File.open('full/objects.ninja','a') do |out|
  sources.merge('runner.o' => 'full/runner.c').each do |name, source|
    generated = case name
                when 'enc/encdb.o' then 'full/encdb.h'
                when 'enc/trans/transdb.o' then 'full/transdb.h'
                when 'builtin.o' then 'full/builtin_binary.rbbin'
                end
    out.puts "build fullobj/#{name}: full_cc #{source} | config/verconf.h config/probes.h full/ruby/config.h #{generated}".rstrip
    if %w[windows_1252 utf_16le utf_16be utf_32le utf_32be].any? { |namepart| name == "enc/#{namepart}.o" }
      out.puts '  extra = -DONIG_ENC_REGISTER=rb_enc_register'
    elsif %w[enc/trans/single_byte.o enc/trans/utf_16_32.o].include?(name)
      out.puts '  extra = -DEXTSTATIC=1'
    end
  end
end
