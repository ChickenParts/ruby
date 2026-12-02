require 'fileutils'

build, llvm_bin, mingw_sysroot, llvm_src, libc_headers = ARGV
abort 'usage: ruby stage.rb BUILD LLVM_BIN MINGW_SYSROOT LLVM_SRC LIBC_HEADERS' unless ARGV.size == 5

paths = [build, llvm_bin, mingw_sysroot, llvm_src, libc_headers].map { |path| File.expand_path(path) }
abort 'Build and toolchain paths must contain only letters, digits, dots, slashes, hyphens or underscores' unless
  paths.all? { |path| path.match?(%r{\A[a-zA-Z0-9._/-]+\z}) }
root, *tools = paths
source = File.expand_path('../..', __dir__)
abort 'Build directory must be outside the Ruby source checkout' if root == source || root.start_with?("#{source}/")
variables = %w[ROOT LLVM_BIN MINGW_SYSROOT LLVM_SRC LIBC_HEADERS].zip([root, *tools]).to_h

FileUtils.mkdir_p([root, File.join(root, 'config'), File.join(root, 'inputs')])
source_link = File.join(root, 'src')
if File.symlink?(source_link)
  abort "#{source_link} points to a different checkout" unless File.realpath(source_link) == source
else
  File.symlink(source, source_link)
end

Dir.chdir(__dir__) do
  Dir.glob('**/*').each do |file|
    next unless File.file?(file) && !%w[README.md stage.rb].include?(file)
    output = File.join(root, file)
    FileUtils.mkdir_p(File.dirname(output))
    content = File.binread(file)
    if file.end_with?('.rb', '.ninja')
      content.gsub!(/@(ROOT|LLVM_BIN|MINGW_SYSROOT|LLVM_SRC|LIBC_HEADERS)@/) { variables.fetch(Regexp.last_match(1)) }
    end
    File.binwrite(output, content) unless File.file?(output) && File.binread(output) == content
  end
end
Dir.chdir(root) { system('ruby', 'full/gen-graph.rb', exception: true) }
