ENV['HOME'] ||= 'C:/'
ENV['GEM_HOME'] = 'C:/GEMHOME'
ENV['GEM_PATH'] = 'C:/GEMHOME'
require 'rubygems'
require 'rbconfig'

home = ENV.fetch('GEM_HOME')
pid = Process.spawn(RbConfig.ruby, 'C:/BIN/GEM', 'install', '--local',
                    '--install-dir', home, '--no-document', 'C:/SMOKE.gem')
_, status = Process.wait2(pid)
raise "gem install exited #{status.exitstatus}" unless status.success?
Gem.use_paths(home)
Gem::Specification.reset
gem 'chicago-gem-smoke', '0.1.0'
require 'chicago_gem_smoke'
raise 'installed payload mismatch' unless ChicagoGemSmoke.message == 'installed from a local .gem'
puts 'CHICAGO_GEM_CLI_OK'
