require 'rubygems/package'
require 'fileutils'
require 'tmpdir'

output = File.expand_path(ARGV.fetch(0))
Dir.mktmpdir('chicago-gem') do |source|
  Dir.chdir(source) do
    FileUtils.mkdir_p('lib')
    File.write('lib/chicago_gem_smoke.rb', <<~RUBY)
      module ChicagoGemSmoke
        def self.message
          'installed from a local .gem'
        end
      end
    RUBY
    spec = Gem::Specification.new do |gem|
      gem.name = 'chicago-gem-smoke'
      gem.version = '0.1.0'
      gem.authors = ['Chicago']
      gem.summary = 'Chicago offline gem installation fixture'
      gem.files = ['lib/chicago_gem_smoke.rb']
      gem.license = '0BSD'
    end
    Gem::Package.build(spec, false, false, output)
  end
end
