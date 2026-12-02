require 'erb'
ENCS = %w[windows_1252 utf_16le utf_16be utf_32le utf_32be].freeze
TRANS = %w[trans/single_byte trans/utf_16_32].freeze
path = 'src/enc/encinit.c.erb'
erb = ERB.new(File.read(path), trim_mode: '%-')
erb.filename = path
File.write(ARGV.fetch(0), erb.result(binding))
