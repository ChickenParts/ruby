require 'open3'
destination, *objects = ARGV
symbols, result = Open3.capture2('i686-w64-mingw32-nm', '--extern-only', '--defined-only', *objects)
abort 'could not read Ruby symbols' unless result.success?
exports = symbols.each_line.filter_map do |line|
  match = line.match(/^[\da-f]+ ([TBDRC]) _((?:rb_|rbimpl_|ruby_|onig_|onigenc_)[A-Za-z0-9_]+(?:@\d+)?)\s*$/)
  next unless match
  type, name = match.captures
  next if name.match?(/ruby_static_id_|threadptr|_ec_/)
  next if name.include?("@") && (type != "T" || !name.start_with?("rb_w32_"))
  type == 'T' ? name : "#{name} DATA"
end
exports << 'ruby_chicago_start=mainCRTStartup'
exports.concat(%w[_time64 _mktime64 gmtime_r localtime_r strlcpy])
File.write(destination, "LIBRARY MSVCRT-RUBY400.DLL\nEXPORTS\n" + exports.sort.uniq.join("\n") + "\n")
