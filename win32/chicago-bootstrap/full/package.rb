require 'fileutils'
require 'digest'

root = 'full/package'
bin = "#{root}/bin"
lib = "#{root}/LIB/RUBY/4.0.0"
arch = "#{lib}/i386-mingw32"
FileUtils.mkdir_p([bin, lib, arch, "#{arch}/digest", "#{arch}/io"])
FileUtils.cp(%w[full/RUBY.EXE full/MSVCRT-RUBY400.DLL], bin)
FileUtils.cp("src/bin/gem", bin)
FileUtils.cp(%w[src/COPYING src/BSDL], root)
%w[src/lib src/ext/digest/lib src/ext/digest/sha2/lib src/ext/psych/lib src/ext/monitor/lib src/ext/date/lib src/ext/socket/lib].each do |source|
  FileUtils.cp_r("#{source}/.", lib)
end
FileUtils.cp('config/rbconfig.rb', arch)
FileUtils.cp(%w[full/stringio.so full/digest.so full/zlib.so full/monitor.so full/date_core.so full/socket.so], arch)
FileUtils.cp('full/sha2.so', "#{arch}/digest/")
FileUtils.cp("full/wait.so", "#{arch}/io/")
FileUtils.cp('full/psych.so', arch) if File.file?('full/psych.so')
FileUtils.cp('full/deps/zlib-1.3.1/LICENSE', "#{root}/zlib-LICENSE")
FileUtils.cp('full/deps/libyaml-src/yaml-0.2.5/License', "#{root}/libyaml-LICENSE")
