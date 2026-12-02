source, destination = ARGV
config = File.read(source)
{
  '#define rb_pid_t pid_t' => '#define rb_pid_t long long',
  '#define PIDT2NUM(v) INT2NUM(v)' => '#define PIDT2NUM(v) LL2NUM(v)',
  '#define NUM2PIDT(v) NUM2INT(v)' => '#define NUM2PIDT(v) NUM2LL(v)',
  '#define PRI_PIDT_PREFIX PRI_INT_PREFIX' => '#define PRI_PIDT_PREFIX PRI_LL_PREFIX'
}.each do |original, replacement|
  config.sub!(/^#{Regexp.escape(original)}$/, replacement) or abort "missing #{original}"
end
File.write(destination, config)
