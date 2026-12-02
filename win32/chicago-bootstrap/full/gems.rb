ENV['HOME'] = 'C:/'
require 'rubygems'
require 'rubygems/installer'
raise 'installed ruby missing from RbConfig' unless File.file?(RbConfig.ruby)

home = 'C:/GEMHOME'
Gem.use_paths(home)
spec = Gem::Installer.at('C:/SMOKE.GEM', install_dir: home, ignore_dependencies: true, document: []).install
raise 'wrong gem name' unless spec.name == 'chicago-gem-smoke'
Gem::Specification.reset
gem spec.name, spec.version.to_s
require 'chicago_gem_smoke'
raise 'wrong gem contents' unless ChicagoGemSmoke.message == 'installed from a local .gem'
puts 'CHICAGO_GEM_OK'
