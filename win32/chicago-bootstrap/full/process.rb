# Run with the same Ruby executable as the parent.
if ARGV[0] == 'child'
  STDOUT.write(ARGV[1..].join('|'))
  exit 37
end
ruby = ENV.fetch("RUBY_EXE", "C:/BIN/RUBY.EXE")
pid = Process.spawn(ruby, '--disable-gems', __FILE__, 'child', 'hello world', 'quoted"value', out: 'child.out')
_, status = Process.wait2(pid)
raise "spawn status #{status.exitstatus}" unless status.exitstatus == 37
raise 'spawn argv/redirection' unless File.binread('child.out') == 'hello world|quoted"value'
output = IO.popen([ruby, '--disable-gems', __FILE__, 'child', 'pipe value'], &:read)
raise 'popen output' unless output == 'pipe value'
raise "popen status #{$?.exitstatus}" unless $?.exitstatus == 37
puts 'CHICAGO_PROCESS_OK'
